# Dress the measured motion of the previous atlases with the bone and ceramic art.
# python Assets/Interface/HUD/SafeBase/Source/render.py writes BoneKill.png and CeramicBreak.png.
import sys, numpy as np, cv2
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor
import track
H=Path(__file__).resolve().parent; ROOT=H.parents[4]; OUT=H.parent; S=2; N=256*S
DRAFT=False; FK=(3,6,14,23,31,44); FS=(3,5,10,15,24,40)
def rd(p): 
    a=cv2.imread(str(p),-1)
    return cv2.cvtColor(a,cv2.COLOR_BGRA2RGBA if a.shape[2]==4 else cv2.COLOR_BGR2RGBA).astype(np.float32)/255
def lum(c): return c[...,0]*.3+c[...,1]*.59+c[...,2]*.11
def hexc(h): return np.array([int(h[i:i+2],16) for i in(1,3,5)],np.float32)/255
def ramp(l,cols):
    x=np.linspace(0,1,len(cols)); c=np.array([hexc(k) for k in cols])
    return np.stack([np.interp(l,x,c[:,i]) for i in range(3)],-1).astype(np.float32)
def noise(h,w,seed,base=5,oct=4):
    r=np.random.default_rng(seed); o=np.zeros((h,w),np.float32); amp=1
    for k in range(oct):
        n=base*2**k; o+=amp*cv2.resize(r.random((n,n)).astype(np.float32),(w,h),interpolation=cv2.INTER_CUBIC); amp*=.55
    return (o-o.min())/(o.max()-o.min())
def cut(name):
    a=rd(H/f'{'skull' if name=='skull4' else 'shield'}.png')[...,:3]; mn=a.min(2); h,w=mn.shape
    n,l=cv2.connectedComponents((mn>.82).astype(np.uint8)); bg=l==l[2,2]
    inner=(mn>.93)&~bg; n,l2,s,_=cv2.connectedComponentsWithStats(inner.astype(np.uint8))
    if name=='skull2':
        for i in range(1,n):
            if s[i,4]>500: a[cv2.dilate((l2==i).astype(np.uint8),np.ones((7,7)))>0]=.03
    al=cv2.GaussianBlur(cv2.erode((~bg).astype(np.float32),np.ones((3,3))),(0,0),1)
    y,x=np.where(al>.5); return np.dstack([a,al])[y.min()-3:y.max()+4,x.min()-3:x.max()+4]
def place(art,cx,cy,height):
    k=height*S/art.shape[0]; w=round(art.shape[1]*k); im=cv2.resize(art,(w,round(height*S)),interpolation=cv2.INTER_AREA)
    o=np.zeros((N,N,4),np.float32); x=round(cx*S-w/2); y=round(cy*S-im.shape[0]/2); o[y:y+im.shape[0],x:x+w]=im; return o
def pre(c): c=c.copy(); c[...,:3]*=c[...,3:]; return c
def over(b,t): b[:]=t+b*(1-t[...,3:]); return b
def solid(mask,col): m=np.clip(mask,0,1)[...,None]; return np.concatenate([m*np.asarray(col,np.float32),m],-1).astype(np.float32)
def warp(im,dx,dy,ang=0,c=(0,0),sc=1):
    M=cv2.getRotationMatrix2D((c[0]*S,c[1]*S),-ang,sc); M[0,2]+=dx*S; M[1,2]+=dy*S
    return cv2.warpAffine(im,M,(N,N),flags=cv2.INTER_LINEAR)
def outline(im,px,col=(.03,.03,.035),a=.95):
    d=cv2.GaussianBlur(cv2.dilate(im[...,3],cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(2*px+1,)*2)),(0,0),.7)
    return over(solid(d*a,col),im)
