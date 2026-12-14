"""Reconstitue les lots depuis leurs sources et vérifie chaque fichier."""
from pathlib import Path
import csv, hashlib, subprocess, sys, os, tempfile, zipfile
from concurrent.futures import ThreadPoolExecutor
os.chdir(Path(__file__).resolve().parent)
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest() if p.is_file() else None
def check(p,h):
    if digest(p)!=h: raise ValueError(f'Fichier absent ou modifié : {p}')
def piano(row):
    name,_,_,_,_,url,h=row
    p=Path('large/Piano/MusicXML')/name
    if not p.exists() and '--check' not in sys.argv:
        p.parent.mkdir(parents=True,exist_ok=True)
        with tempfile.TemporaryDirectory(dir=p.parent) as tmp:
            dst=Path(tmp)/name
            subprocess.run(['curl','-fsSL','--retry','3','--max-time','90',url,'-o',dst],check=True)
            check(dst,h)
            dst.replace(p)
    check(p,h)
rows=list(csv.reader(open('large/Piano/Inventaire.csv',encoding='utf-8-sig'),delimiter=';'))[1:]
assert len(rows)==220
with ThreadPoolExecutor(6) as pool:list(pool.map(piano,rows))
print('220 fichiers piano vérifiés')
if '--voix' in sys.argv:
    base=Path('large/Voix')
    hashes={n:h for h,n in (s.split() for s in Path('large/voix.sha256').read_text().splitlines())}
    assert len(hashes)==454
    if '--check' not in sys.argv and any(not (base/n).exists() for n in hashes):
        base.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory() as tmp:
            subprocess.run([sys.executable,'-m','pip','download','--no-deps','--only-binary=:all:','music21==10.5.2','-d',tmp],check=True)
            with zipfile.ZipFile(next(Path(tmp).glob('*.whl'))) as z:
                for r in csv.DictReader(open('large/Voix.csv',encoding='utf-8-sig'),delimiter=';'):
                    name=r['source'][15:].replace('/','_')
                    if name in hashes and not (base/name).exists():
                        data=z.read(r['source'])
                        if hashlib.sha256(data).hexdigest()!=hashes[name]:raise ValueError(name)
                        (base/name).write_bytes(data)
    for n,h in hashes.items():check(base/n,h)
    print('454 fichiers multiparties vérifiés')
