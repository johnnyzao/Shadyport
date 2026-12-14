from pathlib import Path
from PIL import Image
folder=Path(__file__).resolve().parent
for src,views in {
    'rotacao-7':[('perfil-escolhido',322,560),('costas-escolhidas',1295,1600)],
    'estudo-41':[(f'vista-{i+1}',a,b) for i,(a,b) in enumerate(zip([0,310,580,875,1150,1480,1800],[310,580,875,1150,1480,1800,2048]))],
    'retrato-41':[('rosto',0,490),('perfil',490,1110),('nuca',1110,1536)]
}.items():
    with Image.open(folder/(src+'.png')) as im:
        for label,a,b in views:
            path=folder/f'{src}-{label}.png'
            im.crop((a,0,b,im.height)).save(path)
            with Image.open(path) as check:check.verify()
