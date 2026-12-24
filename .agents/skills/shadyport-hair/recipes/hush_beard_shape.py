"""Shape of Hush's eight beards: distance field of his face, the outline of each beard and the guide hairs that carry its direction, length and height.
Centimetres, Z up, face towards -Y. Read by hush_beards.py and hush_beard_shade.py, never run alone.
BEARD_CACHE keeps the field, which takes fifteen seconds. BEARD_GUIDES names a folder with <Name>.npz to use kept guides instead of growing them."""
import os,numpy as np
from pathlib import Path
from scipy.spatial import cKDTree
from scipy.ndimage import gaussian_filter
HERE=Path(__file__).resolve().parent;CACHE=os.environ.get('BEARD_CACHE');GUIDES=os.environ.get('BEARD_GUIDES');rng=np.random.default_rng(808)
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1));unit=lambda v:v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-6)
X=np.load(HERE/'hush_face.npz')['X']
nrm=np.cross(X[:,1]-X[:,0],X[:,2]-X[:,0]);area=np.linalg.norm(nrm,axis=1);nrm=unit(nrm)
def pick(n):
    t=rng.choice(len(X),n,p=area/area.sum());a,b=rng.random((2,n,1));f=(a+b>1);a=np.where(f,1-a,a);b=np.where(f,1-b,b);return X[t,0]+a*(X[t,1]-X[t,0])+b*(X[t,2]-X[t,0]),nrm[t]
LO=np.array([-9.,-17.,154.]);ST=.25;DIM=(73,77,81)
def field():
    if CACHE and Path(CACHE).exists():c=np.load(CACHE);return c['F'],c['G']
    Q,Qn=pick(500000);T=cKDTree(Q);g=LO+ST*np.stack(np.meshgrid(*[np.arange(k) for k in DIM],indexing='ij'),-1).reshape(-1,3)
    d,i=T.query(g,k=6,workers=4);s=((g[:,None]-Q[i])*Qn[i]).sum((1,2));F=(np.where(s>=0,1,-1)*d[:,0]).reshape(DIM);G=np.stack(np.gradient(gaussian_filter(F,1.4),ST),-1)
    if CACHE:np.savez(CACHE,F=F,G=G)
    return F,G
F,G=field();rng=np.random.default_rng(808)     # the dice start again, whether the field was kept or not
def tri(A,p):
    q=np.clip((p-LO)/ST,0,np.array(DIM)-1.001);i=q.astype(int);f=q-i;r=0
    for a in(0,1):
        for b in(0,1):
            for c in(0,1):
                w=(f[:,0] if a else 1-f[:,0])*(f[:,1] if b else 1-f[:,1])*(f[:,2] if c else 1-f[:,2]);v=A[i[:,0]+a,i[:,1]+b,i[:,2]+c];r=r+(w[:,None]*v if v.ndim>1 else w*v)
    return r
