"""Raven's Swept back and High bun, drawn on the same head and sheet as the Wolf cut.
python raven_cuts.py <Sweep|Knot> <out prefix>. LV=1, 2 or 3 in the environment writes a lighter level."""
import sys
from pathlib import Path
HERE=Path(__file__).resolve().parent;NOME,OUT=sys.argv[1:3];sys.argv=[sys.argv[0],OUT,'11']
_s=open(HERE/'raven_wolf.py',encoding='utf8').read();exec(_s[:_s.index("# 1 nape")]);TAIL=_s[_s.index("V,N,U,F=[],[],[],[];b=0"):]
TAIL=TAIL.replace("wd=l['w']/2*(rw+","wd=(1-(1-l.get('tw',1))*ss((e-.55)/.45))*l['w']/2*(rw+").replace("range(8):P[1:-1]","range(4):P[1:-1]")
from scipy.interpolate import CubicSpline as CS,PchipInterpolator as PC
def sup(c,off,w,kind=wide,seg=11,rw=.45,m=3,tw=1.,roll=.02,livre=None,n=40):
    """lock through drawn points, laid on the head at a drawn height. livre: from this share on it keeps its own drawn place"""
    c=np.array(c,float);t=np.r_[0,np.cumsum(np.linalg.norm(np.diff(c,axis=0),axis=1))];t/=t[-1];u_=np.linspace(0,1,n);P=CS(t,c)(u_);q=P-E;r_=np.linalg.norm(q,axis=1);o=PC(np.linspace(0,1,len(off)),off)(u_);R=skin(q)+o
    if livre is not None:R=R+(np.maximum(r_,R)-R)*ss((u_-livre)/.2)
    P=E+q/r_[:,None]*R[:,None]
    for _ in range(8):P[1:-1]=P[1:-1]*.5+(P[:-2]+P[2:])*.25
    q=P-E;r_=np.linalg.norm(q,axis=1);P=E+q/r_[:,None]*np.maximum(r_,skin(q)+np.minimum(o,.16+2.2*u_)*.85)[:,None]
    LK.append(dict(P=P,w=w,c=int(rng.choice(kind)),roll=J(roll),seg=seg,flip=rng.random()<.5,rw=rw,m=m,tw=tw))
_z=np.load(HERE/'raven_head.npz');_D=_z['dens'];_E=_z['E']*100;_n=_D.shape[0]
def dens(P):
    q=unit(np.atleast_2d(P)-_E);rr=np.arccos(q[:,2].clip(-1,1))/2.6*.5;ph=np.arctan2(q[:,1],q[:,0]);return _D[((.5+rr*np.sin(ph))*_n).astype(int).clip(0,_n-1),((.5+rr*np.cos(ph))*_n).astype(int).clip(0,_n-1)]
_a=np.arange(-180,181,5.)
def _h(a):
    z=np.arange(156,173,.2);d=dens(np.array([polar(a,q) for q in z]))
    k=np.where(d>.12)[0];return z[k[0]] if len(k) else 172.
_l=np.array([_h(a) for a in _a]);_l=np.array([np.median(_l[max(0,i-1):i+2]) for i in range(len(_l))]);HL=lambda a:float(np.interp(a,_a,_l))
print('linha',{int(a):round(float(v),1) for a,v in zip(_a[::3],_l[::3])})
def corta(z,j=.4):    # cut the last lock at a height
    l=LK[-1];P=l['P'];k=np.where(P[:,2]<z+J(j))[0];k=k[k>12]
    if len(k):e=np.linspace(0,k[0],40);l['P']=np.stack([np.interp(e,np.arange(len(P)),P[:,i]) for i in range(3)],1)