STEEL=['#0a0c0e','#282e33','#4d565d','#87929a','#e2e8eb']; OLIVE=['#0b0c08','#2f3426','#565d45','#8b9174','#d5d8bf']
BLACK=['#07080a','#1c1f23','#3a3f45','#6d747b','#c9ced2']; BRASS=['#120a04','#59401a','#9c7330','#d3ab5a','#fff0bd']
BONE=['#0d0907','#4d4335','#8f846e','#c9bfa6','#f3ecd9']; CERAM=['#0a0c0f','#3f474e','#79838b','#aeb7bd','#eef2f4']
V=[dict(id='steel',sk=('skull4',STEEL,.56),sh=('shield1',STEEL,1.02),wear=.17,mode='paint',hole='metal'),
   dict(id='plate',sk=('skull4',BLACK,.62),sh=('shield2',BLACK,1.25),wear=.15,mode='stripes',hole='fibre'),
   dict(id='grenade',sk=('skull5',OLIVE,.86),sh=('shield1',OLIVE,1.15),wear=.36,mode='spray',hole='metal'),
   dict(id='bone',sk=('skull4',BONE,.74),sh=('shield4',CERAM,.92),wear=.12,mode='glaze',hole='chip'),
   dict(id='brass',sk=('skull5',BRASS,.98),sh=('shield1',STEEL,.95),wear=.09,mode='enamel',hole='metal')]
RED=(.74,.07,.06); BLUE=(.04,.25,.76)
def dress(base,ink,v,seed,shield):
    c,a=base[...,:3],base[...,3]; l=lum(c); ys,xs=np.where(a>.5); y0,y1,x0,x1=ys.min(),ys.max(),xs.min(),xs.max()
    n=noise(N,N,seed,9); fine=noise(N,N,seed+1,40,3)
    edge=np.clip((l-cv2.GaussianBlur(l,(0,0),3))*7,0,1); wear=.62*n+.38*fine+.42*edge
    keep=np.clip((np.quantile(wear[a>.5],1-v['wear'])-wear)*16+.5,0,1); l=np.clip(l/np.quantile(l[a>.5],.93),0,1)
    yy,xx=np.mgrid[0:N,0:N].astype(np.float32); u=(xx-x0)/(x1-x0); w=(yy-y0)/(y1-y0)
    if v['mode']=='stripes':
        t=(u*.8+w) if shield else (u*.75+w)
        band=((t>.66)&(t<.92))|((t>1.02)&(t<1.28)) if shield else ((t>.44)&(t<.80))|((t>.92)&(t<1.28))
        keep=keep*cv2.GaussianBlur(band.astype(np.float32),(0,0),.8)
    shade=.20+.92*l
    p=np.array(ink)*shade[...,None]
    if v['mode']=='glaze': p=np.array(ink)*(.12+1.0*l[...,None])+.04*l[...,None]; keep=np.clip(keep*.95+.25*(1-edge),0,.95)
    if v['mode']=='enamel': p=p*1.04+np.clip(l-.8,0,1)[...,None]*1.5
    if v['mode']=='spray': keep=np.clip(keep*1.0,0,.94)
    p=np.clip(p+np.clip(l-.9,0,1)[...,None]*.9,0,1)
    rim=None
    if shield and v['id'] in('brass','steel','bone'):
        inner=cv2.erode((a>.5).astype(np.uint8),cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(27,27)))
        rim=cv2.GaussianBlur(1-inner.astype(np.float32),(0,0),.8)*a; keep=keep*(1-rim)
    k=keep[...,None]; painted=np.dstack([c*(1-k)+p*k,a]).astype(np.float32)
    return painted
def material(v,shield):
    n,cols,g=v['sh' if shield else 'sk']; art=cut(n); l=lum(art[...,:3]); hi=np.percentile(l[art[...,3]>.9],99)
    l=np.clip(l/hi,0,1); l=l**(1/g if shield else 1.12/g)
    c=ramp(l,cols)
    if n=='shield2' or v['id']=='grenade': c=np.clip(c+(noise(*l.shape,8,60,2)[...,None]-.5)*.10,0,1)
    o=np.dstack([c,art[...,3]]).astype(np.float32)
    im=place(o,128,126.5 if shield else 128.5,122 if shield else 92)
    if shield and v['id']=='brass':
        a=im[...,3]; inner=cv2.erode((a>.5).astype(np.uint8),cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(27,27)))
        r=cv2.GaussianBlur(1-inner.astype(np.float32),(0,0),.8)[...,None]; im[...,:3]=im[...,:3]*(1-r)+ramp(np.clip(lum(im)*1.25,0,1),BRASS)*r
    sharp=im[...,:3]+.55*(im[...,:3]-cv2.GaussianBlur(im[...,:3],(0,0),1.6)); im[...,:3]=np.clip(sharp,0,1); return im
def poly(im,pts,col,a=1): 
    m=np.zeros((N,N),np.uint8); cv2.fillPoly(m,[np.round(np.array(pts)*S*16).astype(np.int32)],255,cv2.LINE_AA,4); return over(im,solid(m/255.*a,col))
