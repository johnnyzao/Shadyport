import cv2 as c,numpy as np
rng=np.random.default_rng(45)
def save(p,a):c.imwrite(p+'.png',np.clip(a,0,255).astype('uint8')[...,::-1])
def maps(p,col,h,r):
 y,x=np.gradient(h)
 N=np.stack([-x,y,np.ones_like(x)],2)
 save(p+'N',127.5+127.5*N/np.linalg.norm(N,axis=2,keepdims=True))
 save(p+'R',np.stack([r*0+255,r,r*0],2));save(p+'C',col)
Y,X=np.indices((2048,2048),dtype='f')
x=(X%1024-512)*420/2048;z=(Y-1024)*266/2048
im=c.imread('referencia.png').astype('f')
u=np.where(X<1024,300+x*2.49,1082+x*2.49)
v=389+z*2.48
a=c.remap(im,u,v,c.INTER_LINEAR)
g=a.mean(2)
wear=np.clip(c.GaussianBlur(g,(0,0),2)-c.GaussianBlur(g,(0,0),18),-15,44)
wear[g>110]=0
wear*=1-np.clip((17-abs(x))/3,0,1)*np.clip((np.where(X<1024,-112,-55)-z)/4,0,1)
wear+=np.maximum(0,c.GaussianBlur(g,(0,0),1.25)-c.GaussianBlur(g,(0,0),5)-5)*((abs(x)<85)&(z>0)&(z<106)&(X>1024))
paint=np.clip((a[:,:,0]-a[:,:,2]-8)/58,0,1)*((X<1024)&(z>0)&(g<120))
for n,m in [('wear',wear+80),('paint',paint*255)]:c.imwrite(n+'.png',m.astype('uint8'))
sin=np.sin
weave=sin(x*4.12+z*4.52)*sin(x*4.12-z*4.52)+.42*sin(x*9.7)*sin(z*11.4)
noise=rng.normal(size=x.shape).astype('f')
r=c.resize(c.imread('nylon/roughness.png',0),(2048,2048))
color=c.resize(c.imread('nylon/basecolor.png'),(2048,2048)).astype('f')
print(color.mean(),r.mean())
color+= (wear*1.14+weave*33+4+noise*2)[:,:,None]+paint[:,:,None]*[-12,14,69]
maps('face',color,weave*.56+noise*.034+paint*.3,r+weave*14-wear*.6-paint*21)
y,x=np.indices((1024,256));h=sin(x*1.7)*.32+sin(y*1.1)*.65+sin(x*.36)*sin(y*1.1)*.44
maps('tab',[27,65,136]+h[:,:,None]*19,h*.48,168+12*h)
