"""YardProps sheet, 1024: pine boards, oiled wood, container and locker paint, concrete, target print, rubber, steels. OpenGL normal.
Bases from Assets/Shared/Materials/Dock07 (gate paint, steel, wall, rubber); wood recipe of the chest of drawers. The concepts only gave tone and mark positions.
T_YardProps_Tint.png (512, one channel) is 1 where paint may be recoloured: colour = BaseColor * lerp(1, Tint / Reference, mask), linear. See tint.json."""
import json
from pathlib import Path
import cv2
import numpy as np
HERE = Path(__file__).resolve().parent; DOCK = HERE.parents[3]/'Assets/Shared/Materials/Dock07'
N, PAD, rng = 1024, 5, np.random.default_rng(1222)
R = dict(paint=(6,6,436,470), planks=(6,488,436,330), bwood=(6,830,436,110), batten=(6,952,436,30), crail=(6,994,436,24),
 ldoor=(454,6,120,536), lpaint=(586,6,174,480), plate=(586,498,50,44), rcast=(648,498,50,44), linner=(710,498,50,44),
 target=(772,6,246,451), rubber=(772,469,150,73), foam=(934,469,84,73), concrete=(454,554,564,282),
 cend=(454,848,102,170), inner=(568,848,100,170), ply=(680,848,94,170), black=(786,848,232,36), galv=(786,896,232,22),
 wbevel=(786,930,232,9), bbevel=(786,951,232,9), lbevel=(786,972,232,9), cbevel=(786,993,232,9))
col=np.zeros((N,N,3),'f4'); H=np.zeros((N,N),'f4'); ro=np.full((N,N),.6,'f4'); me=np.zeros((N,N),'f4'); ao=np.ones((N,N),'f4'); tint=np.zeros((N,N),'f4')
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
lin=lambda *c:(np.array(c,'f4')/255)**2.2
def an(h,w,sx,sy):
    p=int(3*max(sx,sy))+2; a=cv2.GaussianBlur(rng.standard_normal((h+2*p,w+2*p)).astype('f4'),(0,0),sigmaX=sx,sigmaY=sy)[p:p+h,p:p+w]; return (a-a.mean())/(a.std()+1e-6)
def put(n,c,h,r,m=0,a=1,t=0):
    x,y,w,hh=R[n]; s=np.s_[y-PAD:y+hh+PAD,x-PAD:x+w+PAD]
    for dst,v in((col,c),(H,h),(ro,r),(me,m),(ao,a),(tint,t)):
        v=np.asarray(v,'f4'); v=np.broadcast_to(v,(hh,w)+dst.shape[2:]); dst[s]=np.pad(v,((PAD,PAD),(PAD,PAD))+((0,0),)*(v.ndim-2),'edge')
def dock(name,h,w,ppm_scale=1.):
    """Shared base as (lightness around 1, roughness, height) at this region's scale."""
    k=int(1024*ppm_scale); g=lambda t:cv2.resize(cv2.imread(str(DOCK/name/f'{name}_{t}.png')),(k,k),interpolation=cv2.INTER_AREA).astype('f4')/255
    b,o=g('basecolor').mean(2)**2.2,g('orm')[:,:,1]; yy,xx=np.arange(h)%k,np.arange(w)%k
    b=b[yy][:,xx]; return b/b.mean(),o[yy][:,xx]
def grid(h,w): return np.mgrid[:h,:w].astype('f4')
def line(h,w,p,q,t):
    yy,xx=grid(h,w); p,q=np.array(p,'f4'),np.array(q,'f4'); d=q-p; L=np.hypot(*d); u=((xx-p[0])*d[0]+(yy-p[1])*d[1])/L; v=((xx-p[0])*-d[1]+(yy-p[1])*d[0])/L
    return np.exp(-(v/t)**2)*ss(0,L*.15,u)*ss(L,L*.75,u)
