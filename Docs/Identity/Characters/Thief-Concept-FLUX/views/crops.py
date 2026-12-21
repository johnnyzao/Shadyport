from pathlib import Path
from PIL import Image
folder=Path(__file__).resolve().parent
for src,views in {
    'rotation-7':[('profile-chosen',322,560),('back-chosen',1295,1600)],
    'study-41':[(f'view-{i+1}',a,b) for i,(a,b) in enumerate(zip([0,310,580,875,1150,1480,1800],[310,580,875,1150,1480,1800,2048]))],
    'portrait-41':[('face',0,490),('profile',490,1110),('nape',1110,1536)]
}.items():
    with Image.open(folder/(src+'.png')) as im:
        for label,a,b in views:
            path=folder/f'{src}-{label}.png'
            im.crop((a,0,b,im.height)).save(path)
            with Image.open(path) as check:check.verify()
