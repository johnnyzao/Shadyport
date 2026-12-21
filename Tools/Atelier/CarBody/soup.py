"""Triangle soup helpers: position, normal and texture coordinate per corner, clockwise fronts as the game reads them."""
import numpy as np
un=lambda a:a/np.maximum(np.linalg.norm(a,axis=-1,keepdims=True),1e-12)
def soup(p,f,n): return np.concatenate([p[f],n,np.full((*f.shape,2),-1.)],2)
def flip(t): t=t[:,::-1].copy(); t[:,:,[1,4]]*=-1; return t
def faces(p,inside=None):
    a=np.asarray(p,float).reshape(-1,3,3)
    n=np.cross(a[:,2]-a[:,0],a[:,1]-a[:,0])
    if inside is not None:
        rev=(n*(a.mean(1)-inside)).sum(1)<0
        a[rev]=a[rev,::-1]
        n[rev]*=-1
    n/=np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1.e-10)
    return np.concatenate((a,np.repeat(n[:,None,:],3,1),np.full((*a.shape[:2],2),-1.)),2)
def strip(a,b,c,d,inside=None):
    return faces(np.stack((a,b,c,a,c,d),1).reshape(-1,3,3),inside)
def edges(t):
    v=t[:,:,:3]
    e=v[:,[0,1,1,2,2,0]].reshape(-1,2,3)
    _,ids=np.unique(e.reshape(-1,3).round(4),axis=0,return_inverse=True)
    _,i,n=np.unique(np.sort(ids.reshape(-1,2),1),axis=0,return_index=True,return_counts=True)
    return e[i[n==1]]
def without_crumbs(t,least=12):
    """Drops loose groups of fewer than least triangles: bits of a neighbour that came along with a separated part."""
    from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components as groups
    u,i=np.unique(t[:,:,:3].reshape(-1,3).round(2),axis=0,return_inverse=True); f=i.reshape(-1,3); _,g=groups(coo_matrix((np.ones(2*len(f)),(f[:,[0,1]].ravel(),f[:,[1,2]].ravel())),(len(u),)*2),False); g=g[f[:,0]]; return t[np.bincount(g)[g]>=least]
def add(slots,key,t):
    if len(t):slots[key]=np.vstack([slots[key],t]) if key in slots else t
def pack(T,N):
    T=np.asarray(T,float).reshape(-1,3,3).copy(); N=np.asarray(N,float).reshape(-1,3,3).copy(); N/=np.maximum(np.linalg.norm(N,axis=2,keepdims=True),1e-9); T[...,1]*=-1; N[...,1]*=-1; g=np.cross(T[:,2]-T[:,0],T[:,1]-T[:,0]); ok=np.linalg.norm(g,axis=1)>1e-5; f=(g*N.sum(1)).sum(1)<0; T[f]=T[f][:,[0,2,1]]; N[f]=N[f][:,[0,2,1]]; return np.concatenate([T,N,np.full((*T.shape[:2],2),-1.)],2)[ok]
def blob(C,h,e,nu,nv,shear=0.):
    sg=lambda a,p:np.sign(a)*np.abs(a)**p; u=np.linspace(-np.pi,np.pi,nu+1); v=np.linspace(-np.pi/2,np.pi/2,nv+1); a,b=np.meshgrid(u,v,indexing="ij"); a1,b1=2/e[0],2/e[1]
    P=np.stack([sg(np.cos(b),b1)*sg(np.cos(a),a1),sg(np.cos(b),b1)*sg(np.sin(a),a1),sg(np.sin(b),b1)],2)*h; N=np.stack([sg(np.cos(b),2-b1)*sg(np.cos(a),2-a1),sg(np.cos(b),2-b1)*sg(np.sin(a),2-a1),sg(np.sin(b),2-b1)],2)/h
    P[...,0]-=shear*P[...,1]; N[...,1]+=shear*N[...,0]; P=P+C; i,j=np.meshgrid(np.arange(nu),np.arange(nv),indexing="ij"); q=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]; T=[];M=[]
    for t in ((0,1,2),(0,2,3)): T.append(np.stack([P[q[k]] for k in t],2).reshape(-1,3,3)); M.append(np.stack([N[q[k]] for k in t],2).reshape(-1,3,3))
    return pack(np.vstack(T),np.vstack(M))