# --- wood
def wood(h,w,tone,k=1.,bend=1.,gain=1.):
    """Grain along y, the recipe of the approved chest of drawers with another tone."""
    warp=(an(h,w,26*k,150*k)*7+an(h,w,9*k,70*k)*1.6)*bend; yy,xx=grid(h,w); samp=lambda a:cv2.remap(a.astype('f4'),xx+warp,yy,1,borderMode=cv2.BORDER_REFLECT)
    ring=samp(np.sin((xx/(13*k)+an(h,w,40*k,260*k)*1.6)*2*np.pi)); fib=samp(an(h,w,1.0,26*k)*.7+an(h,w,2.4,70*k)*.5); fine=samp(an(h,w,.6,8*k)); pore=ss(1.7,2.5,samp(an(h,w,.62,7)))
    low=an(h,w,18*k,60*k); streak=ss(.7,2.3,samp(an(h,w,3.2*k,90*k)))
    v=1+ring*.055+fib*.085+fine*.06+low*.06-pore*.14-streak*.08; hue=(low*.7+ring*.4+fib*.25)*.055
    v=1+(v-1)*gain; v=v+1.0*(v-cv2.GaussianBlur(v.astype('f4'),(0,0),sigmaX=1.4,sigmaY=.6)); c=np.asarray(tone)*np.clip(v,.15,3)[...,None]**np.array([.85,1.05,1.25],'f4')*np.stack([1+hue*.3,1+hue,1+hue*1.6],2)
    return np.clip(c,.004,.9).astype('f4'),fib*.30+fine*.30-pore*1.1,np.clip(.50+fine*.02-fib*.015+pore*.12,.2,.9)
def across(h,w,*a,**k): return [np.swapaxes(v,0,1).copy() for v in wood(w,h,*a,**k)]
def knot(c,h,x,y,r):
    yy,xx=grid(*h.shape); d=np.hypot((xx-x)/1.7,yy-y)/r+an(*h.shape,3,3)*.06; k=np.exp(-d**2*1.1); c*=(1-np.array([.42,.56,.66],'f4')*(k*(.72+.28*np.sin(d*8)))[...,None]); h-=k*.8
def dent(c,hh,r,cx,cy,rx,ry,raw):
    yy,xx=grid(*hh.shape); d=np.hypot((xx-cx)/rx,(yy-cy)/ry)+an(*hh.shape,2.2,2.2)*.13; m=ss(1.1,.45,d)*.85
    c[:]=c*(1-m[...,None])+m[...,None]*np.asarray(raw)*(1+.14*an(*hh.shape,5,.8))[...,None]; c*=(1-.18*np.exp(-((d-1.05)/.16)**2))[...,None]; hh-=ss(1.1,.1,d)*8; r+=m*.2
PINE,BROWN=lin(205,164,119),lin(121,72,43)
x,y,w,h=R['planks']; n=5; sw=h/n; c=np.zeros((h,w,3),'f4'); hh=np.zeros((h,w),'f4'); r=hh.copy()
for i in range(n):
    a,b=round(i*sw),round((i+1)*sw); q=across(b-a,w,PINE*(1+.05*rng.standard_normal()),.55,.10,.62); c[a:b],hh[a:b],r[a:b]=q
for kx,ky,kr in((.61,.27,6),(.53,.71,8),(.20,.45,5),(.86,.12,5),(.35,.90,5),(.08,.63,4)): knot(c,hh,kx*w,ky*h,kr)
A=np.ones((h,w),'f4'); ys=np.arange(h)
for i in range(1,n):
    d=np.abs(ys-i*sw); g=np.exp(-(d/1.7)**2); c*=(1-.84*g+.09*np.exp(-((d-3.6)/1.3)**2))[:,None,None]; hh-=9*g[:,None]; A*=(1-.6*g)[:,None]
