# Prepara as letras e a textura das notas. Na raiz do FUGA: python preparar.py <pasta de trabalho>
import json,sys,math,os
from PIL import Image,ImageDraw,ImageFont
W=sys.argv[1];src=open('.runtime/previews/shadyport-logo-01/fonte/gerar.py',encoding='utf8').read()
src=src[:src.index('# 3 · Penso')];src=src.replace("out['atual']","_x")
g={};exec(compile(src,'g','exec'),g)
def fl(c):
    s,segs=c;P=[s];cur=s
    for q in segs:
        if q[0]=='L':P.append(q[1])
        else:
            for k in range(1,9):
                t=k/8;P.append(tuple((1-t)**2*cur[i]+2*t*(1-t)*q[1][i]+t*t*q[2][i] for i in(0,1)))
        cur=q[-1]
    R=[]
    for p in P:
        if not R or math.dist(p,R[-1])>.3:R.append(p)
    if math.dist(R[0],R[-1])<.3:R.pop()
    return R
L,w=g['word']('SHADYPORT',{'O':[('ink',g['O']+g['face'][:1]),('eye',g['face'][1:])]})
json.dump({'w':w,'letras':[[[r,[fl(c) for c in cs]] for r,cs in l] for l in L]},open(W+'/letras.json','w'))
A='Content/Slate/Fonts/ArchivoBlack.ttf';n=Image.new('RGB',(1024,460),'#8FC7A0');d=ImageDraw.Draw(n);ink='#12352F'
d.rounded_rectangle((26,26,998,434),22,outline=ink,width=9);d.rounded_rectangle((48,48,976,412),12,outline='#5E9E7C',width=4)
for i in range(34):
    y=66+i*10;d.line([(x,y+9*math.sin(x/38+i*.5)) for x in range(60,966,6)],fill='#7DB890',width=2)
d.ellipse((352,70,672,390),fill='#CDE6CF',outline=ink,width=9)
l=Image.open('Assets/Interface/Menu/T_Lookout.png').resize((268,268));n.paste(l,(378,96),l)
f=ImageFont.truetype(A,104);s=ImageFont.truetype(A,46)
for x,y in((74,62),(770,300)):d.text((x,y),'100',font=f if 0 else ImageFont.truetype(A,84),fill=ink)
d.text((74,340),'SHADY',font=s,fill=ink);d.text((800,72),'PORT',font=s,fill=ink)
n.save(W+'/nota.png')
