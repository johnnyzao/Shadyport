# Knock, kill and shield break marks, in 256 px cells, 8 per row, at 60 fps.
# python Assets/Interface/HUD/HitMarks/Source/marks.py writes the three PNG files next to this folder.
# Everything lands on the first beat of the cue (frame 3) and gives way on the second.
import sys, numpy as np, cv2
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.dont_write_bytecode=True; sys.path.insert(0,str(HERE.parents[1]/'SafeBase/Source'))
import render as r   # the bone and ceramic materials
N,S,V=r.N,r.S,r.V[3]; HIT=3; yy,xx=np.mgrid[0:N,0:N].astype(np.float32); X,Y=xx/S,yy/S
CREAM=(.96,.93,.84); INK=(.012,.012,.014)
ease=lambda t,p=2:1-(1-np.clip(t,0,1))**p
blank=lambda:np.zeros((N,N,4),np.float32)
def punch(f): return {0:1.22,1:1.12,2:1.04,3:.92,4:.96,5:1.02}.get(f,1),{3:4,4:2.5}.get(f,0)
def fades(f,n,out=8): return min(1,(f+1)/2)*min(1,(n-f)/out)

def art(name,height,cx=128,edit=None):
    a=r.rd(HERE/f'{name}.png')[...,:3].copy(); _,l=cv2.connectedComponents((a.min(2)>.86).astype(np.uint8),connectivity=4); bg=l==l[3,3]
    if edit: edit(a)
    al=cv2.GaussianBlur(cv2.erode((~bg).astype(np.float32),np.ones((5,5))),(0,0),1); y,x=np.where(al>.5)
    im=r.place(np.dstack([a,al])[y.min()-2:y.max()+3,x.min()-2:x.max()+3],cx,128.5,height)
    im[...,:3]=np.clip(im[...,:3]+.6*(im[...,:3]-cv2.GaussianBlur(im[...,:3],(0,0),1.6)),0,1); return im
def head(size,cx,k):
    """The balaclava: solid eye holes, with dots while awake (k=0) or a bold X once hit."""
    C=[(404,436),(632,436)]
    def eyes(a):
        low=(r.lum(a)<.22).astype(np.uint8); m=np.zeros_like(low)
        for x,y in C: m[y-85:y+75,x-105:x+105]=low[y-85:y+75,x-105:x+105]
        m=cv2.morphologyEx(m,cv2.MORPH_OPEN,np.ones((15,15),np.uint8)); m=cv2.morphologyEx(m,cv2.MORPH_CLOSE,np.ones((45,45),np.uint8)); a[m>0]=.02
        for x,y in C:
            if not k: cv2.circle(a,(x,y),24,CREAM,-1,cv2.LINE_AA)
            else:
                for t in(-1,1): cv2.line(a,(int(x-46*k),int(y-40*k*t)),(int(x+46*k),int(y+40*k*t)),CREAM,30,cv2.LINE_AA)
    return r.pre(art('mask',size,cx,eyes))
def knock(n=28):
    """The glove lands, the eyes go to X and the head topples. No red: the runner is still alive."""
    awake,big,out=[head(92,157,k) for k in(0,1.25,1)]; gl=r.outline(r.pre(art('glove',86)),4); fr=[]
    for f in range(n):
        o=blank(); d=awake if f<3 else big if f<5 else out
        hx={3:9,4:11,5:9,6:7,7:6}.get(f,6 if f>7 else 0); ang={3:9,4:12,5:9,6:7}.get(f,6 if f>6 else 0); dy=0; sc={0:1.1,1:1.05,3:.95,4:.98}.get(f,1)
        if f>=10: t=(f-10)/(n-11); ang=6+44*ease(t,2.4); hx=6-20*ease(t); dy=20*t*t
        r.over(o,r.warp(r.outline(d,4),hx,dy,ang,(157,168),sc))
        gx={0:56,1:68,2:80,3:93,4:92,5:86,6:79,7:72,8:65,9:59}.get(f)   # in fast, out slower
        if gx is not None:
            if 3<=f<8:
                k=(f-2)/3; q=min(1,k)
                for a in np.radians([-128,-98,-68,68,98,128]):
                    p=[(133+np.cos(a)*w,130+np.sin(a)*w*1.3) for w in(24+9*q,24+9*q+15*q*(1-max(0,k-1)*.7))]
                    r.line(o,p,INK,6); r.line(o,p,CREAM,3)
            r.over(o,r.warp(gl,gx-128,4,-90,(128,128),{3:1.08,4:1.04}.get(f,1))*(1 if f<7 else (10-f)/4))
        fr.append(r.finish(r.warp(o,-7,0),fades(f,n)))
    return fr