low=(ss(.84,1.03,ys/h)[:,None]*(.62+.12*an(h,w,40,6))).clip(0,.7); c=c*(1-low[...,None])+low[...,None]*c.mean(2,keepdims=True)*np.array([.92,.78,.60],'f4'); r=r+low*.18
put('planks',c,hh,r+.08,0,A)
x,y,w,h=R['batten']; c,hh,r=across(h,w,PINE*1.03,.5,.10,.62); dent(c,hh,r,.44*w,h*.35,11,8,lin(150,104,62)); dent(c,hh,r,.71*w,h*.95,14,6,lin(150,104,62)); knot(c,hh,.27*w,h*.5,4); put('batten',c,hh,r+.08)
x,y,w,h=R['bwood']; c,hh,r=across(h,w,BROWN,.75,.4,1.7); put('bwood',c,hh*.8,r-.03)
x,y,w,h=R['ply']; c,hh,r=wood(h,w,PINE*np.array([1.02,1.0,.95],'f4'),1.7); g=c/PINE; c=PINE*(1+(g-1)*.55)
HOLES=[(.22,.21),(.75,.10),(.61,.35),(.12,.56),(.24,.77),(.72,.78)]  # across the wide part of the board, seen from the front, 0 at the top
def hole(c,hh,r,cx,cy,k,raw):
    yy,xx=grid(*hh.shape); a=np.arctan2(yy-cy,xx-cx); d=np.hypot(xx-cx,yy-cy)/k; star=1.55+.55*np.cos(a*7+cx)*np.cos(a*3+cy); t=ss(star+.35,star-.25,d); c[:]=c*(1-t[...,None])+t[...,None]*np.asarray(raw); q=ss(1.05,.75,d); c*=(1-.94*q)[...,None]; hh+=t*3-q*9; r[:]=r*(1-t)+.8*t
for u,v in HOLES: hole(c,hh,r,(1-u)*w,(30+v*80)/110*h,1.6,lin(228,194,150))
put('ply',c.astype('f4'),hh*.4,r+.08)
# --- paint
def paint(h,w,base,scale=.5,streak=.0):
    b,o=dock('gate',h,w,scale); v=1+(b-1)*.55+.012*an(h,w,1,1)
    if streak: v=v-streak*ss(.8,2.4,an(h,w,2.6,60))-.6*streak*ss(1.2,2.6,an(h,w,7,120))
    return (np.asarray(base)*v[...,None]).astype('f4'),an(h,w,1.2,1.2)*.08,.44+(o-o.mean())*.55+.01*an(h,w,1,1)
RUST=lin(88,55,37); STEEL=np.array([.40,.39,.375],'f4'); TEAL,GREEN=lin(52,82,83),lin(110,119,108)
def rust(c,hh,r,m,t,mask,colour=RUST):
    q=mask[...,None]; c[:]=c*(1-q)+q*np.asarray(colour)*(1+.28*an(*hh.shape,1.6,1.6))[...,None].clip(.3,2); hh-=mask*2.2; r[:]=r*(1-mask)+.78*mask; t*=(1-mask)
def chips(h,w,d,amount,s=2.4):
    """Paint lost near edges. d is the distance to the edge in pixels."""
    return ss(.15,.55,an(h,w,s*1.7,s)*.55+an(h,w,s*4,s*2)*.5-d*.20+amount-1.)
