"""Separate small parts: handles, mirrors, grille blades, fins, exhausts, antenna. Returns (part, slot, soup) on the y<0 half."""
import numpy as np; from car_lines import *
F={k:dict(np.load(f"car/{k}.npz")) for k in ("side","front","rear","top")}
def depth(k,a,b):
    a0,b0,H,na,nb=RECT[k]; Y=F[k]["Y"]; i,j=int(round((a-a0)/H)),int(round((b-b0)/H)); s=np.s_[max(0,j-2):j+3,max(0,i-2):i+3]; return float(np.nanmedian(Y[s]))
def pack(T,N):
    T=np.asarray(T,float).reshape(-1,3,3).copy(); N=np.asarray(N,float).reshape(-1,3,3).copy(); N/=np.maximum(np.linalg.norm(N,axis=2,keepdims=True),1e-9); T[...,1]*=-1; N[...,1]*=-1; g=np.cross(T[:,2]-T[:,0],T[:,1]-T[:,0]); ok=np.linalg.norm(g,axis=1)>1e-5; f=(g*N.sum(1)).sum(1)<0; T[f]=T[f][:,[0,2,1]]; N[f]=N[f][:,[0,2,1]]; return np.concatenate([T,N,np.full((*T.shape[:2],2),-1.)],2)[ok]
def blob(C,h,e,nu,nv,shear=0.):
    sg=lambda a,p:np.sign(a)*np.abs(a)**p; u=np.linspace(-np.pi,np.pi,nu+1); v=np.linspace(-np.pi/2,np.pi/2,nv+1); a,b=np.meshgrid(u,v,indexing="ij"); a1,b1=2/e[0],2/e[1]
    P=np.stack([sg(np.cos(b),b1)*sg(np.cos(a),a1),sg(np.cos(b),b1)*sg(np.sin(a),a1),sg(np.sin(b),b1)],2)*h; N=np.stack([sg(np.cos(b),2-b1)*sg(np.cos(a),2-a1),sg(np.cos(b),2-b1)*sg(np.sin(a),2-a1),sg(np.sin(b),2-b1)],2)/h
    P[...,0]-=shear*P[...,1]; N[...,1]+=shear*N[...,0]; P=P+C; i,j=np.meshgrid(np.arange(nu),np.arange(nv),indexing="ij"); q=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]; T=[];M=[]
    for t in ((0,1,2),(0,2,3)): T.append(np.stack([P[q[k]] for k in t],2).reshape(-1,3,3)); M.append(np.stack([N[q[k]] for k in t],2).reshape(-1,3,3))
    return pack(np.vstack(T),np.vstack(M))
def ribbon(sheet,Q,w,h,sink=.8):
    """Raised bar with a trapezoid section that follows the surface."""
    a,b,d,sg=AX[sheet]; Q=np.asarray(Q,float); t=np.gradient(Q,axis=0); t/=np.linalg.norm(t,axis=1,keepdims=True); s=np.stack([-t[:,1],t[:,0]],1); z=np.array([depth(sheet,*q) for q in Q]); R=[]
    for k,y in ((-.5,-sink),(-.3,h),(.3,h),(.5,-sink)): p=np.zeros((len(Q),3)); p[:,a],p[:,b]=(Q+s*k*w).T; p[:,d]=sg*(z+y); R.append(p)
    T=[];N=[]
    for i in range(len(Q)-1):
        for k in range(3):
            q=[R[k][i],R[k][i+1],R[k+1][i+1],R[k+1][i]]; n=np.cross(q[1]-q[0],q[3]-q[0]); c=np.zeros(3); c[d]=sg; o=sum(q)/4-(R[0][i]+R[3][i]+R[0][i+1]+R[3][i+1])/4; n*=np.sign(n@(o+1e-6*c)) or 1; T+=[[q[0],q[1],q[2]],[q[0],q[2],q[3]]]; N+=[[n]*3]*2
    for i in (0,-1):
        q=[r[i] for r in R]; n=np.zeros(3); n[a],n[b]=(-1 if i==0 else 1)*t[i]; T+=[[q[0],q[1],q[2]],[q[0],q[2],q[3]]]; N+=[[n]*3]*2
    return pack(T,N)
