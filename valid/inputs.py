exec(open('arm.py').read().split('from bisect')[0])
from bisect import bisect_right
import multiprocessing
def prep(path):
 cuts.clear();ns=read_score(path);st=standard(ns,'./std');ev=defaultdict(list)
 for n in ns:ev[n.bar,n.pos,n.voice,n.order].append(n)
 with open(path.stem+'.in','w') as f:
  print(len(ev),file=f)
  for (b,p,v,o),g in ev.items():
   print(b,v,o,bisect_right(cuts[v],(b,p))+bisect_right(cuts[0],(b,p)),g[0].key,len(g),file=f)
   for n in g:print(n.midi,n.ref,n.chain,int(n.tied),*st[n.serial][0],*st[n.serial][1],file=f)
if __name__=='__main__':
 with multiprocessing.Pool(5) as pool:pool.map(prep,sorted(Path('../large/Piano/MusicXML').glob('*.musicxml')),chunksize=1)