x,y,w,h=R['paint']; c,hh,r=paint(h,w,TEAL,.6,.085); t=np.ones((h,w),'f4'); yy,xx=grid(h,w)
for p,q,s in(((.22*w,.30*h),(.36*w,.20*h),.7),((.24*w,.34*h),(.40*w,.22*h),.6),((.66*w,.52*h),(.78*w,.43*h),.6)): g=line(h,w,p,q,s)*.42; c=c*(1-g[...,None])+g[...,None]*TEAL*2.4; r+=g*.1
dirt=ss(.86,1.02,yy/h)*(.4+.15*an(h,w,16,6)); c=c*(1-dirt[...,None])+dirt[...,None]*lin(62,68,62); rust(c,hh,r,0,t,ss(3.0,3.5,an(h,w,2.2,2.6))*ss(.55,.95,yy/h)*.9); put('paint',c,hh,r,0,1,t)
x,y,w,h=R['crail']; c,hh,r=paint(h,w,TEAL*1.06,.5); t=np.ones((h,w),'f4'); yy,xx=grid(h,w); d=np.minimum(yy,h-1-yy); rust(c,hh,r,0,t,chips(h,w,d,.62,1.6)); put('crail',c,hh,r,0,1,t)
x,y,w,h=R['rcast']; c,hh,r=paint(h,w,TEAL*.80,.5); t=np.ones((h,w),'f4'); yy,xx=grid(h,w); d=np.minimum(np.minimum(yy,h-1-yy),np.minimum(xx,w-1-xx)); rust(c,hh,r,0,t,chips(h,w,d,1.55,1.4))
q=np.hypot((xx-w/2+.5)/(w*.25),(yy-h/2+.5)/(h*.29)); g=ss(1.1,.9,q); rust(c,hh,r,0,t,np.exp(-((q-1.12)/.12)**2)*.7); c*=(1-.95*g)[...,None]; hh-=g*7; t*=1-g; put('rcast',c,hh,r,0,1-.6*g,t)
x,y,w,h=R['inner']; c,hh,r=paint(h,w,lin(166,166,161),.4,.05); yy,xx=grid(h,w); g=ss(.75,1.02,yy/h)*.35; c=c*(1-g[...,None])+g[...,None]*lin(100,88,74)
# four waves of the sheet, matching the folds of ShippingContainer/build.py: hollow, slope, crest, slope
c=c*np.interp((xx/w*4)%1,[0,.03,.25,.30,.47,.52,.75,.80,.97,1],[.62,.66,.66,.80,.86,1.08,1.08,.74,.66,.62])[...,None].astype('f4'); put('inner',c,hh,r+.12)
def black(h,w,edge,b=.020):
    n_=an(h,w,5,3); f=an(h,w,14,.7); c=np.ones((h,w,3),'f4')*np.array([b,b*1.02,b*1.05],'f4')*(1+.16*n_+.10*f)[...,None]; r=.43+.05*n_+.03*f; hh=f*.12+n_*.15; m=np.zeros((h,w),'f4')
    if edge: yy,xx=grid(h,w); d=np.minimum(np.minimum(yy,h-1-yy),np.minimum(xx,w-1-xx)); k=ss(.9,.0,d+an(h,w,20,2.)*.25)*edge; m=k*.95; c=c*(1-k[...,None])+k[...,None]*STEEL; r=r*(1-k)+.34*k
    return c.astype('f4'),hh,r,m
def rivet(c,hh,r,m,cx,cy,k=1.):
    yy,xx=grid(*hh.shape); d=np.hypot(xx-cx,yy-cy)/k; hh+=ss(3.4,1.4,d)*5; c*=(1-.6*np.exp(-((d-4)/.9)**2))[...,None]; q=np.exp(-(((xx-cx+.7)**2+(yy-cy+1)**2)/(3.2*k*k)))*.75; c[:]=c*(1-q[...,None])+q[...,None]*STEEL; m[:]=np.maximum(m,q); r[:]=r*(1-q)+.32*q
x,y,w,h=R['black']; put('black',*black(h,w,.45))
x,y,w,h=R['plate']; c,hh,r,m=black(h,w,1.,.026)
for cx,cy in((9,9),(w-10,9),(9,h-10),(w-10,h-10)): rivet(c,hh,r,m,cx,cy)
put('plate',c,hh,r,m)
x,y,w,h=R['galv']; b,o=dock('steel',w,h,.5); b,o=b.T,o.T; c=(lin(178,179,176)*(1+(b-1)*.6+.05*an(h,w,9,6))[...,None]).astype('f4'); g=ss(1.9,2.6,an(h,w,3,2))*.5; c=c*(1-g[...,None])+g[...,None]*RUST; put('galv',c,(b-1)*.6,.46+.04*an(h,w,8,5)+g*.3,.85*(1-g))
# locker
x,y,w,h=R['lpaint']; c,hh,r=paint(h,w,GREEN,.6); t=np.ones((h,w),'f4'); yy,xx=grid(h,w); m=np.zeros((h,w),'f4')
for cx,cy in((8,12),(8,h-13),(w-9,12),(w-9,h-13)):
    d=np.hypot(xx-cx,yy-cy); hh+=ss(3.6,1.6,d)*5; c*=(1-.5*np.exp(-((d-4.3)/.9)**2))[...,None]; q=ss(2.6,1.2,d)*.8; c=c*(1-q[...,None])+q[...,None]*STEEL*.8; m=np.maximum(m,q); t*=1-q