def line(im,pts,col,w,a=1):
    m=np.zeros((N,N),np.uint8); cv2.polylines(m,[np.round(np.array(pts)*S*16).astype(np.int32)],False,255,max(1,round(w*S)),cv2.LINE_AA,4); return over(im,solid(m/255.*a,col))
def hole(shape,cx,cy,r,v,cols,seed,grow=1):
    # premultiplied overlay clipped to the object
    o=np.zeros((N,N,4),np.float32); g=np.random.default_rng(seed); q=ramp(np.array([.22,.5,.8,.97]),cols); n=11
    th=np.arange(n)/n*2*np.pi+g.uniform(-.18,.18,n); R=r*grow*g.uniform(.82,1.2,n); P=lambda k:np.c_[cx+np.cos(th)*R*k,cy+np.sin(th)*R*k*.92]
    if v['hole']=='fibre':
        poly(o,P(1.22),q[0]*.5,.8)
        for t in g.uniform(0,2*np.pi,30):
            e=r*grow*g.uniform(1.15,1.75); s=r*grow*.75; b=t+g.uniform(-.3,.3)
            line(o,[(cx+np.cos(t)*s,cy+np.sin(t)*s),(cx+np.cos(b)*e,cy+np.sin(b)*e)],q[2] if g.random()<.6 else q[3],.55)
        poly(o,P(.88),(.012,.013,.016))
    else:
        poly(o,P(1.5),q[0]*.55,.55)
        for i in range(n):
            a,b=P(1.02)[i],P(1.02)[(i+1)%n]; m=(th[i]+(th[(i+1)%n]+(2*np.pi if i==n-1 else 0)))/2; e=r*grow*g.uniform(1.35,1.72)
            lit=.5-.5*np.sin(m+.8); poly(o,[a,(cx+np.cos(m)*e,cy+np.sin(m)*e*.92),b],q[1]*(1-lit)+q[3]*lit)
        poly(o,P(1.0),(.012,.013,.016))
        if v['hole']=='chip':
            for t in g.uniform(0,2*np.pi,5): line(o,[(cx+np.cos(t)*r,cy+np.sin(t)*r),(cx+np.cos(t+.2)*r*2.1,cy+np.sin(t+.2)*r*2.1),(cx+np.cos(t)*r*2.9,cy+np.sin(t)*r*2.9)],q[0]*.4,.6,.9)
    return o*shape[...,None]
def drain(painted,bare,level,ink,seed):
    if level<=0: return painted
    a=bare[...,3]; ys=np.where(a>.5)[0]; y0,y1=ys.min(),ys.max(); yy,xx=np.mgrid[0:N,0:N].astype(np.float32)
    wob=(np.sin(xx/19+seed)+.6*np.sin(xx/9.5+seed*2))*3.4*min(1,8*level*(1-level)+.1)
    y=y0-10+(y1-y0+20)*level+wob; m=np.clip((yy-y)/1.6+.5,0,1)[...,None]
    o=bare*(1-m)+painted*m; lip=np.exp(-((yy-y-2.2)/2.4)**2)*a*(level<1)*np.clip(np.abs(painted-bare)[...,:3].max(2)*6,0,1); o[...,:3]=o[...,:3]*(1-.75*lip[...,None])+np.array(ink)*.62*.75*lip[...,None]
    return o
def bullet(ang,length):
    r=rd(ROOT/'Assets/Equipment/Ammo/Icons2D/cutouts/rifle.png')[10:232,352:486]; r=pre(r); k=length*S/r.shape[0]
    r=cv2.resize(r,None,fx=k,fy=k,interpolation=cv2.INTER_AREA); h,w=r.shape[:2]
    def at(tx,ty):   # art points up, tip at (w/2,0)
        t=np.radians(90+ang); c,s=np.cos(t),np.sin(t); M=np.array([[c,-s,tx*S-c*w/2],[s,c,ty*S-s*w/2]],np.float32)
        return cv2.warpAffine(r,M,(N,N),flags=cv2.INTER_LINEAR)
    return at
