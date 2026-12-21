"""Detail that follows a finished sheet: read its depth, lay a bar on it, or simplify a solid of the source."""
import os,shutil,subprocess
import numpy as np; from draw import AX; from soup import edges,faces,pack,strip,un; from car import RECT
F={k:dict(np.load(f"car/{k}.npz")) for k in AX}
def depth(k,a,b):
    a0,b0,H,na,nb=RECT[k]; Y=F[k]["Y"]; i,j=int(round((a-a0)/H)),int(round((b-b0)/H)); s=np.s_[max(0,j-2):j+3,max(0,i-2):i+3]; return float(np.nanmedian(Y[s]))
def above(p,sheet):
    """Height of each point over a sheet, or NaN beside it."""
    a,b,d,sg=AX[sheet]; a0,b0,H,na,nb=RECT[sheet]; A,B=[abs(p[:,x]) if x==1 else p[:,x] for x in (a,b)]
    i,j=np.round((A-a0)/H).astype(int),np.round((B-b0)/H).astype(int); on=(i>=0)&(i<na)&(j>=0)&(j<nb); y=np.full(len(p),np.nan); y[on]=F[sheet]["Y"][j[on],i[on]]; return (abs(p[:,1]) if d==1 else p[:,d]*sg)-y
def inside_of(p,sheet,room):
    """Points above a sheet come down to room centimetres under it."""
    d,sg=AX[sheet][2:]; q=p.copy(); h=above(p,sheet)+room; k=np.isfinite(h)&(h>0); q[k,d]-=(h*(np.sign(p[:,1]) if d==1 else sg))[k]; return q
def clip(p,f,g):
    """Keep the side of a solid where g(points) > 0. The cut is straight inside each triangle, so it never follows their teeth."""
    v=g(p); p=list(p); at={}; out=[]
    def mid(a,b):
        k=(min(a,b),max(a,b))
        if k not in at: t=v[a]/(v[a]-v[b]); at[k]=len(p); p.append(p[a]+(p[b]-p[a])*t)
        return at[k]
    on=(v[f]>0).sum(1); out=[f[on==3]]; new=[]
    for q in f[(on==1)|(on==2)]:
        i=[k for k in range(3) if (v[q[k]]>0)==(sum(v[q]>0)==1)][0]; a,b,c=q[i],q[(i+1)%3],q[(i+2)%3]; x,y=mid(a,b),mid(a,c)
        new+=[[a,x,y]] if v[a]>0 else [[x,b,c],[x,c,y]]
    return np.array(p),np.vstack(out+([np.array(new)] if new else [])).astype(int)
def skirt(t,g,way):
    """Carries the cut edge of a solid on into the car, so the two meet along one clean line. way is for the side y<0."""
    e=edges(t); e=e[(abs(g(e.reshape(-1,3)))<.06).reshape(-1,2).all(1)]; w=np.where(e[:,:1,1:2]>0,1,-1)*np.array([0,-1,0.])*way[1]+np.array([way[0],0,way[2]]); a,b=e[:,0],e[:,1]; w=w[:,0]; q=strip(a,b,b+w,a+w); r=q[:,::-1].copy(); r[:,:,3:6]*=-1; return np.vstack([q,r])
def cap(t,flat):
    """Closes the open edges of a solid that lie where flat(points) is 0."""
    e=edges(t); e=e[(abs(flat(e.reshape(-1,3)))<.06).reshape(-1,2).all(1)]; out=[]
    for s in (-1,1):
        k=e[e[:,0,1]*s>0]
        if len(k): c=np.repeat(k.reshape(-1,3).mean(0)[None],len(k),0); q=faces(np.stack([k[:,0],k[:,1],c],1)); r=q[:,::-1].copy(); r[:,:,3:6]*=-1; out+=[q,r]
    return np.vstack(out) if out else np.zeros((0,3,8))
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
def solid(name,target,error=.004,crease=35.,both=False,sink=None,trim=None):
    """One separate solid of the source with far fewer triangles. Half of it (y<0) unless both is set."""
    z=np.load("dense.npz"); s=np.load("separate.npz"); f=z["f"][s["label"]==list(s["names"]).index(name)]; p=z["p"].astype(float)
    if not both: f=f[p[f,1].mean(1)<0]
    u,i=np.unique(f,return_inverse=True); p=p[u]; i=i.reshape(-1,3); d=f"car/so_{name}{target}"; os.makedirs(d,exist_ok=True); i.astype("<u4").tofile(d+"/i.bin"); p.astype("<f4").tofile(d+"/p.bin")
    subprocess.run(["node","simplify_free.mjs",d,str(target),str(error)],check=True); i=np.fromfile(d+"/o.bin","<u4").reshape(-1,3); shutil.rmtree(d)
    q=p[i]-p.mean(0)
    if (np.cross(q[:,0],q[:,1])*q[:,2]).sum()<0: i=i[:,::-1] # scans arrive inside out: dark parts hide it until something light shows through
    if trim: # cut after simplifying: a fixed edge with hundreds of points makes the simplifier fold triangles over
        p,i=trim(p,i); p,w=np.unique(np.round(p,3),axis=0,return_inverse=True); i=w.ravel()[i]; i=i[(i[:,0]!=i[:,1])&(i[:,1]!=i[:,2])&(i[:,0]!=i[:,2])]
    if sink: p=sink(p) # the root goes under the skin
    v=p[i]; g=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]); a=np.linalg.norm(g,axis=1); i,g=i[a>1e-6],g[a>1e-6]; n=un(g); N=np.zeros((*i.shape,3)); at={}
    for t,q in enumerate(i):
        for c in q: at.setdefault(c,[]).append(t)
    lim=np.cos(np.radians(crease))
    for t,q in enumerate(i):
        for j,c in enumerate(q): k=np.array(at[c]); k=k[n[k]@n[t]>lim]; N[t,j]=g[k].sum(0)
    return pack(p[i]*[1,-1,1],N*[1,-1,1]) # pack mirrors y back
