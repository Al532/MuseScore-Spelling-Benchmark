import csv,collections
from pathlib import Path
data={'initial':{},'nouveau':{}}
for f,c,t,n,lot,*_ in list(csv.reader(open('../large/Piano/Inventaire.csv',encoding='utf-8-sig'),delimiter=';'))[1:]:
 d={}
 for line in Path(f[:-9]+'.out').read_text().splitlines():
  m,*v=line.split();v=list(map(int,v));assert v[0]==int(n)
  if m.startswith('Standard'):v+= [0]+v
  assert v[6]==v[0]
  d[m]=v
 assert len(d)==12,f
 data[lot][(c,t,f)]=d
def report(D):
 for m in next(iter(D.values())):
  a,b,c,j,u,r,n,e,f,k,v=map(sum,zip(*(d[m] for d in D.values())))
  print(m,b+c,j,u,r,e+f,k,v,e,f)
def cmp(d,m):return sum(d[m][7:9])-sum(d['Base' if m.endswith('Identique') or m=='Vote' else 'Base-6'][7:9])
for lot,D in data.items():print(lot,len(D));report(D)
with open('Validation.csv','w',encoding='utf-8-sig') as file:
 w=csv.writer(file,delimiter=';');w.writerow(['Compositeur','Titre','Fichier','Modèle','Notes','Écarts MIDI','J MIDI','Hors cycle MIDI','Brut','Écarts Optimize','J Optimize','Hors cycle Optimize','Isolées Optimize','Accords Optimize'])
 for (comp,t,file),d in sorted(D.items()):
  for m,(a,b,c,j,u,r,n,e,f,k,v) in d.items():
   if m=='Standard1':continue
   if m=='Standard0':_,e,f,k,v=d['Standard1'][:5];r=b+c
   w.writerow([comp,t,file,m,a,b+c,j,u,r,e+f,k,v,e,f])
for m in ['Centre-Fixe','Vote-Fixe','Centre-Identique','Vote-Identique','Vote']:
 C=collections.Counter()
 for (c,t,_),d in D.items():C[c]+=cmp(d,m)
 print(m,collections.Counter((x>0)-(x<0) for x in [cmp(d,m) for d in D.values()]),C)