def noise(p,s):return (np.sin(p[:,0]*s+1.3*p[:,2]*s)+np.sin(p[:,1]*s*1.31-p[:,2]*s*.7+2)+np.sin((p[:,0]-p[:,1])*s*.83+4))/3
I=lambda v,a,b:np.interp(v,a,b)
# ---- regions of the face, 0..1 with soft edges
def parts(p,w=.35):
    x=np.abs(p[:,0]);y,z=p[:,1],p[:,2]+.10*noise(p,3.1)+.07*noise(p,7.3);front=ss(-8,-9,y)
    band=lambda lo,hi,k=w:ss(lo-k*.3,lo+k*.7,z)*ss(hi+k*.3,hi-k*.7,z)
    mo=band(I(x,[0,.45,1.6,2.8,3.4],[164.95,165.0,164.75,163.95,163.2]),I(x,[0,.6,1.7,2.6,3.5],[165.85,166.05,165.9,165.35,164.0]))*ss(3.6,3.2,x)*front*(1-.55*ss(.28,.05,x))
    soul=band(161.0,162.55)*ss(I(z,[161,162.5],[.35,.85]),I(z,[161,162.5],[.1,.5]),x)*front
    chin=ss(I(x,[0,1.2,2.1,2.6,3.0],[161.4,161.15,161.3,161.8,162.7])+.2,I(x,[0,1.2,2.1,2.6,3.0],[161.4,161.15,161.3,161.8,162.7])-.35,z)*ss(-8.2,-9.2,y)
    side=ss(2.75,3.05,x)*band(159,164.3)*ss(-8.6,-9.4,y)
    neck=ss(I(y,[-13,-9.5,-7.5,-5.5,-3.5],[157.8,157.6,158.4,160.2,162.6]),I(y,[-13,-9.5,-7.5,-5.5,-3.5],[158.7,158.8,159.7,161.6,164.]),z)
    cheek=ss(.25,-.55,z-I(y,[-12,-11,-10,-9.2,-8.5,-7.7,-7.1,-6.6,-6.2],[163.6,164.0,164.2,164.5,165.1,166.0,167.3,169.2,172.5]))*ss(-3.3,-4.2,y+.2*np.maximum(0,165-z))*ss(7.75,7.55,x*(z>164.5))*ss(2.7,3.1,x)
    low=ss(162.35,161.7,z)*ss(3.4,2.9,x)*front          # under the lip, with the soul gap
    return dict(mo=mo,soul=soul,chin=chin,side=side,neck=neck,cheek=cheek,low=low)
def dens(n,p):
    q=parts(p);x=np.abs(p[:,0]);z=p[:,2];m=np.maximum
    full=m(m(m(m(q['cheek'],q['chin']),q['soul']),q['side']),.8*q['low'])*q['neck']
    if n=='Stubble':return m(full,.8*q['mo'])*(.55+.45*ss(166,162,z))
    if n in('Short','Full'):return m(full,q['mo'])
    chin=q['chin']*q['neck']*ss(-9.2,-9.9,p[:,1])
    if n=='Circle':return m(m(m(chin*ss(3.9,3.5,x),q['side']*ss(3.95,3.65,x)*ss(159.5,160.2,z)),q['mo']),q['soul'])
    if n=='Anchor':return m(m(chin*ss(I(x,[0,1,2.6,3.8],[161.4,160.7,160.9,161.6])+.1,I(x,[0,1,2.6,3.8],[161.4,160.7,160.9,161.6])-.2,z)*ss(4.3,3.9,x),q['mo']*ss(I(x,[0,3],[165.75,165.2])+.12,I(x,[0,3],[165.75,165.2])-.12,z)),q['soul'])
    if n=='VanDyke':return m(m(chin*ss(2.5,2.0,x),q['mo']),q['soul'])
    if n=='Horseshoe':return m(q['mo'],ss(2.75,3.0,x)*ss(4.0,3.75,x)*ss(158.9,159.6,z)*ss(164.6,164.1,z)*ss(-9.4,-10,p[:,1]))
    if n=='Moustache':return q['mo']