q=ss(6,1,h-yy+np.minimum(xx,w-xx)*.35+an(h,w,3,3)*1.6)*.9; rust(c,hh,r,0,t,q,STEEL*.55); put('lpaint',c,hh,r,m,1,t)
x,y,w,h=R['ldoor']; c,hh,r=paint(h,w,GREEN*1.03,.6); t=np.ones((h,w),'f4'); m=np.zeros((h,w),'f4'); A=np.ones((h,w),'f4'); yy,xx=grid(h,w)
for top in(.052,.800):
    for i in range(6):
        cy=(top+.012+i*.0262)*h; sx=ss(.235*w,.27*w,xx)*ss(.765*w,.73*w,xx); u=yy-cy; hh+=sx*6.5*np.clip((u+4)/7.5,0,1)*(u<3.5); s=np.exp(-((u-5)/1.5)**2)*sx; c*=(1-.80*s)[...,None]; A*=1-.6*s; t*=1-.5*s; c*=(1+.14*np.exp(-((u-1.5)/1.8)**2)*sx)[...,None]
lx,ly,lw,lh=.31*w,.265*h,.34*w,.040*h; d=np.maximum(np.abs(xx-lx-lw/2)-lw/2,np.abs(yy-ly-lh/2)-lh/2); q=ss(1.,0.,np.abs(d+1.6)-1.4); c=c*(1-q[...,None])+q[...,None]*lin(165,160,150); m=np.maximum(m,q*.9); r=r*(1-q)+.36*q; t*=1-q; hh+=q*4; c*=(1-.45*np.exp(-((d-1)/1.)**2)-.3*np.exp(-((d+4)/1.)**2))[...,None]
for p,q_ in(((.53*w,.425*h),(.71*w,.375*h)),((.43*w,.70*h),(.69*w,.61*h))): g=line(h,w,p,q_,.4)*.5; c=c*(1-g[...,None])+g[...,None]*lin(205,205,190); hh-=g*1.5; r+=g*.1
d=np.minimum(np.minimum(yy,h-1-yy),np.minimum(xx,w-1-xx)); near=ss(26,2,np.hypot(np.minimum(xx,w-1-xx)*1.2,h-yy))+.55*ss(40,8,np.hypot(xx,yy-.5*h)); q=ss(.1,.5,an(h,w,2.2,2.6)*.35+near-.72-d*.12); rust(c,hh,r,0,t,q,STEEL*.6); m=np.maximum(m,q*.7)
put('ldoor',c,hh,r,m,A,t)
x,y,w,h=R['linner']; c,hh,r=paint(h,w,GREEN*.86,.3); put('linner',c,hh,r+.06,0,.85,1)
# --- target print
x,y,w,h=R['target']; P=h/110; c,hh,r=wood(h,w,PINE*1.05,1.5); c=PINE*(1+(c/PINE-1)*.5); yy,xx=grid(h,w); Y,Z=(xx-w/2+.5)/(w/60),180-(yy+.5)/P
def board(i):
    wide=np.maximum.reduce([np.abs(Y)-30+i,Z-150+i,70+i-Z,(np.abs(Y)+Z-175)/2**.5+i]); head=np.maximum.reduce([np.abs(Y)-12.5+i,Z-180+i,140-Z,(np.abs(Y)+Z-189.5)/2**.5+i]); return np.minimum(wide,head)
