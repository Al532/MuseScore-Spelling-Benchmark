import csv,shutil,pathlib
out=pathlib.Path('Nouveau')
out.mkdir(exist_ok=True)
for row in csv.DictReader(open('Inventaire.csv',encoding='utf-8-sig'),delimiter=';'):
 if row['lot']=='nouveau':shutil.copy(pathlib.Path('MusicXML')/row['fichier'],out)
