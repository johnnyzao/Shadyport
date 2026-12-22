"""Dense source to game centimetres, one half, welded, with curvature and colour fields."""
import sys, time; sys.path.insert(0,"../../Tools/Atelier"); sys.dont_write_bytecode=True
import numpy as np, trimesh, scipy.sparse as sp
from PIL import Image; from scipy.ndimage import map_coordinates
from AurochConfig import LENGTH,WIDTH,HEIGHT
t=time.time(); m=trimesh.load("../../Assets/Vehicles/Auroch/Auroch-original.glb",process=False).to_geometry()
f=np.asarray(m.faces); uv=np.asarray(m.visual.uv); mat=m.visual.material
p=np.asarray(m.vertices)[:,[2,0,1]]*[LENGTH,-LENGTH,LENGTH]
p[:,0]=(p[:,0]-p[:,0].min())*LENGTH/np.ptp(p[:,0])-LENGTH/2; p[:,1]*=(WIDTH/2)/abs(p[p[:,2]<90,1]).max(); p[:,2]*=HEIGHT/p[:,2].max()
im=np.asarray(mat.baseColorTexture.convert("RGB")).astype("f4"); print("texture",im.shape)
q=np.stack([(1-uv[:,1])*im.shape[0]-.5,uv[:,0]*im.shape[1]-.5]); rgb=np.stack([map_coordinates(im[:,:,i],q,order=1,mode="nearest") for i in range(3)],1)
_,i,w=np.unique((p/2e-4).round().astype(np.int64),axis=0,return_index=True,return_inverse=True); w=w.ravel()
c=np.zeros((len(i),3)); np.add.at(c,w,rgb); c/=np.bincount(w)[:,None]; P=p[i]; F=w[f]; k=(F[:,0]!=F[:,1])&(F[:,1]!=F[:,2])&(F[:,0]!=F[:,2])
np.savez("dense.npz",p=P.astype("f4"),f=F[k],fuv=uv[f[k]].astype("f4"),rgb=c.astype("f4")); print(len(P),k.sum(),P.min(0),P.max(0),f"{time.time()-t:.0f}s")
v=P[F[k]]; n=np.cross(v[:,2]-v[:,0],v[:,1]-v[:,0]); N=np.zeros_like(P); [np.add.at(N,F[k][:,j],n) for j in range(3)]; N/=np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-12)
E=np.concatenate([F[k][:,[0,1]],F[k][:,[1,2]],F[k][:,[2,0]]]); d=P[E[:,1]]-P[E[:,0]]; h=(N[E[:,0]]*d).sum(1)/np.maximum(np.linalg.norm(d,axis=1),1e-9)
H=(np.bincount(E[:,0],h,len(P))+np.bincount(E[:,1],-(N[E[:,1]]*d).sum(1)/np.maximum(np.linalg.norm(d,axis=1),1e-9),len(P)))/np.maximum(np.bincount(E.ravel(),minlength=len(P)),1)
S=8
def view(name,u,vv,depth,W,Hh,uo,vo):
    x=((u-uo)*S).round().astype(int); y=((vo-vv)*S).round().astype(int); o=np.argsort(depth); o=o[(x[o]>=0)&(x[o]<W)&(y[o]>=0)&(y[o]<Hh)]
    a=np.full((Hh,W),128,"u1"); a[y[o],x[o]]=np.clip(128-H[o]*900,0,255); b=np.full((Hh,W,3),200,"u1"); b[y[o],x[o]]=c[o]
    Image.fromarray(a).resize((W//2,Hh//2)).save(f"curv_{name}.png"); Image.fromarray(b).save(f"col_{name}.png")
view("left",-P[:,0],P[:,2],-P[:,1]*1.,4200,1360,-262,168); view("front",P[:,1],P[:,2],P[:,0],1760,1360,-110,168); view("back",-P[:,1],P[:,2],-P[:,0],1760,1360,-110,168); view("top",-P[:,0],-P[:,1],P[:,2],4200,1760,-262,110)
print(f"{time.time()-t:.0f}s")
