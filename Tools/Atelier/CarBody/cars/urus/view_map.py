"""Scan as depth sheets for front, rear and top, 4 px/cm, both halves averaged. Measurement only."""
import numpy as np; from scipy import ndimage as ni; from PIL import Image
z=np.load("dense.npz"); p,f=z["p"].astype(float),z["f"]; S=4; v=p[f]; a=np.linalg.norm(np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]),axis=1)/2; rng=np.random.default_rng(1)
# name: horizontal axis, vertical axis, depth axis, sign, size, origin (h,v) of the sheet's top-left, h direction
V=dict(front=(1,2,0,1,(224,168),(-112,168)),rear=(1,2,0,-1,(224,168),(-112,168)),top=(0,1,2,1,(516,224),(-258,112)))
n=np.clip((a*S*S*10).astype(int)+1,1,40); i=np.repeat(np.arange(len(v)),n); r=rng.random((len(i),2)); q=r.sum(1)>1; r[q]=1-r[q]; s=np.vstack([v[i,0]+r[:,:1]*(v[i,1]-v[i,0])+r[:,1:]*(v[i,2]-v[i,0]),p])
for k,(h,w,d,sg,(W,H),(h0,w0)) in V.items():
    W*=S;H*=S; m=s[:,d]*sg>(20 if d==2 else 60); q=s[m]; u=((q[:,h]-h0)*S).astype(int).clip(0,W-1); t=((w0-q[:,w])*S).astype(int).clip(0,H-1); D=np.full(W*H,-999.); np.maximum.at(D,t*W+u,q[:,d]*sg); D=D.reshape(H,W)
    F=D[:,::-1] if h==1 else D[::-1]; ok=(D>-900)&(F>-900); D=np.where(ok,(D+F)/2,np.maximum(D,F)); np.save(k+".npy",D.astype("f4")); m=D>-900
    g=ni.gaussian_filter(np.where(m,D,0),1.8)/np.maximum(ni.gaussian_filter(m.astype(float),1.8),1e-6); gy,gx=np.gradient(g*S); N=np.stack([-gx,gy,np.ones_like(g)],2); N/=np.linalg.norm(N,axis=2,keepdims=True); im=np.stack([128+N[...,1]*240,128+N[...,0]*240,128+0*g],2).clip(0,255).astype("u1"); im[~m]=0; I=Image.fromarray(im)
    if h==1: I=I.crop((0,0,W//2+8,H)).resize((W+16,H*2)) # half the car at twice the size
    else: I=I.crop((0,0,W,H//2+8))
    I.save(f"map_{k}.png"); print(k,I.size)