def chips(o,cx,cy,f,f0,cols,ink,seed,n,rad,life,bias=0):
    g=np.random.default_rng(seed); t=(f-f0)/60
    for i in range(n):
        th=2*np.pi*i/n+g.uniform(-.25,.25) if not bias else g.uniform(-2.7,-1.1); R=rad*g.uniform(.72,1.12); sz=g.uniform(1.5,3.3); sp=g.uniform(-9,9); col=(np.array(ink)*g.uniform(.75,1.2) if g.random()<.5 else ramp(np.array([g.uniform(.35,.85)]),cols)[0]); ph=g.uniform(0,6); lf=life*g.uniform(.7,1)
        if t<0 or t*60>lf: continue
        d=6+R*(1-np.exp(-7.5*t)); x=cx+np.cos(th)*d; y=cy+np.sin(th)*d+26*t*t; al=min(1,(lf-t*60)/5); q=ph+sp*t; fl=.45+.55*abs(np.cos(ph+sp*1.6*t))
        P=np.array([(-1.5,-.35),(.1,-.9),(1.6,.1),(.2,.8)])*sz; P[:,1]*=fl; c,s=np.cos(q),np.sin(q); P=P@np.array([[c,s],[-s,c]])+(x,y)
        poly(o,(P-(x,y))*1.38+(x,y),(.02,.02,.025),al*.9); poly(o,P,np.clip(col,0,1),al)
def note_art():
    a=rd(H/'note.png')[...,:3]; a=np.concatenate([a[14:250,18:284],a[402:628,18:284]],0); a=cv2.rotate(a,cv2.ROTATE_90_CLOCKWISE)
    a=np.clip((a-.08)*1.08,0,1); l=lum(a); return np.clip(a*np.array([.90,1.0,.84]),0,1)
def notes(c,f,peak,art):
    # c: old cell. Keeps the exact silhouette, blood and folds of each note, with today's banknote on it.
    r,g,b,a=[c[...,k] for k in range(4)]; sol=a>(.8 if f<40 else .3)*peak; yy,xx=np.mgrid[0:256,0:256]
    green=sol&(g>r*1.12)&(g>b*1.02)&(g>70)
    if f>=14: m=sol&~((xx>88)&(xx<168)&(yy>80)&(yy<(176 if f<40 else 225)))
    else: m=green
    if f<4: return None,None
    m=cv2.morphologyEx(m.astype(np.uint8),cv2.MORPH_CLOSE,np.ones((3,3),np.uint8))
    n,lab,st,ct=cv2.connectedComponentsWithStats(m,connectivity=8); o=np.zeros((N,N,4),np.float32); drops=np.zeros((N,N,4),np.float32)
    lo=cv2.resize(c[...,:3]/255,(N,N),interpolation=cv2.INTER_CUBIC)
    for i in range(1,n):
        k=lab==i; gr=(k&green).sum()
        if st[i,4]<4: continue
        up=np.clip(cv2.GaussianBlur(cv2.resize(k.astype(np.float32),(N,N),interpolation=cv2.INTER_CUBIC),(0,0),1.1)*1.9-.45,0,1)
        if gr<6 and f>=14: over(drops,outline(solid(up,(.62,.03,.03)),1)); continue
        if st[i,4]<12: continue
        (cx,cy),(w,h),an=cv2.minAreaRect(np.argwhere(k)[:,::-1].astype(np.float32)); w+=1;h+=1
        if w<h: w,h,an=h,w,an+90
        t=np.radians(an); ax=np.array([np.cos(t),np.sin(t)]); ay=np.array([-ax[1],ax[0]])
        if ax[0]<0: ax,ay=-ax,-ay
        C=(np.array([cx,cy])+.5)*S; src=np.float32([[0,0],[art.shape[1],0],[0,art.shape[0]]]); q=C-ax*w*S/2-ay*h*S/2
        T=cv2.warpAffine(art,cv2.getAffineTransform(src,np.float32([q,q+ax*w*S,q+ay*h*S])),(N,N),flags=cv2.INTER_AREA,borderMode=cv2.BORDER_REPLICATE)
        L=lum(lo); ref=max(np.median(L[up>.6]) if (up>.6).any() else .5,.12); sh=np.clip(.55+.5*L/ref,.6,1.3)[...,None]
        red=np.clip((lo[...,0]-lo[...,1]*1.25-.05)*6,0,1)[...,None]
        col=np.clip(T*sh*.95,0,1); col=col*(1-red)+(np.array([.66,.035,.035])*(.55+.6*lum(T)[...,None]))*red
        over(o,outline(np.dstack([col*up[...,None],up]).astype(np.float32),2)*(1 if f<40 else min(1,float(np.median(a[k]))/peak)))
    return o,drops