ink=ss(.18,-.18,board(2.4)+.03*an(h,w,1.5,1.5)); K=(lin(52,53,55)*(1+.10*an(h,w,1.3,1.3)+.07*an(h,w,20,14))[...,None]).clip(.005,1)
rc=np.hypot(Y,Z-112); ring=np.zeros((h,w),'f4')
for q in(26,19,12.5): ring=np.maximum(ring,ss(.42,.18,np.abs(rc-q)))
ring=np.maximum(ring,ss(.42,.18,np.abs(np.hypot(Y,Z-165)-5))); K=K*(1-ring[...,None])+ring[...,None]*lin(222,206,178); o=ss(4.7,4.4,rc); K=K*(1-o[...,None])+o[...,None]*lin(214,112,38)
worn=ink*(1-.6*ss(2.9,3.4,an(h,w,2,1.5))); c=c*(1-worn[...,None])+worn[...,None]*K; r=r*(1-ink)+.68*ink; hh=hh*(1-.6*ink)*.5
for u,v in HOLES: hole(c,hh,r,u*w,(30+v*80)*P,3.9,lin(228,194,150))
put('target',c.astype('f4'),hh,r+.06)
# --- rubber, foam
x,y,w,h=R['rubber']; b,o=dock('rubber',h,w,.4); yy,xx=grid(h,w); d=np.minimum(np.minimum(yy,h-1-yy),np.minimum(xx,w-1-xx)); rib=.5+.5*np.cos((yy-4)/(h-8)*2*np.pi*13); q=ss(3,5,d); c=np.ones((h,w,3),'f4')*lin(43,44,45)*(b**.35*(1-.55*(1-rib)*q))[...,None]; put('rubber',c,rib*q*2.6+(1-q)*2.6,.74+.04*an(h,w,6,3),0,1-.35*(1-rib)*q)
x,y,w,h=R['foam']; f=an(h,w,.9,.9); put('foam',lin(56,57,59)*(1+.16*f)[...,None],f*.9,np.full((h,w),.93))
# --- concrete: v unrolls top 20, wall 64.2, slope 28.3, foot 12 cm from the top of the region
CON=lin(158,155,149)
def concrete(h,w,ppc):
    b,_=dock('wall',h,w,.55); s,_=dock('stone',h,w,.8); v=1+(b-1)*.9+(s-1)*.10+.030*an(h,w,1,1)+.045*an(h,w,24,16); c=CON*v[...,None]**np.array([1,1.03,1.08],'f4'); hh=(b-1)*2.2+an(h,w,.9,.9)*.18; r=.83+.03*an(h,w,9,7)
    yy,xx=grid(h,w)
    for _ in range(int(h*w/900)):
        cx,cy,k=rng.uniform(0,w),rng.uniform(0,h),rng.uniform(.5,1.15); x0,y0=int(max(cx-5,0)),int(max(cy-5,0)); s_=np.s_[y0:y0+10,x0:x0+10]; g=np.exp(-(((xx[s_]-cx)**2+(yy[s_]-cy)**2)/(k*k)))*.75; c[s_]*=(1-g[...,None]*.75); hh[s_]-=g*3
    return c.astype('f4'),hh,r
