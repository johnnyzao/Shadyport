"""Wolf cut from separate locks. Each lock is thrown from its root, rises, falls by its own weight over the head and turns at the tip."""
import sys,os,numpy as np
from pathlib import Path
HERE=Path(__file__).resolve().parent;OUT=sys.argv[1]   # python raven_wolf.py <out prefix> [seed]
from scipy.spatial import cKDTree
rng=np.random.default_rng(int(sys.argv[2]) if len(sys.argv)>2 else 5)
unit=lambda v:v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9);ss=lambda t:np.clip(t,0,1)**2*(3-2*np.clip(t,0,1))
h=np.load(HERE/'raven_head.npz');A,B,C=(h['P'][h['T'][:,i]] for i in range(3));g=np.vstack([A+(B-A)*(i+.33)/5+(C-A)*(j+.33)/5 for i in range(5) for j in range(5-i)]);E=np.array([0,-1.5,164.5])
d=g-E;r=np.linalg.norm(d,axis=1);k=(g[:,2]>149)&(r<15);u,r=unit(d[k]),r[k];ear=(abs(g[k][:,0])>7.0)&(g[k][:,2]<166);T=cKDTree(u[~ear]);rk=r[~ear]
def skin(q):i=T.query(np.atleast_2d(unit(q)),k=24)[1];return np.median(rk[i],1)
def root(x,y):    # point of the scalp above/behind, found from a plan position
    q=np.array([[x,y,176.]])-E
    for _ in range(12):s=skin(q)[0];p=unit(q)[0]*s;q=np.array([[x-E[0],y-E[1],max(p[2],.1)]])
    return unit(q)[0]*skin(q)[0]+E
def polar(az,z):   # az 0 = front, 90 = her left (+X), 180 = back
    a=np.radians(az);dr=np.array([np.sin(a),-np.cos(a),0]);lo,hi=0.,14.
    for _ in range(20):
        m=(lo+hi)/2;q=dr*m+[0,0,z-E[2]];lo,hi=(m,hi) if np.linalg.norm(q)<skin(q)[0] else (lo,m)
    return dr*lo+[0,0,z-E[2]]+E
def grow(p0,v0,L,off,grav,side,flick,up=.30,n=40,ri=1.7):
    """off: clearance this layer keeps; side: steady push (x,y,z); flick: outward turn over the last third"""
    ds=L/(n-1);az=np.arctan2(p0[0]+v0[0]*3,-(p0[1]+v0[1]*3));ph=2.2*np.sin(az*2+.6)+rng.normal(0,.12);am=(.17 if abs(az)<2.2 else .10)*(1+rng.normal(0,.12));lat=np.array([np.cos(az),np.sin(az),0]);turn=np.array([rng.normal(0,.10),rng.normal(.45,.10),0]);p=p0.copy();n0=unit(p-E);v=unit(v0-n0*(v0@n0)+n0*up);P=[p-n0*.15]
    for i in range(1,n):
        s=i/(n-1);rad=unit(p-E);hor=unit(rad*[1,1,0]+1e-6);f=ss((s-.66)/.34);clear=np.linalg.norm(p-E)-skin(p-E)[0]-off*(.80+.20*ss((173.6-p[2])/7.));hold=-rad*np.clip(clear,0,3)*.30*(1-ss((s-.62)/.2))*ss(s/.15)*ss((p[2]-162.5)/4.5)
        v=unit(v+ds*(np.array([0,0,-1.])*grav*(1-.55*f)*ss(s/.12)+np.asarray(side)*(1-ss((s-.5)/.4))+(hor*.8+turn*.5+np.array([0,0,-.10]))*flick*f+hold+lat*am*np.sin(s*5.4+ph)*ss((s-.15)/.3)-hor*.10*ss((s-.35)/.2)*(1-f)*(p[2]<166)));p=p+v*ds
        cap=.80+.20*ss((173.6-p[2])/7.);need=skin(p-E)[0]+off*cap*(.80*ss((s*L+.1)/ri)+.20*ss(s*L/5.))+.10;q=p-E;rr=np.linalg.norm(q)
        if rr<need:nn=q/rr;p=E+nn*need;v=unit(v-nn*min(0,v@nn))
        P.append(p.copy())
    return np.array(P)
