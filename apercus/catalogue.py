from rendu import *
def build(name,idx):
 doc=fitz.open();toc=[];last=None
 for j,i in enumerate(idx,1):
  f,c,t,n,s=items[i];t=t.replace('bwv','BWV').replace('Images Book 1 1 Reflets dans lEau',"Images I - Reflets dans l'eau").replace('Miroirs 3 Une Barque','Miroirs III - Une barque sur l’océan').replace('Miroirs 4 Alborada del gracioso','Miroirs IV - Alborada del gracioso')
  d=fitz.open('clean/%03d.pdf'%i);h=d[0].rect.height*500/1620
  p=doc.new_page(width=540,height=h+148)
  teal=(.03,.39,.39);ink=(.08,.14,.2)
  def text(x,y,a,z,font='helv',color=ink):
   p.insert_text((x,y),a,fontname=font,fontsize=z,color=color)
  text(22,24,('PIANO    /    ASAP' if i<220 else 'PLUSIEURS PARTIES    /    music21'),10,'hebo',teal)
  text(451,24,'%03d / %03d'%(j,len(idx)),10)
  text(22,57,c,26,'tiro')
  text(22,80,t,min(15,480/fitz.get_text_length(t,fontname='hebo',fontsize=1)),'hebo')
  p.draw_line((22,91),(518,91),color=teal,width=.8)
  p.show_pdf_page(fitz.Rect(20,96,520,96+h),d,0)
  text(22,h+115,f.name+'    /    '+str(n)+' attaques dans le fichier',10,'helv',teal)
  text(22,h+132,'Début de la partition   -   MusicXML regravé avec Verovio   -   '+('CC BY-NC-SA 4.0' if i<220 else 'Corpus music21 10.5.2'),9)
  if c!=last:toc.append([1,c,j]);last=c
  toc.append([2,t,j])
  if i==221 and name=='Apercu':p.get_pixmap(matrix=fitz.Matrix(2,2)).save('Choral.png')
 doc.set_toc(toc);doc.save(name+'.pdf',garbage=3,deflate=True)
for nm,ids in [('Apercu',[194,152,125,61,192,219,0,221,625,647]),('Piano',range(220)),('Polyphonie',range(220,674))]:
 build(nm,ids);print(nm,len(fitz.open(nm+'.pdf')))
