import numpy as np, cv2 as c
np.random.seed(42)
N=1536
y,x=np.mgrid[:N,:N].astype('f')
u=(x/N-.5)*704
z=426-y/N*416
def noise(n):
 return c.resize(np.random.randn(n,n).astype('f'),(N,N),interpolation=c.INTER_CUBIC)
a,b,d,f,g=[noise(n) for n in (12,48,160,480,N)]
pat=a*.42+b*.5+d*.58+f*.61+g*.52
scratch=np.zeros((N,N),'uint8')
for i in range(220):
 X,Y=np.random.randint(N,size=2); dx,dy=np.random.randn(2)*np.random.exponential(17)
 c.line(scratch,(X,Y),(int(X+dx),int(Y+dy)),np.random.randint(50,240),np.random.choice([1,1,2]),c.LINE_AA)
scratch=scratch/255
for can in [True,False]:
 base=np.zeros((N,N,3),'f')+([61,63,64] if can else [123,129,130])
 edge=np.minimum(y,N-y)/N*416 if can else np.minimum.reduce([x,y,N-x,N-y])/N*65
 worn=pat+3*np.exp(-edge/8)
 rust=worn>3.32
 if can:
  h=((u-23+44)%88)-44
  rust|=(pat+6*np.exp(-abs(h)/15-abs(z-367)/26)>3.1)
  logo=c.imread('smoke.png').astype('f')
  px=682+112*np.sin(u/112)
  py=686-z-32*(1-np.cos(u/112))
  l=c.remap(logo,px,py,c.INTER_LINEAR)
  mark=(abs(u)<85)&(py>357)&(py<510)&(l[:,:,1]>100)&(l[:,:,1]>l[:,:,2]+9)
  mask=np.zeros((N,N),'uint8')
  c.putText(mask,'SM 18',(535,310),c.FONT_HERSHEY_DUPLEX,2.4,255,7)
  mark|=np.rot90(mask)>0
  base[mark&(pat<2.7)]=[151,189,190]
  stripe=(abs(z-108)<30)&((u-z*.78)%66<33)&(pat<1.36)
  base[stripe]=[202,199,177]
 base[rust]=[122,83,56]
 chip=(worn>4.18)|(scratch>.48)
 base[chip]=[175,175,166]
 base+=(a*4+b*3+d*3+f*3+g*5+scratch*31-np.roll(scratch,3,axis=1)*60)[:,:,None]
 height=pat*1.1+chip*16+scratch*26+rust*10
 dy,dx=np.gradient(height)
 def write(n,v):c.imwrite(('can' if can else 'steel')+n+'.png',np.clip(v,0,255).astype('uint8')[:,:,::-1])
 write('Color',base)
 write('Normal',np.stack([128-dx*2,128+dy*2,x*0+252],2))
 write('RM',np.stack([x*0+255,(150 if can else 109)+pat*10+rust*60-chip*45,(110 if can else 184)+chip*60-rust*85],2))