ZF=np.linspace(156,173.0,60);YF=np.array([polar(0,z)[1] for z in ZF]);LK=[];wide=[0,1,2,3,4,5];mid=[6,7,8,9];thin=[10,11];X=[(0,220),(220,440),(440,660),(660,880),(880,1100),(1100,1320),(1320,1480),(1480,1640),(1640,1760),(1760,1880),(1880,1964),(1964,2048)]
def add(p0,v0,L,off,w,kind=wide,grav=.15,side=(0,0,0),flick=0.,roll=0.,seg=9,rw=.62,m=0,up=.30,ri=1.7):
    LK.append(dict(P=grow(np.asarray(p0,float),np.asarray(v0,float),L,off,grav,side,flick,up=up,ri=ri),w=w,c=int(rng.choice(kind)),roll=roll+rng.normal(0,.06),seg=seg,flip=rng.random()<.5,rw=rw,m=m))
J=lambda s:rng.normal(0,s)
# 1 nape: short layer against the neck, tips turned out
for i,a in enumerate(np.linspace(100,260,12)):add(polar(a+J(2),161+J(.3)),[np.sin(np.radians(a))*.4,-np.cos(np.radians(a))*.4,-1],8.8+J(.5),.35,3.4,flick=.60+J(0.045),grav=.10,seg=6,m=3)
# 2 lower back and sides
for i,a in enumerate(np.linspace(84,276,14)):add(polar(a+J(2),165+J(.4)),[np.sin(np.radians(a))*.3,-np.cos(np.radians(a))*.3,-1],11.4+J(.6),.9,3.9,flick=.46+J(.03),seg=7,m=3)
# 3 middle layer
for i,a in enumerate(np.linspace(72,288,15)):add(polar(a+J(2),169+J(.3)),[np.sin(np.radians(a)),-np.cos(np.radians(a)),-.6],13.0+J(.7),1.5,4.1,flick=(.52 if abs(a-180)>50 else .36)+J(.03),seg=7,m=3,side=(J(.02),0,0))
# 4 crown: narrow roots around the whorl, opening over the back
for i,a in enumerate(np.linspace(80,280,20)):
    rr=np.radians(a);add(root(.25*np.sin(rr)+J(.05),.9-.30*np.cos(rr)+J(.05)),[np.sin(rr),-np.cos(rr),.0],(20.2 if i%2 else 18.4)+J(.5),(2.0 if i%2 else 2.4)+J(.06),(2.6 if i%2 else 3.8)+J(.2),kind=mid if i%2 else wide,flick=(.52 if abs(a-180)>50 else .34)+J(.04),side=(J(.012),0,0),seg=11,rw=.26,up=.05,ri=5.,m=3)
# 4b low locks lying over the whorl, so no gap opens between the two sides
for x,y,a in((-.5,-.6,150),(.5,-.2,205),(.1,.3,178),(-.3,.8,196),(.4,.9,165)):
    rr=np.radians(a);add(root(x,y),[np.sin(rr),-np.cos(rr),0],17.5+J(.6),2.45+J(.1),3.4,flick=.36+J(.04),seg=11,rw=.35,up=.10,ri=3.)
# 4c short roots across the end of the line, over the bare scalp
for x,y,a in((-.5,-1.2,70),(.5,-.6,290),(-.5,.0,80),(.5,.5,280),(-.4,-2.0,65),(.4,-1.6,295)):
    rr=np.radians(a);add(root(x,y),[np.sin(rr),-np.cos(rr),0],12+J(.6),1.0+J(.1),2.4,flick=.3,seg=7,rw=.5,up=.05,ri=2.,m=3)
