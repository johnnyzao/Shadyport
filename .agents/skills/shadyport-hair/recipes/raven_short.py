"""Raven's near-shaved cuts, painted on her scalp. python raven_short.py <shave|buzz> <out>.png
shave: R soft shade, B pores. buzz: R density, G height of the strand, B tone, A cover, read by the thin shells of scalp_shells.py."""
import sys,numpy as np,cv2
from pathlib import Path
HERE=Path(__file__).resolve().parent;KIND,OUT=sys.argv[1:3]
from scipy.spatial import cKDTree
rng=np.random.default_rng(12);z=np.load(HERE/'raven_head.npz');P,Q=z['P'],z['T'];E=z['E']*100;Z=4096
unit=lambda v:v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9);ss=lambda t:np.clip(t,0,1)**2*(3-2*np.clip(t,0,1))
def sph(x):d=unit(x-E);th=np.arccos(d[...,2].clip(-1,1));ph=np.arctan2(d[...,1],d[...,0]);r=th/2.6*.5;return np.stack([.5+r*np.cos(ph),.5+r*np.sin(ph)],-1)
D0=z['dens'].astype('f');D0=(D0+D0[:,::-1])/2;D0=cv2.GaussianBlur(D0,(0,0),7.);D=cv2.resize(D0,(Z,Z),interpolation=cv2.INTER_CUBIC).clip(0,1)
g=lambda p:D[(sph(p)[:,1]*Z).astype(int).clip(0,Z-1),(sph(p)[:,0]*Z).astype(int).clip(0,Z-1)]
A,B,C=(P[Q[:,i]] for i in range(3));n=np.cross(B-A,C-A);m=(A+B+C)/3;ok=((unit(n)*unit(m-E)).sum(1)>.25)&(m[:,2]>155.5)&(np.linalg.norm(m-E,axis=1)<16)&(np.maximum.reduce([g(A),g(B),g(C),g(m)])>.004)
A,B,C,n=A[ok],B[ok],C[ok],n[ok];ar=np.linalg.norm(n,axis=1)/2;print('area cm2',ar.sum().round())
def scatter(por,sep):    # even scatter by area, never two closer than sep
    M=int(ar.sum()*por);i=rng.choice(len(ar),M,p=ar/ar.sum());a,b=rng.random((2,M));f=a+b>1;a[f],b[f]=1-a[f],1-b[f];p=A[i]+(B-A)[i]*a[:,None]+(C-A)[i]*b[:,None];nn=unit(n[i]);keep=np.ones(M,bool);pr=cKDTree(p).query_pairs(sep,output_type='ndarray');pr=np.sort(pr,1);pr=pr[np.lexsort((pr[:,0],pr[:,1]))]
    for x,y in pr:
        if keep[x]:keep[y]=False
    return p[keep],nn[keep]
