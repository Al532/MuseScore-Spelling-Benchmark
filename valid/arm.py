"""Rejeu MIDI de partitions pour piano. Python 3.10+, C++17. GPL-3.0-only."""
import argparse, csv, os, subprocess, tempfile
from pathlib import Path
from fractions import Fraction
from collections import defaultdict, Counter
from dataclasses import dataclass
import xml.etree.ElementTree as ET

BASE = Path(__file__).resolve().parent
MODES = ('Standard', 'Fork', 'Optimize')
@dataclass
class Note:
    bar: int
    pos: Fraction
    voice: int
    staff: int
    key: int
    midi: int
    ref: int
    tied: bool
    chain: int
    serial: int
    order: int

cuts=defaultdict(list)
def read_score(path):
    root=ET.parse(path).getroot()
    if len(root.findall('part')) != 1 or root.find('.//transpose') is not None:
        raise ValueError('Une partie de piano non transposée attendue')
    grace=0
    result=[]; ties={}; key=0; div=1
    for bar,measure in enumerate(root.findall('part/measure'),1):
        if measure.find(".//repeat[@direction='forward']") is not None: cuts[0].append((bar,0))
        if measure.find(".//repeat[@direction='backward']") is not None: cuts[0].append((bar+1,0))
        cursor=Fraction(); onset=Fraction()
        for x in measure:
            if x.tag=='attributes':
                div=int(x.findtext('divisions', div))
                key=int(x.findtext('key/fifths',key))
                if abs(key)>7: raise ValueError('Armure non standard')
            elif x.tag in ('backup','forward'):
                cursor+=Fraction(int(x.findtext('duration')),div)*(-1 if x.tag=='backup' else 1)
            elif x.tag=='note':
                ornament=x.find('grace') is not None
                if x.find('chord') is None:
                    onset=cursor
                    grace=grace+1 if ornament else 0
                    if not ornament: cursor+=Fraction(int(x.findtext('duration')),div)
                pitch=x.find('pitch')
                if x.find("rest") is not None: cuts[int(x.findtext("voice",1))].append((bar,onset))
                if pitch is None: continue
                step=pitch.findtext('step'); alt=int(pitch.findtext('alter',0))
                midi=12*(int(pitch.findtext('octave'))+1)+'C D EF G A B'.index(step)+alt
                ref=13+'FCGDAEB'.index(step)+7*alt
                voice=int(x.findtext('voice',1)); staff=int(x.findtext('staff',1))
                types={a.get('type') for a in x.findall('tie')}
                back='stop' in types
                link=(voice,midi)
                matches=[k for k,(i,j) in ties.items() if k[1]==midi and bar-j<=1 and result[i].ref==ref]
                if back and link not in matches and len(matches)==1:
                    link=matches[0]
                if back and link not in matches:
                    print('Arrêt isolé traité comme attaque',path.name,bar,voice,midi)
                    back=False
                chain=ties.pop(link)[0] if back else len(result)
                if 'start' in types: ties[voice,midi]=(chain,bar)
                result.append(Note(bar,onset,voice,staff,key,midi,ref,back,chain,len(result),grace-10000 if ornament else 0))
    # In these scores each logical voice has its own XML number, even across staves.
    return sorted(result,key=lambda n:(n.bar,n.pos,n.voice,n.order,n.midi,n.serial))

def standard(notes,exe):
    # Consecutive voices in each home staff, then ascending MIDI within a chord.
    home={}
    rows=[]
    for n in notes:
        staff=home.setdefault(n.voice,n.staff)
        rows.append(f'{staff} {n.midi} {n.key} {n.chain}')
    payload=str(len(rows))+'\n'+'\n'.join(rows)+'\n'
    s=subprocess.run([exe],input=payload,text=True,capture_output=True,check=True)
    parsed=[tuple(map(int,line.split())) for line in s.stdout.splitlines()]
    assert len(parsed)==len(notes) and all(len(r)==6 for r in parsed)
    return {n.serial:(r[:3],r[3:]) for n,r in zip(notes,parsed)}