if NOME=='Sweep':
    for i,a in enumerate(np.linspace(122,238,10)):add(polar(a+J(1),162+J(.3)),[np.sin(np.radians(a))*.3,-np.cos(np.radians(a))*.3,-1],8.0+J(.4),.4,3.4,flick=.34+J(.04),grav=.10,seg=6,m=2)
    for i,a in enumerate(np.linspace(114,246,13)):add(polar(a+J(1),166.4+J(.3)),[np.sin(np.radians(a))*.2,-np.cos(np.radians(a))*.2+.25,-1],10.6+J(.4),.28,3.2,flick=.16+J(.04),grav=.12,seg=8,m=2,side=(-.05*np.sign(np.sin(np.radians(a))),.05,0))
    def volta(a,k,j0,h,fim,w,kd,rec=0.):
        # from the hairline up over the head and down to the nape; the more to the side, the lower it runs
        s=np.sign(a) or 1;b=abs(a);p=polar(a,HL(a)+rec*.25);f=b/90.;top=np.array([s*(8.0*f**.95),-1.5+rec*.3+2.2*f,174-5.6*f**2.0]);
        sup([p,p*[.97,1,1]+(top-p)*.45+[0,0,1.0*(1-f)],top,[s*(5.8*f),6.0,170.2-4.4*f],[s*(5.4*f)+J(.3),8.2,163.5-2.2*f],[s*(4.8*f)+J(.4),9.3+J(.2),fim+J(.5)]],[.14,h*1.0+.25,h+.15,h*.95,h*1.0+.1,h+.75],w,kd,rw=.6,seg=13)
    for i,a in enumerate(np.linspace(-88,88,23)):volta(a+J(1),0,0,.55+J(.05),158.0,2.7,wide)
    for i,a in enumerate(np.linspace(-80,80,20)):volta(a+J(2),0,0,1.0+(.30 if i%2 else 0)+J(.05)+.35*np.cos(np.radians(a)),157.2,(1.5 if i%2 else 2.3)+J(.1),mid if i%2 else wide)
    for i in range(11):volta(rng.uniform(-66,66),0,0,1.65+J(.08),158.2+J(.8),1.2+J(.15),mid)
    for i,a in enumerate((116,126,138,-116,-126,-138)):    # behind the ears
        s=np.sign(a);p=polar(a,HL(a));sup([p,polar(a+s*14,HL(a)-.6),polar(a+s*27,HL(a)-3.2),polar(s*min(abs(a)+37,176),HL(a)-7.0)+[0,1.2,0]],[.12,.45,.7,.8],2.7,wide,seg=8)
    for s in(1,-1):    # low sides, nested inside the last long lock: they follow its curve over the ear and back
        for i,b in enumerate(np.linspace(87,117,8)):
            z0=HL(s*b);pk=167.0-.55*i;sup([polar(s*b,z0),polar(s*(b+7),z0+(pk-z0)*.62),polar(s*(b+20),pk),polar(s*(b+36),pk-1.6),polar(s*min(b+50,170),162.2-.35*i),polar(s*min(b+58,176),158.4+J(.3))],[.08,.24,.40+.05*(i%2),.5,.55,.65],2.5,wide,seg=11,rw=.4);LK[-1]['ar']=.06
        for i,b in enumerate((108,113,119)):sup([polar(s*b,HL(s*b)+.2),polar(s*(b+3),HL(s*b)-2.2),polar(s*(b+7),160.2-.3*i),polar(s*(b+12),157.0)],[.10,.30,.5,.65],2.4,wide,seg=8,rw=.35);LK[-1]['ar']=.06
    for x,o in((-.7,1.42),(2.4,1.42),(-2.6,1.36),(.9,1.36)):sup([(x*.9,1.6,174.),(x,5.6,172.6),(x*1.02,8.4,168.6),(x*1.02,9.6,164.),(x,9.6,159.4)],[.9,o,o,o,o],1.9,wide,seg=12,rw=.35);LK[-1].update(ar=.10,fixo=1)    # over the two furrows at the back
    for da,dh,w,k,dy in((0,2.6,1.35,.94,0),(5,2.3,1.05,.80,.25),(-5,2.4,.95,.88,-.2),(9,1.9,.9,.62,.5)):    # loose strand: rooted 2 cm inside the hair, gathered, then falls beside her left eye
        a=37+da;c=np.array([polar(a+4,HL(a)+dh),polar(a,HL(a)+1.1),polar(a-1,HL(a)-.5),(6.9,-8.5,164.6),(7.3,-8.2,161.0),(6.8,-8.6,157.8)]);c[3:,1]+=dy;c[3:,2]=HL(a)-(HL(a)-c[3:,2])*k;sup(c,[.30,.62,.60,.45,.35,.3],w,mid,seg=11,rw=.35)