low=lambda m:cv2.resize(m,(2048,2048),interpolation=cv2.INTER_AREA)
# fade out before the patch of mesh ends, or its triangles show as teeth
raw=cv2.resize(z['dens'].astype('f'),(Z,Z));gr=lambda p:raw[(sph(p)[:,1]*Z).astype(int).clip(0,Z-1),(sph(p)[:,0]*Z).astype(int).clip(0,Z-1)]
A2,B2,C2=(P[Q[:,i]] for i in range(3));n2=np.cross(B2-A2,C2-A2);m2=(A2+B2+C2)/3;k2=((unit(n2)*unit(m2-E)).sum(1)>.25)&(m2[:,2]>155.5)&(np.linalg.norm(m2-E,axis=1)<16)&(np.maximum.reduce([gr(A2),gr(B2),gr(C2),gr(m2)])>.004)
pm=np.zeros((Z,Z),np.uint8)
for t in (np.stack([sph(A2[k2]),sph(B2[k2]),sph(C2[k2])],1)*Z).astype(np.int32):cv2.fillConvexPoly(pm,t,1)
fd=cv2.GaussianBlur(ss((cv2.distanceTransform(pm,cv2.DIST_L2,5)-8)/90),(0,0),14);fd=np.where(pm>0,fd,0).astype('f')
if KIND=="shave":
    # nape: one smooth line round the back, with a wide fade, inside the old edge
    yy,xx=np.mgrid[0:Z,0:Z].astype('f');dx,dy=xx-Z/2,yy-Z/2;rr=np.hypot(dx,dy);an=np.degrees(np.arctan2(dx,dy))   # 0 = middle of the back
    lim=(ss(D/.30)*fd>.35).astype('u1');az=np.arange(-100,101);t=np.arange(0,Z//2-2);ed=[]
    for q in np.radians(az):l=lim[(Z/2+t*np.cos(q)).astype(int),(Z/2+t*np.sin(q)).astype(int)];ed.append(np.flatnonzero(l).max() if l.any() else 0)
    ed=np.array(ed,float);ed=np.minimum(ed,ed[::-1]);pad=np.pad(ed,12,mode='edge');mn=np.array([pad[i+10:i+15].min() for i in range(len(ed))]);g1=np.exp(-.5*(np.arange(-24,25)/5.)**2);g1/=g1.sum();sm=np.convolve(np.pad(.5*mn+.5*ed,24,mode='edge'),g1,'valid')
    print('nape, old edge',ed[60:141:10].round(),'new',sm[60:141:10].round());R1=np.interp(an,az,sm);w=1-ss((np.abs(an)-22)/26);nf=ss((R1+42-rr)/(90+60*w));fd=(fd*(1-w)+np.where(pm>0,nf,0)*w).astype('f');D=(D*(1-w)+np.maximum(D,.30)*w).astype('f')
# shave: pores
p,nn=scatter(520,.050);d=g(p);d=d*fd[(sph(p)[:,1]*Z).astype(int).clip(0,Z-1),(sph(p)[:,0]*Z).astype(int).clip(0,Z-1)];k=rng.random(len(p))<ss(d/.16);p,d=p[k],d[k];print('pores',len(p));s=np.zeros((Z,Z),np.float32);c=(sph(p)*Z*16).astype(int)
for q,e,v in zip(c,d,rng.uniform(.45,1,len(p))):cv2.circle(s,(int(q[0]),int(q[1])),int(16*rng.uniform(1.4,2.2)),float(v),-1,cv2.LINE_AA,4)
S=low(s);Dl=low(D);o=np.dstack([ss(Dl/.30)*low(fd),S*0,S,S*0+1])
if KIND=='buzz':
    # buzz: strands 3 to 4 mm long, lying away from the whorl
    p,nn=scatter(420,.038);d=g(p);k=rng.random(len(p))<ss(d/.16);p,nn,d=p[k],nn[k],d[k];N=len(p);print('strands',N)
    W=np.array([.6,3.2,173.]);dr=p-W;dr=unit(dr-nn*(dr*nn).sum(1,keepdims=True));dr=unit(dr+unit(np.cross(nn,dr))*rng.normal(0,.22,(N,1)));L=rng.uniform(.26,.42,N)*(.45+.55*ss(d/.7));top=rng.uniform(.62,1.,N)*(.35+.65*ss(d/.75));tn=(.5+rng.normal(0,.10,N)).clip(.2,.8)
    G=np.zeros((Z,Z),np.float32);R=np.full((Z,Z),.5,np.float32);Cv=np.zeros((Z,Z),np.float32);X=[(sph(p+dr*(L*t)[:,None])*Z*16).astype(np.int32) for t in np.linspace(0,1,5)];od=np.argsort(top)
    for j in range(4):
        for i in od:
            a,b=tuple(map(int,X[j][i])),tuple(map(int,X[j+1][i]));w=2 if j<3 else 1;hh=float(top[i]*(j+1)/4)
            cv2.line(G,a,b,hh,w,cv2.LINE_8,4);cv2.line(R,a,b,float(tn[i]),w,cv2.LINE_8,4);cv2.line(Cv,a,b,1.,w,cv2.LINE_8,4)
    o=np.dstack([ss(Dl/.62),low(G),low(R),low(Cv)])
cv2.imwrite(OUT,(o*255+.5).clip(0,255).astype('u1'))
