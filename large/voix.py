from pathlib import Path
import zipfile,io,csv,xml.etree.ElementTree as ET,hashlib
out=Path('Voix');out.mkdir(exist_ok=True)
z=zipfile.ZipFile(next(Path('.').glob('music21-10.5.2*.whl')))
seen=set()
with open('Voix.csv','w',encoding='utf-8-sig') as f:
 w=csv.writer(f,delimiter=';');w.writerow(['source','parties','attaques','état'])
 for name in sorted(z.namelist()):
  if not name.startswith(('music21/corpus/bach/','music21/corpus/monteverdi/')) or not name.endswith('.mxl'):continue
  data=z.read(name);mx=zipfile.ZipFile(io.BytesIO(data))
  s=ET.fromstring(mx.read(next(k for k in mx.namelist() if not k.startswith('META-INF') and k.endswith(('.xml','.musicxml')))))
  parts=s.findall('part')
  if len(parts)<2:continue
  sig=tuple(tuple((n.findtext('pitch/step'),n.findtext('pitch/alter','0'),n.findtext('pitch/octave'),n.findtext('type'),len(n.findall('dot'))) for n in p.findall('measure/note')) for p in parts)
  count=sum(1 for n in s.findall('part/measure/note') if n.find('pitch') is not None and n.find("tie[@type='stop']") is None)
  key=hashlib.sha256(repr(sig).encode()).digest()
  status='doublon' if key in seen else 'retenu'
  if key not in seen:(out/name[15:].replace('/','_')).write_bytes(data)
  seen.add(key);w.writerow([name,len(parts),count,status])
