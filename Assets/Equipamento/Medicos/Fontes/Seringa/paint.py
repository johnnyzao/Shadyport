import numpy as np
from PIL import Image,ImageDraw
rng=np.random.default_rng(42)
g=lambda f:np.array(Image.open('steel/'+f+'.png').convert('L'),float)
a=g('basecolor');h=rng.normal(0,1,(1024,1024));b=rng.normal(0,1,(1024,1));w=Image.new('L',(1024,1024));d=ImageDraw.Draw(w)
for i in range(480):
 x,y=rng.integers(0,1024,2);d.line((x,y,x+rng.integers(-80,80),y+rng.integers(-12,12)),int(rng.integers(10,110)))
v=a-a.mean()+h*4+b*6+np.array(w)*.55
save=lambda f,z:Image.fromarray(np.clip(z,0,255).astype('uint8')).save(f+'.png')
save('grain',224+v)
save('rm',np.stack([h*0+255,73+v*1.35+(g('roughness')-95)*.25,h*0+248],2))
y,x=np.gradient(v);save('normal',np.stack([128-x,128+y,255-(x*x+y*y)/256],2))
save('brass',(224+v)[:,:,None]*np.array([1,.795,.43]))
save('iron',(205+v)[:,:,None]*np.array([.92,.96,1]))
Y,X=np.indices((1024,1024));u=X/1024
stripe=lambda pos,k:np.exp(-((u-pos)/k)**2)
l=.32+.66*stripe(.83,.054)+.41*stripe(.61,.062)+.14*stripe(.72,.018)
save('honey',np.stack([65+194*l,21+140*l**1.5,4+l*11],2))
a=14+88*stripe(.699,.004)+46*stripe(.71,.017)+55*stripe(.88,.02)+85*stripe(.56,.008)
save('silica',np.stack([X*0+186,X*0+212,X*0+255,a],2))

