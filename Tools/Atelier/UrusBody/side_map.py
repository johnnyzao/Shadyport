"""Side of the scan as a depth map: outermost |y| per (x,z), averaged over both sides. Measurement only."""
import numpy as np; from scipy import ndimage as ni; from PIL import Image
z=np.load("dense.npz"); p,f=z["p"].astype(float),z["f"]; S=4; W,H=int(512*S),int(168*S)
v=p[f]; a=np.linalg.norm(np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]),axis=1)/2
rng=np.random.default_rng(1); D=[]
for sg in (-1,1):
    m=(v[:,:,1].mean(1)*sg>50); q=v[m]; n=np.clip((a[m]*S*S*14).astype(int)+1,1,40); i=np.repeat(np.arange(len(q)),n); r=rng.random((len(i),2)); fl=r.sum(1)>1; r[fl]=1-r[fl]
    s=q[i,0]+r[:,:1]*(q[i,1]-q[i,0])+r[:,1:]*(q[i,2]-q[i,0]); s=np.vstack([s,q.reshape(-1,3)]); u=((256-s[:,0])*S).astype(int).clip(0,W-1); w=((168-s[:,2])*S).astype(int).clip(0,H-1); d=np.full(W*H,-1.); np.maximum.at(d,w*W+u,s[:,1]*sg); D.append(d.reshape(H,W))
ok=(D[0]>0)&(D[1]>0); d=np.where(ok,(D[0]+D[1])/2,np.maximum(*D)); asym=np.abs(D[0]-D[1])[ok]; print("left/right difference p50 %.2f p90 %.2f cm"%tuple(np.quantile(asym,[.5,.9])))
np.save("side.npy",d.astype("f4")); m=d>0; g=ni.gaussian_filter(np.where(m,d,0),2.2)/np.maximum(ni.gaussian_filter(m.astype(float),2.2),1e-6); gy,gx=np.gradient(g*S); n=np.stack([-gx,gy,np.ones_like(g)],2); n/=np.linalg.norm(n,axis=2,keepdims=True)
im=((n*.5+.5)*255).astype("u1"); im[...,0]=np.clip(128+n[...,1]*300,0,255); im[...,1]=np.clip(128+n[...,0]*600,0,255); im[...,2]=128; im[~m]=0
I=Image.fromarray(im); I.save("side_normal.png"); I.crop((560,60,1560,560)).resize((2000,1000)).save("side_crop.png")
