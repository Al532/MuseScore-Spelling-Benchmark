import verovio,fitz,cairocffi as ca,ctypes as ct,zipfile,csv,re,multiprocessing as mp
from pathlib import Path
import xml.etree.ElementTree as ET
lib=ct.CDLL('librsvg-2.so.2');lib.rsvg_handle_new_from_data.restype=ct.c_void_p
items=[]
for f,c,t,n,*_ in sorted(list(csv.reader(open('large/Piano/Inventaire.csv',encoding='utf-8-sig'),delimiter=';'))[1:],key=lambda x:(x[1],x[2])):
 items.append((Path('large/Piano/MusicXML')/f,c,t.replace('_',' '),n,'ASAP'))
for f,p,n,s in list(csv.reader(open('large/Voix.csv',encoding='utf-8-sig'),delimiter=';'))[1:]:
 if s!='retenu':continue
 _,_,c,t=f.split('/')
 items.append((Path('large/Voix')/(c+'_'+t),c.title(),t[:-4].replace('bwv','BWV ').replace('madrigal.','Madrigal '),n,'music21'))
def init():
 global tk
 tk=verovio.toolkit()
def go(i):
 f,c,t,n,src=items[i];out='clean/%03d.pdf'%i
 if Path(out).exists():return
 if f.suffix=='.mxl':
  z=zipfile.ZipFile(f);r=ET.fromstring(z.read(next(a for a in z.namelist() if a.endswith(('.xml','.musicxml')) and not a.startswith('META-INF'))))
 else:r=ET.parse(f).getroot()
 for a in list(r):
  if a.tag not in ('part-list','part'):r.remove(a)
 for p in r.findall('part'):
  for m in list(p)[8 if src=='ASAP' else 5:]:p.remove(m)
  for m in p:
   for x in m.findall('print'):m.remove(x)
 for x in r.iter('part-name'):x.text=''
 for x in r.iter('part-abbreviation'):x.text=''
 tk.setOptions({'pageWidth':1620,'pageHeight':12000,'adjustPageHeight':True,'breaks':'auto','header':'none','footer':'none','mnumInterval':1,'scale':100,'pageMarginLeft':15,'pageMarginRight':15,'spacingSystem':9})
 assert tk.loadData(ET.tostring(r,encoding='unicode')),i
 s=re.sub('[\ue000-\uf8ff]','',tk.renderToSVG(1)).encode()
 w,h=map(int,re.search(rb'width="(\d+)px" height="(\d+)px"',s).groups())
 handle=ct.c_void_p(lib.rsvg_handle_new_from_data(s,len(s),None))
 surface=ca.PDFSurface(out,w,h);ctx=ca.Context(surface)
 assert lib.rsvg_handle_render_cairo(handle,ct.c_void_p(int(ca.ffi.cast('uintptr_t',ctx._pointer))))
 surface.finish();lib.g_object_unref(handle)
if __name__=='__main__':
 Path("clean").mkdir(exist_ok=True);print(len(items),flush=True)
 with mp.Pool(5,initializer=init,maxtasksperchild=999) as pool:list(pool.imap_unordered(go,range(len(items))))
