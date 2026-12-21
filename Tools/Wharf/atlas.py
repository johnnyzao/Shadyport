"""Build the woven swatch atlas and orthographic inventory stamps from exported triangles."""
from pathlib import Path
import sys
import cv2
import numpy as np
from PIL import Image, ImageDraw

out=Path(sys.argv[1])
def rgb(code):
    return np.array(list(bytes.fromhex(code)),float)
palette=np.array([rgb(c) for c in (out/'palette.txt').read_text().split()])
atlas=np.zeros((2048,2048,3),np.uint8)
rng=np.random.default_rng(42)
y,x=np.indices((256,256))
for i,col in enumerate(palette):
    grain=rng.normal(0,.026,x.shape)
    thread=.029*np.sin((x+y)*1.8)+.038*np.cos((x-y)*1.12)
    stain=cv2.resize(rng.standard_normal((13,13)),(256,256),interpolation=cv2.INTER_CUBIC)
    dye=1+thread+grain+.035*stain
    a,b=256*(i%8),256*(i//8)
    atlas[b:b+256,a:a+256]=np.clip(dye[...,None]*col,0,255)
Image.fromarray(atlas).save(out/'T_Cais.png')

ui=Image.new('RGBA',(2048,2048))
def paint(tile,v,t,colors,az=-.48,el=.26):
    eye=np.array([np.sin(az)*np.cos(el),-np.cos(az)*np.cos(el),np.sin(el)])
    right=np.array([np.cos(az),np.sin(az),0])
    down=np.cross(right,eye)
    pts=v[t]
    normals=np.cross(pts[:,1]-pts[:,0],pts[:,2]-pts[:,0])
    normals/=np.maximum(1e-10,np.linalg.norm(normals,axis=1)[:,None])
    dot=normals@eye
    normals[dot<0]*=-1
    light=np.maximum(0,normals@(.55*eye-.7*down-.46*right))
    value=.61+.57*light+.21*np.maximum(0,-normals@down)
    shade=np.clip(colors*value[:,None]+(1-abs(dot[:,None]))**3*29,0,255).astype(np.uint8)
    projected=pts@np.stack([right,down],axis=1)
    lo,hi=projected.min(axis=(0,1)),projected.max(axis=(0,1))
    screen=np.rint((projected-(hi+lo)/2)*688/max(hi-lo)+384).astype(np.int32)
    # Resolve depth per sample, including the thin piping against large fabric panels.
    image=np.zeros((768,768,4),np.uint8)
    depth=np.full((768*768,),-np.inf)
    minimum=screen.min(axis=1)
    sizes=screen.max(axis=1)-minimum+1
    count=np.prod(sizes,axis=1)
    z=pts@eye
    cuts=np.searchsorted(np.cumsum(count),np.arange(0,count.sum(),200000))
    for start,end in zip(cuts,[*cuts[1:],len(t)]):
        if start==end:
            continue
        idx=np.repeat(np.arange(start,end),count[start:end])
        local=np.arange(len(idx))-np.repeat(np.cumsum(count[start:end])-count[start:end],count[start:end])
        px=minimum[idx,0]+local%sizes[idx,0]
        py=minimum[idx,1]+local//sizes[idx,0]
        a,b,d=screen[idx].transpose((1,2,0))
        dx=px-a[0]
        dy=py-a[1]
        bx,by=b-a
        cx,cy=d-a
        det=bx*cy-cx*by
        denom=np.where(det==0,1,det)
        u=(dx*cy-dy*cx)/denom
        v=(dy*bx-dx*by)/denom
        visible=(det!=0)&(u>=0)&(v>=0)&(u+v<=1)
        pos=(py*768+px)[visible]
        k=idx[visible]
        dist=z[k,0]+u[visible]*(z[k,1]-z[k,0])+v[visible]*(z[k,2]-z[k,0])
        np.maximum.at(depth,pos,dist)
        top=depth[pos]==dist
        image.reshape(-1,4)[pos[top],:3]=shade[k[top]]
        image.reshape(-1,4)[pos[top],3]=255
    icon=Image.fromarray(image).resize((256,256),Image.Resampling.LANCZOS)
    ui.paste(icon,(tile%8*256,tile//8*256))
for i in list(range(6))+list(range(8,14))+list(range(16,22))+list(range(24,29)):
    geo=np.load(out/f'{i}.npz')
    v,t,c=geo['v'],geo['t'],palette[geo['c']]
    keep=t.min(axis=1)>=geo['start']
    t,c=t[keep],c[keep]
    if i<6:
        base=np.load(out/'body0.npz')
        t=np.vstack([t,base['t']+len(v)])
        v=np.vstack([v,base['v']])
        dye=rgb('E4AD46 246074 B94F36 407765 704662 DFCEAC'.split()[i])
        c=np.vstack([c,np.tile(dye,(len(base['t']),1))])
    paint(i,v,t,c,3.54 if i>=24 else (-.18 if i<6 else -.5),.38 if 8<=i<14 else .2)
for i,colors in [(32,'E9B299 55998B A16548 CB6959 EADDC6 596479'),(40,'E5E8E9 245764 B97748 B45542 EEE0BC 4F596C')]:
    base=np.load(out/f'body{i}.npz')
    v,t=base['v'],base['t']
    if i==32:
        # Project the wrist edge onto a clean cuff plane.
        axis=np.array([-.31,.57,.76])
        axis/=np.linalg.norm(axis)
        dist=(v-[49,-19.8,102.2])@axis
        v=v-np.maximum(0,dist)[:,None]*axis
        t=t[dist[t].min(axis=1)<0]
    for j,c in enumerate(colors.split()):
        paint(i+j,v,t,rgb(c),1 if i==40 else 1.53,.38 if i==40 else -.36)
draw=ImageDraw.Draw(ui)
draw.ellipse((54,1846,202,1994),outline='#B4C3D0',width=11)
draw.line((78,1970,178,1870),fill='#B4C3D0',width=11)
ui.save(out/'T_Cais_UI.png')

for i in range(5):
    ui.crop((256*i,768,256*(i+1),1024)).save(out/f'T_Mochila{i+1:02}.png')