C=dict(Stubble=dict(n=9000,L=.16,sh=.42),Short=dict(n=13000,L=.60,sh=.72),Full=dict(n=14000,L=1.7,sh=.80),Circle=dict(n=6000,L=.6,sh=.74),Anchor=dict(n=4200,L=.6,sh=.72),VanDyke=dict(n=4200,L=.9,sh=.72),Horseshoe=dict(n=4200,L=.85,sh=.72),Moustache=dict(n=3000,L=.95,sh=.72))
def grow(n):
    c=C[n];R=[];m=0
    while m<c['n']:
        p,nn=pick(60000);k=(rng.random(len(p))<dens(n,p))&(tri(F,p+nn*.3)>.15);R.append(p[k]);m+=k.sum()
    r=np.concatenate(R)[:c['n']];N=len(r);K=5 if n=='Stubble' else 9;x,y,z=r.T;sg=np.sign(x)*ss(.05,.4,np.abs(x));mo=(parts(r)['mo']>.3);ch=ss(162.5,160.5,z)*ss(-7,-9.5,y);D=dens(n,r)
    nl=max(60,N//(16 if n=='Short' else 42));ci=rng.choice(N,nl,replace=False);near=cKDTree(r[ci]).query(r+rng.normal(0,.08,r.shape))[1];lk=rng.uniform(-1,1,(4,nl))[:,near]
    c0=np.stack([0*x,-.22-.1*ch,-1+0*x],1);c0[:,0]+=.10*sg*(1-ch)*0-(.03 if n=='Full' else .16)*sg*ch
    c0[mo]=np.stack([sg*(.55+.32*np.minimum(np.abs(x),2.6)),.12*np.abs(x),-1+0*x],1)[mo];c0[:,0]+=.22*lk[0];c0[:,2]+=.12*lk[1];c0=unit(c0+rng.normal(0,.13,(N,3)))
    L=c['L']*(1+.18*lk[2]+rng.uniform(-.22,.12,N))*(.35+.65*D)
    if n=='Full':L*=np.where(mo,.62,.42+.75*ch+.25*ss(166,161,z))
    elif n in('VanDyke','Circle','Anchor'):L*=np.where(mo,.95,.85+.45*ch*(n=='VanDyke'))
    elif n=='Short':L*=np.where(mo,1.05,.75+.35*ch)
    if n!='Stubble':L*=np.where(mo,ss(-.1,1.3,z-I(np.abs(x),[0,.45,1.6,2.8,3.4],[164.95,165.0,164.75,163.95,163.2]))*.45+.62,1)     # the lip stays clear
    H=L*np.where(mo,.30,.34+.12*lk[3])+(.30*ch if n=='Full' else 0);ds=(L/(K-1))[:,None];P=np.empty((N,K,3));P[:,0]=r-unit(tri(G,r))*.03;p=P[:,0].copy()
    if n=='Stubble':H=L*.75
    for k in range(1,K):
        u=k/(K-1);d=tri(F,p);g=unit(tri(G,p));t=unit(c0-(c0*g).sum(1,keepdims=True)*g*(1-.75*u*(n in('Full','VanDyke'))) if n in('Full','VanDyke') else c0-(c0*g).sum(1,keepdims=True)*g)
        want=H*(1-(1-min(1,u*1.6))**2);up=np.clip((want-d)/np.maximum(ds[:,0],.01),-.8,1.5);v=unit(t+g*up[:,None]);p=p+v*ds
        d=tri(F,p);p+=unit(tri(G,p))*np.clip(.025-d,0,.5)[:,None];P[:,k]=p
    if n!='Stubble':
        u=np.linspace(0,1,K)[None,:,None];cen=np.zeros((nl,K,3));cnt=np.bincount(near,minlength=nl)
        for a in range(3):
            for k in range(K):cen[:,k,a]=np.bincount(near,P[:,k,a],nl)/np.maximum(cnt,1)
        P+=(cen[near]-P)*u**1.3*dict(Full=.42,Short=.20).get(n,.38);P+=np.sin(rng.random((N,1,3))*6.28+u*5)*u*.022
        for k in range(1,K):d=tri(F,P[:,k]);P[:,k]+=unit(tri(G,P[:,k]))*np.clip(.02-d,0,.5)[:,None]
    if n=='Full':                                 # scissors: a rounded lower edge
        low=I(np.abs(P[...,0]),[0,1.5,3,5,7],[157.35,157.5,158.0,159.0,161.0])+.22*lk[2][:,None];e=np.where((P[...,2]<low).any(1),(P[...,2]<low).argmax(1),K-1).clip(2,K-1).astype(float);q=np.linspace(0,1,K)[None]*e[:,None];j=np.minimum(q.astype(int),K-2);w=(q-j)[...,None];nn_=np.arange(N)[:,None];P=P[nn_,j]*(1-w)+P[nn_,j+1]*w
    return P.astype('f').astype(float)
def strands(n):
    global rng
    if GUIDES:return np.load(Path(GUIDES)/(n+'.npz'))['X'].astype(float)
    kept,rng=rng,np.random.default_rng(808)
    try:
        pick(500000)                  # same dice as the approved beards, which were grown after the field, Short after Stubble
        if n=='Short':grow('Stubble')
        return grow(n)
    finally:rng=kept