# 5 along the part: each lock starts narrow at the line, arches up and fans out, the first ones forward
for s in(-1,1):
    for i,y in enumerate(np.linspace(-6.6,1.2,15)):
        f=i/14;add(root(-s*(.05+.14*(i%2)),y+(.17 if s>0 else -.17)+J(.05)),[s,-.62+1.0*f,.12],17.4+1.6*(i%2)+J(.4),(1.05+.09*i if i<6 else (2.05 if i%2 else 2.45)+J(.07)),(2.0 if i%2 else 2.9)+J(.15),kind=mid if i%2 else wide,flick=.60+J(.05),side=(0,.02+J(.006),0),seg=11,rw=.24,up=.14,ri=2.8,m=3)
# 6 curtain fringe, drawn: (x, height above the eyes). It stays near the middle, then opens to the cheekbone
    G=np.array([((-.25,9.7),(-.05,7.9),(.30,6.4),(1.1,5.1),(2.4,3.8),(4.0,2.3),(5.7,.5),(7.6,-1.2)),
        ((-.35,9.9),(.05,8.5),(.8,7.0),(2.0,5.6),(3.7,4.0),(5.5,2.1),(7.1,-.2),(8.9,-2.2)),
        ((-.4,10.1),(.3,8.9),(1.5,7.6),(3.3,6.2),(5.3,4.5),(7.1,2.2),(8.4,-.4),(10.0,-2.5)),
        ((-.4,10.2),(.6,9.4),(2.2,8.4),(4.2,6.9),(6.1,4.8),(7.7,2.0),(8.7,-1.0),(9.9,-3.4)),
        ((-.4,10.3),(.9,9.9),(2.9,9.2),(5.0,7.9),(6.9,5.6),(8.2,2.4),(9.0,-1.),(9.9,-3.8))])
    FR=[(G[k],.95+.20*k,3.0,wide) for k in(0,1,2,3)]     # closed layer underneath
    for k in range(13):                                    # narrow locks on top, each with its own length, height and opening
        u=np.clip(k/12*4+J(.10),0,4);a=int(min(u,3));f=u-a;c=G[a]*(1-f)+G[a+1]*f;c=c+np.outer(np.linspace(0,1,8)**2,[J(.40),J(.6)])
        FR.append((c,1.50+.17*u+(.45 if k%2 else 0),(1.35 if k%2 else 1.8)+J(.12),mid))
    FR.append((((0,9.4),(.05,7.2),(.2,5.4),(.6,3.9),(1.15,2.7),(1.5,1.9)) if s>0 else ((.1,9.4),(.2,7.4),(.5,5.7),(1.3,4.2),(2.4,3.1),(3.2,2.5)),1.35,1.3,thin))
    for k,(pts,o,w,kd) in enumerate(FR):
        c=np.array(pts,float);t=np.r_[0,np.cumsum(np.linalg.norm(np.diff(c,axis=0),axis=1))];t/=t[-1];from scipy.interpolate import CubicSpline as CS;c=CS(t,c)(np.linspace(0,1,40));c[:,0]+=J(.10)*np.linspace(0,1,40);zz=c[:,1]+162.75
        yf=np.interp(zz,ZF,YF);gap=.1+o*ss((np.linspace(0,1,40)+.02)/.30);sx=np.sqrt(np.maximum(1-(c[:,0]/10.6)**2,.12));y=-1.5-(-yf-1.5+gap)*sx
        P=np.stack([s*c[:,0],y,zz+gap*.75*ss((zz-168.5)/3.)],1);q=P-E;rn=np.linalg.norm(q,axis=1);nd=skin(q)+gap;P=E+q/rn[:,None]*np.where(zz>163.5,nd,np.maximum(rn,nd))[:,None]
        for _ in range(10):P[1:-1]=P[1:-1]*.5+(P[:-2]+P[2:])*.25
        LK.append(dict(P=P,w=w,c=int(rng.choice(kd)),roll=J(.02),seg=11,flip=rng.random()<.5,rw=.30,m=3))
    for i,(az,z) in enumerate(((50,169.4),(60,169.4),(70,169.6))):add(polar(s*az,z),[s*.8,.25,-.35],13.2+i+J(.3),.45+.12*i,3.9,flick=.42,side=(s*.02,.03,0),seg=8,rw=.75)