if NOME=='Knot':
    # smooth, even hairline, the same on both sides
    _s=np.array([np.mean([HL(a+t)+HL(-a-t) for t in range(-14,15,2)])/2 for a in _a]);HS=lambda a:float(np.interp(a,_a,_s))+.38
    _d=unit(np.array([0,.74,.67]));BASE=E+_d*(skin(_d[None])[0]+.35);AX=_d
    def puxa(a,h0,h,w,kd,seg,m,ar,rw,tw,arr=1.2,dr=0.):
        p=polar(a,HS(a)+h0);ang=np.radians(a+dr);d=np.array([np.sin(ang),-np.cos(ang)*.8,0]);d=unit(d-AX*(d@AX));e=BASE+d*arr;b=np.array([np.sin(np.radians(a))*1.5*(abs(a)<130),0,0])
        sup([p,p+(e-p)*.36+b,p+(e-p)*.72+b*.5,e],[.12,h,h,h+.05],w,kd,seg=seg,rw=rw,m=m,tw=tw,roll=.004);LK[-1]['ar']=ar
    # three layers at clear heights, so none cuts through another
    for i,a in enumerate(np.arange(-180,180,9.)):puxa(a,0,.24+.11*(i%2),3.3,wide,10,3,.045,.55,.42)
    for i,a in enumerate(np.arange(-177,180,7.5)):puxa(a+J(1.2),-.05+abs(J(.35)),.50+.07*(i%2),1.35+J(.15),mid,10,2,.05,.55,.40,dr=J(5))
    for a in np.arange(-170,180,22.):puxa(a+J(4),.7+abs(J(.7)),.70,.75,mid,10,2,.04,.35,.45,dr=J(8))
    # the bun: closed ball first, then the coil wound over it
    C=BASE+AX*1.6;s1=unit(np.cross(AX,[1.,0,0]));s2=np.cross(AX,s1)
    def bola(a0,volta,la0,la1,R,w,kd,sg=14,ar=.05,tw=.7,m=3,inc=0.):
        v=np.linspace(0,1,40);a=a0+volta*v;la=la0+(la1-la0)*v+inc*np.sin(a);P=C+R*(np.cos(la)[:,None]*(np.cos(a)[:,None]*s1+np.sin(a)[:,None]*s2)*1.10+np.sin(la)[:,None]*AX*.84);LK.append(dict(P=P,w=w,c=int(rng.choice(kd)),roll=0.,seg=sg,flip=rng.random()<.5,rw=.7,m=m,tw=tw,centro=C,ar=ar))
    for i in range(6):bola(i*1.1,6.6,-1.0+.36*i,-1.0+.36*i,2.25,2.3,wide,14,.14,1.)
    for i in range(6):bola(i*1.047,1.5,.75,1.62,2.30,2.2,wide,9,.13,.5)
    for i in range(3):bola(i*2.09,8.4,-.95+.05*i,1.15,2.50,1.8,wide,24,.12,.5,inc=.05)
    for i in range(8):bola(rng.uniform(0,6.3),rng.uniform(2.4,3.6),-.8+.22*i,-.55+.22*i,2.62,.9+J(.1),mid,12,.09,.3,2,inc=.05)
    for i in range(3):bola(i*2.1,3.2,-1.22,-1.18,1.62+.08*i,1.1,mid,10,.08,.8)
TAIL=TAIL.replace("(.16*l['w']","(l.get('ar',.16)*l['w']");TAIL=TAIL.replace("1-e],1))","1-e*l.get('vf',1.)],1))")
import os;LV=int(os.environ.get('LV',0))
def leve(L):
    o=[];n=0
    for i,l in enumerate(L):
        c='centro' in l;keep={1:1.,2:.6 if c else .52,3:.34 if c else .27}[LV]
        if int((i+1)*keep)==int(i*keep) and not(LV==1 and 'fixo' in l):continue
        l=dict(l);l['m']=3 if LV==1 and l['w']>=2.3 else 2;l['seg']=[0,max(10 if NOME=='Sweep' and l['P'][:,2].max()>170 else 7 if NOME=='Sweep' else 7 if NOME=='Knot' else 5,round(l['seg']*(.75 if c else .68 if NOME=='Curtain' else .55))),8 if c else 5,6 if c else 4][LV];l['w']*=[0,1.05,1.5,2.1][LV]
        if not c:
            l['ar']=min(l.get('ar',.16),.16 if LV==1 and NOME in('Curtain','Crest') else .05);q=l['P']-E;l['P']=E+q*(1+([0,.08,.22,.35][LV]+(.12 if NOME not in('Crest','Sweep') and l['w']<2.3 else 0))*ss(np.linspace(0,1,len(q))/.12)/np.linalg.norm(q,axis=1))[:,None]
        if NOME=='Sweep' and LV==1 and l['w']<1.5:q=l['P']-E;d=np.linalg.norm(q,axis=1);t=ss((l['P'][:,2]-165)/4);l['P']=E+q/d[:,None]*(d+(np.minimum(d,skin(q)+1.45)-d)*t)[:,None]    # no strand floating over the crown
        o.append(l)
    return o
if LV:LK=leve(LK);TAIL=TAIL.replace("'0.npz'",f"'{LV}.npz'")
exec(TAIL.replace("rad=unit(Q-(E+[0,0,-1.])*1.)","rad=unit(Q-(l['centro'] if 'centro' in l else E+[0,0,-1.]))"))
