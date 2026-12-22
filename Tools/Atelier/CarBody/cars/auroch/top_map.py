"""Top depth sheet by rasterising triangles, 4 px/cm."""
import numpy as np; from scipy import ndimage as ni; from PIL import Image
z=np.load("dense.npz"); p,f=z["p"].astype(float),z["f"]; S=4; W,H=516*S,224*S; v=p[f]; nz=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0])[:,2]; v=v[(v[:,:,2].max(1)>60)&(np.abs(nz)>1e-7)]
D=np.full(W*H,-999.); q=np.stack([(v[:,:,0]+258)*S,(112-v[:,:,1])*S],2); ext=np.ceil(q.max(1)-q.min(1)).max(1); 
for lo,hi,n in ((0,1,2),(1,3,5),(3,8,12),(8,40,50),(40,9999,400)): # barycentric lattice as fine as the triangle needs
    m=(ext>lo)&(ext<=hi) if lo else ext<=hi
    if not m.any(): continue
    a,b=np.meshgrid(np.arange(n+1),np.arange(n+1)); k=a+b<=n; A,B=a[k]/n,b[k]/n; vv,qq=v[m],q[m]
    for s in range(0,len(vv),max(1,4000000//len(A))):
        e=slice(s,s+max(1,4000000//len(A))); w=np.stack([1-A-B,A,B],1); Q=np.einsum("kj,ijd->ikd",w,qq[e]).reshape(-1,2).astype(int); Z=(vv[e][:,:,2]@w.T).ravel(); np.maximum.at(D,Q[:,1].clip(0,H-1)*W+Q[:,0].clip(0,W-1),Z)
D=D.reshape(H,W); F=D[::-1]; ok=(D>-900)&(F>-900); D=np.where(ok,(D+F)/2,np.maximum(D,F)); np.save("top.npy",D.astype("f4")); m=D>-900
g=ni.gaussian_filter(np.where(m,D,0),1.5)/np.maximum(ni.gaussian_filter(m.astype(float),1.5),1e-6); gy,gx=np.gradient(g*S); N=np.stack([-gx,gy,np.ones_like(g)],2); N/=np.linalg.norm(N,axis=2,keepdims=True); im=np.stack([128+N[...,1]*240,128+N[...,0]*240,128+0*g],2).clip(0,255).astype("u1"); im[~m]=0; Image.fromarray(im[:H//2+8]).save("map_top.png")