def finish(im,al=1):
    sh=cv2.GaussianBlur(im[...,3],(0,0),5)*.34; b=over(solid(sh,(0,0,0)),im); b=b*al
    b=cv2.resize(b,(256,256),interpolation=cv2.INTER_AREA); a=b[...,3:]; b[...,:3]=np.where(a>.002,b[...,:3]/np.maximum(a,.002),0); return np.clip(b,0,1)
def sheet(fr,p):
    o=np.zeros((2048,2048,4),np.float32)
    for i,c in enumerate(fr): o[i//8*256:i//8*256+256,i%8*256:i%8*256+256]=c
    cv2.imwrite(str(p),cv2.cvtColor((o*255+.5).astype(np.uint8),cv2.COLOR_RGBA2BGRA))
def kill(v,seed):
    old=track.cells('BleedFall.png',52); K=track.kill(); art=note_art(); cols=v['sk'][1]; ink=RED
    bare=material(v,False); painted=dress(bare,ink,v,seed,False); dead=bare.copy(); dead[...,:3]*=.93
    a=bare[...,3]; hx,hy=126.5,105.; ho=hole(a,hx,hy,6.4,v,cols,seed+3); red0=.645; bul=bullet(19.6,31); fr=[]
    only=FK if DRAFT else range(52)
    pos={0:(128,128),1:(128,128),2:(128,128),3:(128,126.5),4:(131.5,131),5:(132.3,130.3),6:(129.8,129),7:(127.2,128.6),8:(127.6,128.3)}
    drop={41:0,42:.9,43:3.6,44:7.4,45:11.6,46:16,47:20.4,48:24.6,49:28.6,50:32.4,51:36}
    lv=np.array([0 if i<18 else 1-min(1,(k['red'] or 0)/red0) if i<35 else 1 for i,k in enumerate(K)]); lv=np.maximum.accumulate(lv)
    for f in range(52):
        if f not in only: fr.append(np.zeros((256,256,4),np.float32)); continue
        o=np.zeros((N,N,4),np.float32); pk=max(old[f][...,3].max(),1); nt,dr=notes(old[f],f,pk,art)
        if nt is not None: over(o,nt)
        d=drain(painted,dead,float(lv[f]),ink,seed) if lv[f]<1 else dead; d=pre(d)
        if f>=4: over(d,ho)
        d=outline(d,2); x,y=pos.get(f,(128,128)); over(o,warp(d,x-128,y-128+drop.get(f,0)))
        if dr is not None: over(o,dr)
        if f<=4:
            tx,ty=[(33,74),(62,83.7),(91.5,94),(120,103.6),(126.5,106)][f]; e=max(4,tx-92)
            if f: 
                for w,al,col in((3.6,.35,(1,.33,.03)),(2.0,.8,(1,.52,.10)),(.8,1,(1,.86,.5))):
                    q=np.zeros((N,N,4),np.float32); line(q,[(e,ty-(tx-e)*.352),(tx-24*(f<4),ty-24*(f<4)*.352)],col,w,al); yy,xx=np.mgrid[0:N,0:N]; q*=np.clip((xx/S-e)/60,0,1)[...,None]; over(o,q.astype(np.float32))
            if f<4: over(o,bul(tx,ty))
        chips(o,hx,hy,f,4,cols,ink,seed+5,9,42,11,bias=1)
        if f in(4,5): 
            yy,xx=np.mgrid[0:N,0:N]; g=np.exp(-(((xx/S-hx)**2+(yy/S-hy)**2)/(60 if f==4 else 30)))*(.95 if f==4 else 0); over(o,solid(g.astype(np.float32),(1,.86,.55)))
        fr.append(finish(o,pk/255))
    sheet(fr,OUT/'BoneKill.png')
def split(a,cx,cy,seed):
    yy,xx=np.mgrid[0:N,0:N].astype(np.float32); x,y=xx/S-cx,yy/S-cy; r=np.hypot(x,y); g=np.random.default_rng(seed); ang=[]; lines=[]
    for t in(np.arctan2(-39,-25),np.arctan2(8,62),np.arctan2(80,-15)):
        kr=np.arange(0,100,8.); kj=g.uniform(-4.2,4.2,len(kr)); kj[0]=0
        ang.append(t+np.interp(r,kr,kj)/np.maximum(r,6)); rr=np.arange(5,92,2.); j=np.interp(rr,kr,kj); lines.append(np.c_[cx+rr*np.cos(t+j/np.maximum(rr,6)),cy+rr*np.sin(t+j/np.maximum(rr,6))])
    th=np.arctan2(y,x); m=lambda a:np.mod(a,2*np.pi); a0,a1,a2=ang
    top=m(th-a0)<m(a1-a0); br=m(th-a1)<m(a2-a1); left=~top&~br
    return [cv2.GaussianBlur((k).astype(np.float32),(0,0),.7) for k in(top,left,br)],lines
def shield(v,seed):
    T=track.shield(); cols=v['sh'][1]; ink=BLUE; bare=material(v,True); painted=dress(bare,ink,v,seed+20,True); dead=bare.copy(); dead[...,:3]*=.93
    a=bare[...,3]; hx,hy=127.5,117.; parts,lines=split(a,hx,hy,seed+4); g=np.mgrid[0:N,0:N]; rest=[((g[1]*p*a).sum()/(p*a).sum()/S,(g[0]*p*a).sum()/(p*a).sum()/S) for p in parts]
    ref=[(0,18.5),(1,73.4),(2,-51.3)]; tr={i:{} for i in range(3)}
    for f in range(12,39):
        for q in T[f]['frag']:
            i=1 if q[1]<112 else 0 if q[2]<128 else 2; tr[i][f]=(q[1],q[2],(q[3]-(18.5,73.4,-51.3)[i]+90)%180-90)
    mv=[]
    for i in range(3):
        p=np.array([tr[i][f] for f in range(12,39)]); p[:,:2]-=p[0,:2]; p[:,:2]+=np.array([(3,-2),(-3.4,1),(2.6,3)])[i]; p[:,2]+=(1,-1.5,-1.6)[i]
        e=[p[-1]+(p[-1]-p[-4])/3*k*.7 for k in range(1,12)]; mv.append(np.vstack([np.zeros((10,3)),p[0]*.3,p[0]*.65,p,e]))
    q=ramp(np.array([.8]),cols)[0]; bul=bullet(0,30); fr=[]
    for f in range(50):
        if DRAFT and f not in FS: fr.append(np.zeros((256,256,4),np.float32)); continue
        o=np.zeros((N,N,4),np.float32); lv=np.clip((f-7)/20,0,1); d=drain(painted,dead,float(lv),ink,seed) if lv<1 else dead; d=pre(d)
        if f>=4:
            if f<12:
                gr=np.clip((f-4)/5,.12,1); lay=np.zeros((N,N,4),np.float32)
                for L in lines: 
                    L=L[:max(2,int(len(L)*gr))]; line(lay,L+(.8,.8),q,1.0,.8); line(lay,L,(.01,.01,.014),1.5)
                over(d,lay*a[...,None])
            over(d,hole(a,hx,hy,10.5,v,cols,seed+7,(.62,.82,.95)[f-4] if f<7 else 1))
        if f<10: 
            sc={2:1.02,3:1.03,4:1.02,5:1.01}.get(f,1); over(o,warp(outline(d,2),0,0,0,(128,126),sc))
        else:
            for i in range(3):
                pc=d*parts[i][...,None]; k=parts[i]*a; lit=np.clip(k-warp(k,.7,.8),0,1)*(cv2.erode(a,np.ones((9,9)))>.5); pc[...,:3]=pc[...,:3]*(1-.75*lit[...,None])+q*.75*lit[...,None]*pc[...,3:]
                over(o,warp(outline(pc,2),mv[i][f][0],mv[i][f][1],mv[i][f][2],rest[i]))
        if f<4: over(o,bul((36,62,88,114)[f],119))
        chips(o,hx,hy,f,4,cols,ink,seed+9,17,66,30)
        if f in(4,5): 
            r2=(g[1]/S-hx)**2+(g[0]/S-hy)**2; over(o,solid((np.exp(-r2/(110 if f==4 else 50))*(.95 if f==4 else 0)).astype(np.float32),(.9,.95,1)))
        fr.append(finish(o,T[f]['peak']/255))
    sheet(fr,OUT/'CeramicBreak.png')
def job(k): 
    cv2.setNumThreads(2); i,w=k; (kill if w=='k' else shield)(V[i],11+i*17); return V[i]['id'],w
if __name__=='__main__':
    with ProcessPoolExecutor(2) as ex:
        for r in ex.map(job,[(3,'k'),(3,'s')]): print(*r,flush=True)