def name(t):
    return 'FCGDAEB'[(t+1)%7]+['bbb','bb','b','','#','##','###'][(t+8)//7]

def cost(cycles,refs,alts=()):
    # Either individual selections or a whole-chord cycle, never count a miss as a hit.
    errors=sum(c[0]!=r for c,r in zip(cycles,refs))
    if not errors:return 0,0,0,''
    paths=[]
    if all(r in c for c,r in zip(cycles,refs)):
        presses=sum(c.index(r) for c,r in zip(cycles,refs))
        paths.append((presses,'note' if len(refs)==1 else 'notes séparées'))
    for i,x in enumerate(alts,1):
        if tuple(x)==tuple(refs):paths.append((i,'accord'))
    if not paths:return errors,0,1,'hors cycle'
    presses,how=min(paths)
    return errors,presses,0,how

def fork(proc,key,midi,past,prefix=()):
    # Only current MIDI values and the already corrected past cross this boundary.
    line=[key,len(midi),len(past),len(prefix),*midi,*prefix]
    for _,k,pairs in past:
        line.extend((k,len(pairs)))
        for m,t in pairs:line.extend((m,t))
    proc.stdin.write(' '.join(map(str,line))+'\n');proc.stdin.flush()
    spell,table=proc.stdout.readline().split(':')
    variants=[tuple(map(int,v.split())) for v in spell.split('|') if v.strip()]
    js=list(map(int,table.split()))
    jtable={t:js[2*(t+1):2*(t+1)+2] for t in range(-1,34)}
    cycles=[(t,*js[2*(t+1):2*(t+1)+2]) for t in variants[0]]
    assert len(midi)==len(cycles)
    for m,c in zip(midi,cycles):
        assert all((t-14-7*m)%12==0 for t in c)
    return cycles,variants[1:],jtable

def play(path,exe,proc,log,sequential):
    notes=read_score(path)
    std=standard(notes,exe)
    events=defaultdict(list)
    for n in notes:events[n.bar,n.pos,n.voice,n.order].append(n)
    history=defaultdict(list)
    scores={mode:Counter() for mode in MODES}
    for (bar,pos,voice,order),group in events.items():
        new=[n for n in group if not n.tied]
        k=group[0].key
        past=[a for a in history[voice] if a[0]>=bar-1]
        prefix=[]
        for i,note in enumerate(new,1):
            current=new[:i]
            midi=[n.midi for n in current]
            if len(new)!=len(group):
                # Held pitches block the MIDI optimizer.
                cycles,alts,jtable=fork(proc,k,midi,past,prefix)
                raw=[std[n.serial][0][0] for n in current]
                cycles=[(t,*jtable[t]) for t in raw]
                alts=[]
            else:
                cycles,alts,jtable=fork(proc,k,midi,past,prefix)
            if not sequential and i<len(new):
                prefix=[c[0] for c in cycles]
                continue
            refs=[n.ref for n in current]
            prefix=refs
            def stock(idx):
                opts=[std[n.serial][idx] for n in current]
                if sequential:
                    opts[:-1]=[(r,) for r in refs[:-1]]
                return opts,[]
            modes=[stock(0),(cycles,alts),stock(1)]
            for mode,(opts,variants) in zip(MODES,modes):
                err,j,miss,method=cost(opts,refs,variants)
                assert all((c[0]-r)%12==0 for c,r in zip(opts,refs))
                revised=sum(c[0]!=r for c,r in zip(opts[:-1],refs[:-1])) if sequential else 0
                scores[mode].update(reprises=revised,nouvelles=err-revised,notes=1 if sequential else i,saisies=1,erreurs=err,retouches=int(err>0),J=j,hors_cycle=miss)
                log.append([path.stem,mode,bar,str(pos),voice,','.join(str(n.staff) for n in current),
                    ' '.join(map(str,midi)),' '.join(name(c[0]) for c in opts),' '.join(map(name,refs)),err,j,method,revised,order+10000 if order else 0])
        # Feed back the corrected event, including any continuation of a tie.
        if not order: history[voice].insert(0,(bar,k,[(n.midi,n.ref) for n in group]))
    return scores

def save(path,rows):
    with path.open('w',newline='',encoding='utf-8-sig') as f:
        csv.writer(f,delimiter=';').writerows(rows)

def run():
    cli=argparse.ArgumentParser()
    cli.add_argument('--scores',type=Path,default=BASE/'MusicXML')
    cli.add_argument('--sortie',type=Path,default=BASE/'Resultats')
    cli.add_argument('--intervalles',type=int,default=1)
    cli.add_argument('--homonymes',type=int,default=4)
    cli.add_argument("--accords",action="store_true")
    args=cli.parse_args()
    files=sorted(args.scores.glob('*.musicxml'))
    if not files:raise ValueError('Aucun extrait MusicXML')
    out=args.sortie if not args.accords else args.sortie/"Accords";out.mkdir(exist_ok=True,parents=True)
    header=['extrait','mode','notes','saisies','erreurs','retouches','J','hors_cycle','nouvelles','reprises','J pour 1000 notes']
    summary=[header];logs=[['extrait','mode','mesure','position en noires depuis 0','voix','portées','MIDI','proposition','référence','erreurs','J','correction','reprises','ornement']]
    totals={mode:Counter() for mode in MODES}
    def report(label,scores):
        for mode,s in scores.items():
            summary.append([label,mode,*[s[k] for k in header[2:-1]],round(1000*s['J']/s['notes'],2)])
    with tempfile.TemporaryDirectory() as tmp:
        def build(name,*sources):
            exe=str(Path(tmp)/(name+('.exe' if os.name=='nt' else '')))
            subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O2',*sources,'-o',exe],check=True,cwd=BASE/'moteur')
            return exe
        std=build('standard','standard.cpp')
        live=build('direct','replay.cpp','spellingoptimizer.cpp')
        with subprocess.Popen([live,str(args.intervalles),str(args.homonymes)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True) as proc:
            try:
                for path in files:
                    scores=play(path,std,proc,logs,not args.accords)
                    report(path.stem,scores)
                    for m in MODES:totals[m].update(scores[m])
            finally:proc.stdin.close()
            assert proc.wait()==0
    report('TOTAL',totals)
    save(out/'Scores.csv',summary);save(out/'Journal.csv',logs)
    save(out/'Corrections.csv',[logs[0]]+[x for x in logs[1:] if x[9]])
    (out/'Parametres.txt').write_text(f'intervalWeight={args.intervalles}\nhomonymPenalty={args.homonymes}\n',encoding='utf8')
    for line in summary:print(*line)

from bisect import bisect_right
tot=Counter()
import sys

jp=subprocess.Popen(["./armj"],stdin=-1,stdout=-1,text=True)
proc=subprocess.Popen(['./armlive'],env={k:v for k,v in os.environ.items() if k!='MODEL' or not os.getenv('FIXED')},stdin=-1,stdout=-1,text=True)
for path in sorted(Path('MusicXML').glob('*.musicxml')):
 old=tot.copy()
 cuts.clear()
 rows=[]
 play(path,'./std',proc,rows,False)
 for r in rows:
  if r[1]=='Fork':
   tot['d'+str(' ' in r[6])]+=r[9];tot['dj']+=r[10]
 cuts.clear()
 ns=read_score(path);std=standard(ns,'./std')
 ev=defaultdict(list); hist=defaultdict(list);live={};phr=defaultdict(list)
 for n in ns:ev[n.bar,n.pos,n.voice,n.order].append(n)
 for (b,p,v,o),g in ev.items():
  new=[n for n in g if not n.tied];k=g[0].key;pre=[]
  past=[a for a in hist[v] if a[0]>=b-1]
  for i,n in enumerate(new,1):
   pre=[x[0] for x in fork(proc,k,[q.midi for q in new[:i]],past,pre)[0]] if len(new)==len(g) else [std[q.serial][0][0] for q in new[:i]]
  for n,t in zip(new,pre):live[n.chain]=t
  if not o:hist[v].insert(0,(b,k,[(n.midi,live[n.chain]) for n in g]))
  if new:phr[v,bisect_right(cuts[v],(b,p)),bisect_right(cuts[0],(b,p))].append(new)
 raw={n.chain:std[n.serial][0][0] for n in ns if not n.tied}
 flat=[n for a in phr.values() for g in a for n in g]
 def opt(src):
  data=''.join(str(len(a))+' '+' '.join(f'{g[0].key} {len(g)} '+' '.join(f'{n.midi} {src[n.chain]}' for n in g) for g in a)+'\n' for a in phr.values())
  out=list(map(int,subprocess.check_output('./armglob',input=data,text=True).split()));assert len(out)==len(flat)
  return dict(zip([n.chain for n in flat],out))
 tot['raw']+=sum(live[n.chain]!=n.ref for n in flat)
 tot['std']+=sum(optval!=n.ref for n,optval in zip(flat,[x[n.chain] for x in [opt(raw)] for n in flat]))
 s=opt(live);hist=defaultdict(list)
 keys=list(ev)
 nxt={}
 for key in reversed(keys):
  b,p,v,o=key
  if v in nxt:
   z=nxt[v]
   if bisect_right(cuts[v]+[],(b,p))==bisect_right(cuts[v],z[:2]) and bisect_right(cuts[0],(b,p))==bisect_right(cuts[0],z[:2]):
    g=ev[z];nxt[key]=(z[0],g[0].key,[(q.midi,s[q.chain]) for q in g])
  if not o:nxt[v]=key
 for key,g in ev.items():
  b,p,v,o=key;new=[q for q in g if not q.tied]
  if new:
   past=[a for a in hist[v] if a[0]>=b-1]
   if key in nxt:past.append(nxt[key])
   else:past.append((0,8,[(60,14)]))
   cycles,alts,_=fork(jp,g[0].key,[q.midi for q in new],past,[s[q.chain] for q in new])
   e,j,m,_=cost(cycles,[q.ref for q in new],alts)
   for label,x in zip('ejm',[e,j,m]):tot[label+str(len(new)>1)]+=x
  if not o:hist[v].insert(0,(b,g[0].key,[(q.midi,q.ref) for q in g]))
 print(path.stem,*[tot[k]-old[k] for k in 'dFalse dTrue dj raw std eFalse eTrue jFalse jTrue mTrue'.split()])
print('TOTAL',*[tot[k] for k in 'dFalse dTrue dj raw std eFalse eTrue jFalse jTrue mTrue'.split()])
