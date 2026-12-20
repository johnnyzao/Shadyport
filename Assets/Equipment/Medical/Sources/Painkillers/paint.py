import numpy as np, cv2 as c
np.random.seed(119)
N=2048
def noise(n):return c.resize(np.random.randn(n,n).astype('f'),(N,N),interpolation=c.INTER_CUBIC)
def sat(x):return np.clip(x,0,1)
def blend(a,b,f):return a+(b-a)*sat(f)[...,None]
for k in ['pills']:
 def read(s,mask=False):
  p=c.imread(k+('-wear/masks/' if mask else '-maps/')+s+'.png',-1)
  return p.astype('f')/(65535 if p.dtype==np.uint16 else 255)
 def mono(s,mask=False):
  p=read(s,mask);return p if p.ndim==2 else p[:,:,2]
 a,b,d,f,g=[noise(n) for n in (24,72,240,760,N)]
 pat=a*.42+b*.5+d*.58+f*.61+g*.52
 ids=np.rint(mono('material_id')*255).astype(int)
 edge=mono('edge_chips',True);dirt=mono('cavity_dirt',True)
 ao=mono('ambient_occlusion');cur=mono('curvature')-.5
 dep,z,x=read('position')[:,:,:3].transpose(2,0,1)
 marks=np.zeros((N,N),'uint8')
 for i in range(1250):
  X,Y=np.random.randint(N,size=2);dx,dy=np.random.randn(2)*np.random.exponential(10)
  c.line(marks,(X,Y),(int(X+dx),int(Y+dy)),np.random.randint(70,240),1,c.LINE_AA)
 scratch=marks.astype('f')/255
 if k=='pills':
  x=x*58-29;z=z*87.1-45;dep=dep*58-29
  u=np.arctan2(x,dep)*25.32
  paper=ids==3;cap=ids==2;glass=ids==1
  rgb=np.array([[200,170,130],[154,73,34],[240,238,231],[239,229,206]],'f')[ids]
  rgb+=((.5+np.sin(z*.29))*6*glass+pat*3)[...,None]
  # Transfer the player's actual red silhouette, keeping the lightning bolt as exposed paper.
  ref=c.imread('painkillers.png').astype('f')
  blue,green,red=c.split(ref)
  mark=sat((red-green-34)/70)[395:568,596:747]
  c.imwrite('print.png',(mark*255).astype('uint8'))
  logo=c.remap(mark,(75+6.05*x).astype('f'),(86-(z+12.6)*6.07).astype('f'),c.INTER_LINEAR)
  ink=np.maximum(sat((3-abs(z-7))*7+.5),logo*(dep>0))*paper
  rgb=blend(rgb,np.array([164,30,35],'f'),ink*.98)
  # Paper creases and scuffing at the upper and lower edges.
  crease=sat(1-abs(u-19+(z-12)*.48)/1.3)*sat((z-9)*.8)
  crease+=sat(1-abs(u+23-(z+27)*.34)/.6)*sat((-z-23)*.75)
  rgb=blend(rgb,np.array([127,106,82],'f'),crease*paper*sat(.28+pat*.24))
  chips=0
  for xx,zz,w,h in [(-9,41.8,1.8,.56),(11,41.55,2.1,1.1),(18,41.7,1.2,.65),(-19,22.94,3,.68),(16,23.2,1.4,.83),(-16,31,.54,1.48)]:
   chips=chips+sat((1-((x-xx)/w)**2-((z-zz)/h)**2+.26*d+.22*g)*3)*(dep>0)*cap*sat((np.hypot(x,dep)-24)*1.5)
  chips=sat(chips+edge*.16*sat(pat)*cap)
  scratch=scratch*(.38+glass*.9)
  # Distinct diagonal scratches near the front base, coordinates in millimetres.
  for x0,z0,x1,z1 in [(-20,-38,-18,-42),(-18,-39,-15,-37.5),(-11,-38,-7.7,-44),(-6,-39,-3,-38)]:
   vx,vz=x1-x0,z1-z0
   t=sat(((x-x0)*vx+(z-z0)*vz)/(vx*vx+vz*vz))
   scar=sat((.20-np.hypot(x-x0-vx*t,z-z0-vz*t))*6)*glass*(dep>0)
   scratch=np.maximum(scratch,scar*.76)
  rub=sat((abs(z+9)-30)*.28)*glass*sat(pat-1.1)
  rgb=blend(rgb,np.array([116,110,101],'f'),chips*.73)
  rgb=blend(rgb,np.array([250,213,160],'f'),scratch*.62+rub*.37)
  rough=.25*glass+.44*cap+.73*paper-ink*.12;metal=0*z
  height=g*(glass*.012+cap*.016+paper*.038)-chips*.7-scratch*.32+ink*.05
 shade=np.clip(.99+.12*cur-.08*dirt-.34*(1-c.GaussianBlur(np.where(ids==0,1.,ao),(5,5),.85)),.48,1.12)
 if k=="pills":shade=np.where(paper,1-.08*sat((u-13)*.25)*sat((-z-19)*.18),shade)
 rgb*=shade[...,None]
 rough=sat(rough+pat*.035+scratch*.24+dirt*.1+chips*.12)
 dy,dx=np.gradient(height);norm=np.stack([-dx,dy,np.ones_like(dx)],2);norm/=np.linalg.norm(norm,axis=2,keepdims=True)
 _,labels=c.distanceTransformWithLabels((ids==0).astype("uint8"),c.DIST_L2,5,labelType=c.DIST_LABEL_PIXEL)
 for s,img in [('Color',rgb),('Normal',127.5*(1+norm)),('RM',np.stack([np.ones_like(rough),rough,metal],2)*255)]:
  img[ids==0]=img[ids!=0][labels[ids==0]-1]
  c.imwrite(k+s+'.png',np.clip(img[:,:,::-1],0,255).astype('uint8'))

