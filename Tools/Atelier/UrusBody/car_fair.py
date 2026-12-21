"""Smooth surface per region on one sheet. python car_fair.py seams | side | top | front | rear"""
import sys,numpy as np,scipy.sparse as sp; from scipy.sparse.linalg import splu; from scipy import ndimage as ni; from car_lines import *
SH=dict(side=lambda a,b:((168-b)*4-.5,(256-a)*4-.5),top=lambda a,b:((112-b)*4-.5,(a+258)*4-.5),front=lambda a,b:((168-b)*4-.5,(112-a)*4-.5),rear=lambda a,b:((168-b)*4-.5,(112-a)*4-.5))
def sheet(k):
    D=np.load(k+".npy").astype(float); return D,(D>0 if k!="top" else D>20)
def along(Q,step=.5):
    t=np.r_[0,np.cumsum(np.linalg.norm(np.diff(Q,axis=0),axis=1))]; u=np.linspace(0,t[-1],int(t[-1]/step)+2); u=np.unique(np.r_[u,t]); return np.stack([np.interp(u,t,Q[:,i]) for i in range(Q.shape[1])],1),u
if sys.argv[1]=="seams":
    S={}
    for k,(s,Q) in SEAM.items():
        D,m=sheet(s); h,v,d,sg=AX[s]; P,u=along(Q); r,c=SH[s](P[:,0],P[:,1]); z=[]
        for a,b in zip(r.astype(int),c.astype(int)):
            w=D[max(0,a-4):a+5,max(0,b-4):b+5]; w=w[m[max(0,a-4):a+5,max(0,b-4):b+5]]; z.append(np.median(w) if len(w)>5 else np.nan)
        z=np.array(z); ok=np.isfinite(z)&~((k=='ST')&(P[:,0]>43)&(P[:,0]<84))&~((k=='SF')&(P[:,1]<38)); z=__import__("scipy.interpolate",fromlist=["x"]).PchipInterpolator(u[ok],z[ok])(u); z=ni.gaussian_filter1d(ni.median_filter(z,15,mode="nearest"),dict(ST=18,TF=7,TR=12).get(k,8),mode="nearest"); p=np.zeros((len(P),3)); p[:,h]=P[:,0]; p[:,v]=P[:,1]; p[:,d]=z*sg; S[k]=p
    for a,b in (("SF",(-1,"ST",0)),("SR",(0,"ST",-1))): S[a][b[0]]=S[b[1]][b[2]]
    for k,(o,i) in ENDS.items(): q,_=along(np.vstack([S[o][i],S[k][0]])); S[k]=np.vstack([q[:-1],S[k]]); S[k][3:-3]=ni.gaussian_filter1d(S[k],3,axis=0,mode="nearest")[3:-3]; S[k][-1,1]=0
    np.savez("car/seams.npz",**S); print({k:(v[0].round(1).tolist(),v[-1].round(1).tolist()) for k,v in S.items()}); sys.exit()
k=sys.argv[1]; S=dict(np.load("car/seams.npz")); O=outline(S,k); a0,b0,H,na,nb=RECT[k]; xs,ys=a0+np.arange(na)*H,b0+np.arange(nb)*H; X,Z=np.meshgrid(xs,ys); P=np.stack([X.ravel(),Z.ravel()],1)
R,_,part=classify(k,P,O); R=R.reshape(nb,na); part=part.reshape(nb,na); D,m=sheet(k); c=SH[k](X,Z); d=ni.map_coordinates(np.where(m,D,0),c,order=1); w=ni.map_coordinates(m.astype(float),c,order=1)>.99
def dist(Q):
    o=np.full(len(P),1e9)
    for a,b in zip(Q[:-1],Q[1:]):
        e=b-a; v=P-a; t=np.clip((v@e)/max(e@e,1e-9),0,1); o=np.minimum(o,np.hypot(*(v-t[:,None]*e).T))
    return o.reshape(nb,na)
for q in dict(side=[L.SPLIT,L.FEDGE,L.REDGE],top=[HREAR,HSIDE,BOOTT],front=[],rear=[BOOTR])[k]: w&=dist(q)>1.3
for q in CRE[k]: w&=dist(q)>.6
if k=="side":
    w&=~((R==1)&(d<91)); w&=~((Z<100)&(d<85))
    for x,z in L.HANDLES: w&=~((abs(X-x)<16)&(abs(Z-z+.043*(X-x))<4.5))
    w&=~((X>36)&(X<78)&(Z>112)&(Z<137))
if k=="top": w&=~((X>-145)&(X<-126)&(Z<9)) # antenna
if k=="front": w&=~((Z<62)&(d<197)); w&=~((Z<33)&(X<80)&(d<225)) # tyres and undercut
if k=="rear": w&=~((Z<62)&(d<203)); w&=~((Z<45)&(X>62)&(X<90)) # exhausts are separate tubes
def cross(Q):
    h=np.zeros((nb,na),bool); v=h.copy()
    for a,b in zip(Q[:-1],Q[1:]):
        for ax,g,K,o0,n in ((0,xs,v,b0,nb),(1,ys,h,a0,na)):
            i=np.flatnonzero((g>=min(a[ax],b[ax]))&(g<max(a[ax],b[ax])))
            if len(i)==0: continue
            j=np.floor((a[1-ax]+(g[i]-a[ax])/(b[ax]-a[ax])*(b[1-ax]-a[1-ax])-o0)/H).astype(int); ok=(j>=0)&(j<n-1); K[(j[ok],i[ok]) if ax==0 else (i[ok],j[ok])]=True
    return h,v