def rubble(c,hh,r,m):
    h,w=hh.shape; pts=np.stack([rng.uniform(0,w,h*w//22),rng.uniform(0,h,h*w//22)],1); yy,xx=np.nonzero(m>.02); d=np.hypot(xx[:,None]-pts[:,0],yy[:,None]-pts[:,1]); i=np.argsort(d,1)[:,:2]; a,b=np.take_along_axis(d,i,1).T; pal=np.array([lin(178,164,140),lin(140,130,116),lin(196,180,150),lin(120,113,104)]); e=ss(.2,1.7,b-a)
    q=m[yy,xx][:,None]; c[yy,xx]=c[yy,xx]*(1-q)+q*pal[i[:,0]%4]*(.32+.68*e)[:,None]; hh[yy,xx]+=q[:,0]*(e*4-5); rim=np.exp(-((m-.5)/.22)**2)*.4; c*=(1-rim*(m>.02))[...,None]
x,y,w,h=R['concrete']; c,hh,r=concrete(h,w,2.8); yy,xx=grid(h,w); K=h/124.5; vt,vs,vf=20*K,84.2*K,112.5*K
for v in(vt+22*K,vt+43*K,vs+14*K): g=np.exp(-((yy-v-an(h,w,60,1)*.0)/.8)**2); c*=(1-.20*g*(.7+.3*an(h,w,20,1)))[...,None]; hh-=g*1.4
sm=ss(.5,2.0,an(h,w,3.2,46)+.5*an(h,w,24,40))*ss(vt+4,vt+22*K,yy)*ss(vs+6,vs-26*K,yy); c*=(1-.24*sm)[...,None]
band=ss(vt+2.2*K,vt+2.8*K,yy)*ss(vt+11.8*K,vt+11.2*K,yy)*(1-ss(1.35,1.7,an(h,w,1.3,1.5)+.6*an(h,w,18,7))); Yc=lin(214,160,44)*(1+.08*an(h,w,12,8)+.04*an(h,w,1,1))[...,None]; c=c*(1-.95*band[...,None])+.95*band[...,None]*Yc*(1-.25*sm)[...,None]; r=r-.2*band; hh+=band*.6
di=ss(vf-3*K,h,yy+an(h,w,12,5)*2.4)*.72; c=c*(1-di[...,None])+di[...,None]*lin(92,86,74); m=np.zeros((h,w),'f4')
for cx,cy,rx,ry in((w,vt+1*K,19,16),(0,vt+1*K,10,9),(0,h-3*K,12,12),(w,h-2*K,20,14)): m=np.maximum(m,ss(1.1,.85,np.hypot((xx-cx)/rx,(yy-cy)/ry)+an(h,w,4,4)*.10))
c*=(1+.20*ss(4,0,np.minimum(xx,w-1-xx)))[...,None]; c*=(1-.22*np.exp(-((yy-vs)/2.2)**2)+.10*ss(vs+3,vs+16,yy)*ss(vf+2,vf-4,yy)+.16*np.exp(-((yy-vf)/2.)**2))[...,None]; rubble(c,hh,r,m); put('concrete',c,hh,r+m*.06)
x,y,w,h=R['cend']; c,hh,r=concrete(h,w,1.7); yy,xx=grid(h,w); di=ss(.86*h,h,yy+an(h,w,9,4)*2)*.7; c=c*(1-di[...,None])+di[...,None]*lin(92,86,74); g=ss(3.6,2.6,np.abs(xx-w/2+.5))*ss(.64*h,.62*h,yy); c*=(1-.42*g)[...,None]; hh-=g*7; m=np.zeros((h,w),'f4')
for cx,cy,rx,ry in((.33*w,0,11,9),(w,h-2,12,9),(0,h-2,8,7)): m=np.maximum(m,ss(1.1,.85,np.hypot((xx-cx)/rx,(yy-cy)/ry)+an(h,w,4,4)*.10))
rubble(c,hh,r,m); put('cend',c,hh,r,0,1-.35*g)
# --- worn edges, light and thin
def edge(n,c,k,r,var,m=0,t=0): x,y,w,h=R[n]; put(n,np.asarray(c)*np.clip(k+var*an(h,w,16,1.5),.6,2.4)[...,None],np.zeros((h,w)),np.full((h,w),r),m,1,t)
edge('wbevel',PINE*np.array([1,1.03,1.1],'f4'),1.22,.56,.12); edge('bbevel',BROWN*np.array([.95,1.02,1.15],'f4'),1.65,.42,.28); edge('lbevel',GREEN,1.28,.40,.10,0,1); edge('cbevel',CON,1.22,.82,.10)
S=.115; dy,dx=np.gradient(H); n=np.stack([-dx*S,dy*S,np.ones_like(H)],2); n/=np.linalg.norm(n,axis=2,keepdims=True)
sr=lambda v:np.where(v<=.0031308,12.92*v,1.055*np.clip(v,1e-6,1)**(1/2.4)-.055)
def out(tag,v): cv2.imwrite(str(HERE/f'T_YardProps_{tag}.png'),(np.clip(v,0,1)*255+.5).astype('u1')[...,::-1] if v.ndim==3 else (np.clip(v,0,1)*255+.5).astype('u1'))
out('BaseColor',sr(np.clip(col,0,1))); out('Normal',n*.5+.5); out('ORM',np.stack([ao,np.clip(ro,.05,1),me],2)); out('Tint',cv2.resize(tint,(512,512),interpolation=cv2.INTER_AREA))
json.dump(R,open(HERE/'regions.json','w')); f=lambda c:[round(float(v),4) for v in c]
json.dump({'formula':'BaseColor * lerp(1, Tint / Reference, mask), linear','ShippingContainer':{'reference':f(TEAL),'variants':{'Teal':f(TEAL),'Rust red':f(lin(132,58,46)),'Navy':f(lin(44,64,98)),'Grey':f(lin(128,131,130)),'Ochre':f(lin(176,126,48))}},
 'Locker':{'reference':f(GREEN),'variants':{'Green':f(GREEN),'Blue':f(lin(72,98,122)),'Grey':f(lin(140,143,142)),'Red':f(lin(128,56,48))}}},open(HERE/'tint.json','w'),indent=1)
