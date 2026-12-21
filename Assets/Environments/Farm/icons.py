from pathlib import Path
import sys,io
from PIL import Image,ImageOps
D=Path(__file__).resolve().parent
root=next(p for p in D.parents if (p/'Shadyport.uproject').exists())
sys.path.insert(0,str(root/'Assets/Equipment/Weapons/Icons2D'))
import build_weapon_cards as g
atlas=Image.open(D/'atlas.png').convert('RGB')
cuts=[]
for i in range(12):
    x,y=i%4,i//4
    edges=[0,303,630,931,1254]
    tile=atlas.crop((edges[x],418*y,edges[x+1],418*(y+1)))
    buf=io.BytesIO()
    ImageOps.expand(tile,46,tile.getpixel((1,1))).save(buf,'PNG')
    cuts.append(g.recortar(buf))
sheet=Image.new('RGB',(7*64,4*64))
for k in range(150,178):
    idx=0 if k==150 else 1+(k-151)//9
    part=(k-151)%9
    obj=cuts[idx if idx<3 else 3+part].copy()
    if idx in (1,2):
        pic=cuts[3+part].copy()
        pic.thumbnail((obj.width//2,obj.height//2))
        obj.alpha_composite(pic,(obj.width-pic.width-8,obj.height-pic.height-6))
    r=g.RARIDADES[[1,2,3,3 if part%3==2 else 2][idx]]
    v=g.VARIANTES[2]
    card=g.moldura(g.compor(768,768,obj,r,v,True,False),r,v,False)
    name=D/'Icons'/f'T_Farm_{k}'
    tile=Image.new('RGBA',(256,512) if k==150 else (512,256) if idx==1 else (256,256))
    cut=ImageOps.contain(obj.crop(obj.getbbox()),(tile.width-16,tile.height-16),1)
    tile.alpha_composite(cut,((tile.width-cut.width)//2,(tile.height-cut.height)//2))
    tile.save(str(name)+'.png')
    card.resize((256,256),1).save(str(name)+'_Card.png')
    sheet.paste(card.resize((64,64),1),((k-150)%7*64,(k-150)//7*64))
sheet.save(D/'check.png')