def extras(lod):
    o=[]; nu,nv=((16,8),(10,6),(6,4))[lod]; T1,T2,G="Bay121820","onyx","Bay131920"; n=lambda x:max(2,int(x/(lod+1)))
    for lab,(x,z) in zip(("Front","Rear"),L.HANDLES): y=depth("side",x,z); o+=[(lab,T2,blob((x,y,z),(9.5,.8,3.2),(3,3),nu,nv)),(lab,"paint",blob((x,y+1.4,z+.3),(12,1.3,1.8),(5,3),nu,nv))]
    o+=[("Front","paint",blob((57,97.5,125.),(9,11,6.5),(2.8,2.5),nu+4*(lod==0),nv,.75)),("Front",T1,blob((57.5,97,118.6),(9,11,3.),(2.8,2.5),nu,nv,.75)),("Front",T1,blob((66,84.5,117.5),(5,5.5,2.2),(3,3),nu,nv))]
    if lod<2:
        for w in (835,870,905,940,972): e=478-max(0,w-845)*1.045; o.append(("Body",T1,ribbon("front",np.vstack([fr([(u,w+(6 if 0 else 0)) for u in np.linspace(192-(w-835)*.12,e-14,n(8)+1)])]),1.5,1.6)))
        for w in (742,772,802):
            u=np.arange(592 if w<760 else 575 if w<790 else 560,913,32 if lod==0 else 64); o.append(("Body",T1,ribbon("front",fr([(min(x,912),w+(7 if i%4 in(1,2) else -7)) for i,x in enumerate(u)]),1.2,1.3)))
        for u in (640,776,905): o.append(("Body",T1,ribbon("front",fr([(u,996),(u,1034),(u,1074)]),1.6,3.2)))
        for u in (585,755,905): o.append(("Body",T1,ribbon("rear",fr([(u,952),(u,1010),(u,1060),(u,1108)]),1.5,3.4)))
        for w in (868,890,912): o.append(("Body",T1,ribbon("rear",fr([(u,w) for u in np.linspace(520,912,n(6)+1)]),1.,1.)))
    k=(20,12,8)[lod]; th=np.linspace(0,2*np.pi,k+1)
    for y,z in ((80.7,36.2),(69.,37.)):
        x=-(depth("rear",y,z)+3.5); T=[];N=[]; r=lambda R,X:np.stack([np.full(k+1,X),y+R*np.cos(th),z+R*np.sin(th)],1); rad=np.stack([0*th,np.cos(th),np.sin(th)],1); nx=np.array([-1.,0,0])
        for A,B,na in ((r(5.4,x+14),r(5.4,x),rad),(r(5.4,x),r(4.7,x),None),(r(4.7,x),r(4.5,x+7),-rad)):
            for i in range(k):
                q=[A[i],A[i+1],B[i+1],B[i]]; m=[na[i],na[i+1],na[i+1],na[i]] if na is not None else [nx]*4; T+=[[q[0],q[1],q[2]],[q[0],q[2],q[3]]]; N+=[[m[0],m[1],m[2]],[m[0],m[2],m[3]]]
        o.append(("Body","aluminium",pack(T,N))); D=r(4.5,x+7); o.append(("Body",T2,pack([[D[i],D[i+1],[x+7,y,z]] for i in range(k)],[[nx]*3]*k)))
    s=blob((-137,0,depth("top",-137,2)+1.5),(8.5,1.5,4.5),(2.5,2.),nu,nv); o.append(("Body","paint",s[(s[:,:,1]<=1e-6).all(1)])); return o