ch=np.zeros((nb,na),bool); cv=ch.copy()
for q in CRE[k]: h,v=cross(q); ch|=h; cv|=v
# seams are hard data
hard=np.full((nb,na),np.nan); hh,vv,dd,sg=AX[k]
for q in S.values():
    if not np.any((np.abs(q[:,[hh,vv]]-0)>-1).all(1)): continue
    i=np.round((q[:,hh]-a0)/H).astype(int); j=np.round((q[:,vv]-b0)/H).astype(int); ok=(i>=0)&(i<na)&(j>=0)&(j<nb); hard[j[ok],i[ok]]=q[ok,dd]*sg
used=dict(side=("ST","SF","SR"),top=("ST","TF","TR"),front=("SF","TF"),rear=("SR","TR"))[k]; hard[:]=np.nan
for s in used: q=S[s]; i=np.round((q[:,hh]-a0)/H).astype(int); j=np.round((q[:,vv]-b0)/H).astype(int); ok=(i>=0)&(i<na)&(j>=0)&(j<nb); hard[j[ok],i[ok]]=q[ok,dd]*sg
LAM=dict(side={0:8000,1:60,2:20,3:150,4:3000,5:40},top={0:300,1:1500,2:300,3:30,4:8000,5:4000},front={0:150,1:20,2:5,3:40,4:20,5:400,6:200},rear={0:200,1:20,2:60,3:5,4:20,5:300,6:10,7:60})[k]; Y=np.full((nb,na),np.nan)
for r in range(R.max()+1):
    lb,nl=ni.label(R==r)
    for t in range(1,nl+1):
        K=lb==t
        if K.sum()<6: continue
        idx=np.full((nb,na),-1); n=int(K.sum()); idx[K]=np.arange(n); rows=[]
        def add(I,C,cut):
            ok=np.all([i>=0 for i in I],0)&~cut; i=np.stack([a[ok] for a in I],1); rows.append(sp.csr_matrix((np.tile(C,len(i)),(np.repeat(np.arange(len(i)),len(C)),i.ravel())),shape=(len(i),n)))
        add([idx[:,:-2],idx[:,1:-1],idx[:,2:]],[1,-2,1],ch[:,:-2]|ch[:,1:-1]); add([idx[:-2],idx[1:-1],idx[2:]],[1,-2,1],cv[:-2]|cv[1:-1]); add([idx[:-1,:-1],idx[:-1,1:],idx[1:,:-1],idx[1:,1:]],[1.414,-1.414,-1.414,1.414],ch[:-1,:-1]|ch[1:,:-1]|cv[:-1,:-1]|cv[:-1,1:])
        add([idx[:,:-1],idx[:,1:]],[.006,-.006],~ch[:,:-1]); add([idx[:-1],idx[1:]],[.006,-.006],~cv[:-1])
        if k!="side": e=np.zeros((nb,na-1) if k!="top" else (nb-1,na),bool); (e.__setitem__(np.s_[:,0],True) if k!="top" else e.__setitem__(np.s_[0],True)); add([idx[:,:-1],idx[:,1:]] if k!="top" else [idx[:-1],idx[1:]],[1,-1],~e) # level at the centre line
        B=sp.vstack(rows).tocsr(); G=LAM[r]*(B.T@B); ew=w&ni.binary_erosion(K,iterations=2)
        if ew.sum()<20: ew=w&K
        if ew.sum()+(np.isfinite(hard)&K).sum()<4: continue
        hd=(np.isfinite(hard)&K)[K]; ref=np.median(np.r_[d[ew],hard[K][hd]]); s0=ew[K].astype(float); s0[hd]=0; tt=np.where(np.isfinite(d),d,0)[K]; tt[hd]=hard[K][hd]; s=s0
        for it in range(5):
            q=splu((G+sp.diags(s+60*hd)+1e-6*sp.eye(n)).tocsc(),permc_spec="MMD_AT_PLUS_A",options=dict(SymmetricMode=True),diag_pivot_thresh=0.).solve((s+60*hd)*tt+1e-6*ref); s=s0/(1+((tt-q)/.2)**2)
        Y[K]=q; e=np.abs(tt-q)[s0>0]; 
        if n>400: print(k,r,n,"p50 %.2f p90 %.2f"%tuple(np.quantile(e,[.5,.9])) if len(e) else "no data",flush=True)
if k=="front": Y=np.where(Z<62,np.maximum(Y,199.),Y) # behind this is the tyre
if k=="front": # drawn splitter: plan curve at the lip, short rake under it
    lip=np.interp(X,[0,20,30,40,50,60,70,80,88,92,97],[254,252.5,250.5,246.5,241.5,236,229,220.5,212,206,199.5])-np.maximum(0,31-Z)*1.6; m=(R==5)&(Z<38); Y=np.where(m,np.maximum(lip,199.),Y)
np.savez(f"car/{k}.npz",Y=Y.astype("f4"),R=R.astype("i1"),ch=ch,cv=cv,O=O)
from PIL import Image
gz,gx=np.gradient(Y,H); N=np.stack([-gx,-gz,np.ones_like(Y)],2); N/=np.linalg.norm(N,axis=2,keepdims=True); s=.5+.5*np.sin(20*(N[...,1]+.4*N[...,0])); pal=np.array([(1,.9,.85),(.5,.6,1),(.7,1,.7),(.6,.6,.6),(.4,.8,1),(.6,.7,.8),(1,.6,1),(.8,.8,.4)]); im=(s[...,None]*.75+.2)*255*pal[R.clip(0)]; im[~np.isfinite(im)]=0; im[R<0]=0; im=im[::-1] if k=="top" else im[::-1,::-1]; I=Image.fromarray(im.astype("u1")); I.resize((I.width*(2 if k in("side","top") else 4),I.height*(2 if k in("side","top") else 4))).save(f"car/z_{k}.png")