# 7 in front of the ear
    for i,z in enumerate((167.0,168.0,168.6)):
        p=polar(s*(80+8*i),z-.6);add(p,[s*.4,-.1,-1],11.4+.5*i+J(.3),.30+.2*i,2.6,kind=mid if i==0 else wide,flick=.32+J(0.023),grav=.12,rw=.2)
    for a,z in((52,166.6),(62,167.0),(74,167.2)):add(polar(s*a,z),[s*.35,.05,-1],10.8+J(.3),.15,3.1,flick=.34,grav=.12,rw=.75,seg=8,m=3)
# 8 loose thin locks breaking the outline
for i in range(14):
    a=rng.uniform(78,282);rr=np.radians(a)
    if i%2:add(root(.9*np.sin(rr),-1.-3.5*max(np.cos(rr),-.3)+J(.3)),[np.sin(rr),-np.cos(rr),.35],17+J(1.5),2.35+rng.uniform(0,.15),rng.uniform(.7,1.4),kind=thin+[8],flick=.6+J(0.090),side=(J(.03),J(.03),0),up=.08,ri=5.,rw=.4)
    else:add(polar(a,166+J(1.5)),[np.sin(rr),-np.cos(rr),-.6],12.5+J(1.2),1.4+rng.uniform(0,.3),rng.uniform(.7,1.3),kind=thin,flick=.6+J(0.090))
del LK[160]   # lone strand hanging beside the jaw, removed at the user's request
V,N,U,F=[],[],[],[];b=0
for l in LK:
    P=l['P'].copy()
    for _ in range(8):P[1:-1]=P[1:-1]*.5+(P[:-2]+P[2:])*.25
    n=l['seg']+1;t=np.linspace(0,1,len(P));k=t**1.0;e=np.linspace(0,1,n)**1.2;Q=np.stack([np.interp(e,t,P[:,i]) for i in range(3)],1);tg=unit(np.gradient(Q,axis=0));rad=unit(Q-(E+[0,0,-1.])*1.);rad=unit(rad*[1,1,.8]+[0,0,.05])
    sd=unit(np.cross(tg,rad));
    for i in range(1,n):
        if sd[i]@sd[i-1]<0:sd[i]*=-1
    sd=unit(np.vstack([sd[:1],sd[:-1]*.35+sd[1:]*.65]));nr=np.cross(sd,tg);nr*=np.sign((nr*rad).sum(1,keepdims=True)+1e-9);a=l['roll']*(1+e)[:,None];sd,nr=sd*np.cos(a)+nr*np.sin(a),nr*np.cos(a)-sd*np.sin(a)
    x0,x1=X[l['c']];x0,x1=(x0+5)/2048,(x1-5)/2048;rw=l.get('rw',.62);wd=l['w']/2*(rw+(1-rw)*ss(e/(.22 if rw>.5 else .30)));m=l.get('m',0) or (3 if l['w']<1.6 else 4)
    for j,q in enumerate(np.linspace(-1,1,m)):   # arched cross-section, edges tucked in
        V.append(Q+sd*(q*wd)[:,None]-nr*(.16*l['w']*q*q));nn=unit(nr*.75+rad*.45+sd*q*.42);N.append(nn);uu=(q+1)/2;uu=1-uu if l['flip'] else uu;U.append(np.stack([np.full(n,x0+(x1-x0)*uu),1-e],1))
    for i in range(n-1):
        for j in range(m-1):
            a0,a1,a2,a3=b+j*n+i,b+(j+1)*n+i,b+(j+1)*n+i+1,b+j*n+i+1;F+=[(a0,a1,a2),(a0,a2,a3)]
    b+=n*m
V,N,U,F=map(np.vstack,(V,N,U,F));fn=np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]]);bad=(fn*N[F].mean(1)).sum(1)<0;F[bad]=F[bad][:,::-1]
np.savez(OUT+'0.npz',V=V/100,N=N,U=U,F=F);print('MADEIXAS',len(LK),'TRI',len(F),'BB',V.min(0).round(1),V.max(0).round(1))