def kill(n=42):
    """The red skull takes a hole and the red drains down to the bone."""
    bone=r.material(V,False); red=r.dress(bone,r.RED,V,62,False); dead=bone.copy(); dead[...,:3]*=.93
    ho=r.hole(bone[...,3],126.5,105,9.5,V,V['sk'][1],14); fr=[]
    for f in range(n):
        lv=np.clip((f-12)/16,0,1); d=r.pre(r.drain(red,dead,float(lv),r.RED,62) if lv<1 else dead)
        if f>=HIT: r.over(d,ho)
        sc,dy=punch(f); dy+=30*max(0,(f-31)/11)**2
        fr.append(r.finish(r.over(blank(),r.warp(r.outline(d,4),0,dy,0,(128,128),sc)),fades(f,n)))
    return fr
def shield(n=32,fall=8):
    """The blue shield cracks and bursts into five pieces."""
    blue=r.dress(r.material(V,True),r.BLUE,V,82,True); a=blue[...,3]; seeds=[(100,95),(152,88),(160,132),(104,140),(131,170)]; spin=[-50,45,60,-55,25]; c=(128,122)
    u,w=[(r.noise(N,N,s,22,2)-.5)*14 for s in(43,44)]; d=np.array([np.hypot(X+u-x,Y+w-y) for x,y in seeds]); o=np.sort(d,0); lab,gap=d.argmin(0),o[1]-o[0]
    def cracked(im,k,wide):   # the borders of the pieces show as cracks first
        reach=np.hypot(X-128,Y-115)<k*150; m=np.clip((wide-gap)/.8+.5,0,1)*reach*a; lit=np.clip((wide+1.4-np.roll(gap,(-2,-2),(0,1)))/.8+.5,0,1)*reach*a
        r.over(im,r.solid(lit*.55,(1,.97,.9))); r.over(im,r.solid(m,INK))
    fr=[]
    for f in range(n):
        o=blank(); im=r.pre(blue)
        if f<fall:
            if f>=HIT: cracked(im,min(1,(f-HIT+1)/4),1.5 if f<fall-2 else 2.6)
            sc,dy=punch(f); r.over(o,r.warp(r.outline(im,4),0,dy,0,c,sc))
        else:
            t=(f-fall+1)/60
            for i,(x,y) in enumerate(seeds):
                p=r.outline(im*cv2.GaussianBlur((lab==i).astype(np.float32),(0,0),.7)[...,None],4)
                v=np.array([x-c[0],y-c[1]]); v=v/max(np.hypot(*v),1); q=42*(1-np.exp(-9*t))
                r.over(o,r.warp(p,v[0]*q,v[1]*q*.6+120*t*t,spin[i]*ease(t/.45,1.6),(x,y)))
        fr.append(r.finish(o,fades(f,n)))
    return fr
MARKS=dict(KnockPunch=knock,KillHole=kill,ShieldShatter=shield)
def job(k):
    cv2.setNumThreads(2); fr=MARKS[k](); rows=-(-len(fr)//8); o=np.zeros((rows*256,2048,4),np.float32)
    for i,c in enumerate(fr): o[i//8*256:i//8*256+256,i%8*256:i%8*256+256]=c
    cv2.imwrite(str(HERE.parent/f'{k}.png'),cv2.cvtColor((o*255+.5).astype(np.uint8),cv2.COLOR_RGBA2BGRA)); return k,len(fr),rows
if __name__=='__main__':
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(3) as ex:
        for x in ex.map(job,MARKS): print(*x,flush=True)
