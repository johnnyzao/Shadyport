import numpy as np, cv2 as c
np.random.seed(119)
N=2048
def noise(n):return c.resize(np.random.randn(n,n).astype('f'),(N,N),interpolation=c.INTER_CUBIC)
def sat(x):return np.clip(x,0,1)
def blend(a,b,f):return a+(b-a)*sat(f)[...,None]
for k in ['pills','kit']:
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
  l=(u+z+12)*.7071;h=(z+12-u)*.7071
  capsule=lambda lo,hi,r:sat((r-np.hypot(l-np.clip(l,lo,hi),h))*7+.5)
  ink=np.maximum(sat((3-abs(z-7))*7+.5),capsule(-7.3,7.3,5.75)-capsule(-7.3,-1.1,4.35)-sat((.52-np.hypot(l-np.clip(l,1.8,7.4),h-3.5))*7+.5))*paper
  rgb=blend(rgb,np.array([42,80,155],'f'),ink*.98)
  chips=0
  for xx,zz,w,h in [(-9,41.8,1.8,.56),(11,41.55,2.1,1.1),(18,41.7,1.2,.65),(-19,22.94,3,.68),(16,23.2,1.4,.83),(-16,31,.54,1.48)]:
   chips=chips+sat((1-((x-xx)/w)**2-((z-zz)/h)**2+.26*d+.22*g)*3)*(dep>0)*cap*sat((np.hypot(x,dep)-24)*1.5)
  chips=sat(chips+edge*.16*sat(pat)*cap)
  scratch=scratch*(.38+glass*.9)
  rub=sat((abs(z+9)-30)*.28)*glass*sat(pat-1.1)
  rgb=blend(rgb,np.array([116,110,101],'f'),chips*.73)
  rgb=blend(rgb,np.array([250,213,160],'f'),scratch*.62+rub*.37)
  rough=.25*glass+.44*cap+.73*paper-ink*.12;metal=0*z
  height=g*(glass*.012+cap*.016+paper*.038)-chips*.7-scratch*.32+ink*.05
 else:
  rgb=np.array([[165,46,44],[169,44,43],[45,46,55],[232,229,216],[150,142,128],[230,114,31]],'f')[ids]
  rgb+=((3.7*pat+1.5*a))[...,None]
  chips=sat(edge*.19+sat(cur*3)*sat(pat-.52)*.64)
  rgb=blend(rgb,np.array([242,190,154],'f'),(chips*.34+scratch*.52)*np.where(ids==2,.48,1))
  metal=(ids==4)*.84;rough=np.array([.5,.4,.57,.53,.31,.38],'f')[ids]
  height=g*.031+f*.031+d*.028-chips*.3-scratch*.35
 shade=np.clip(.99+.12*cur-.08*dirt-.34*(1-c.GaussianBlur(np.where(ids==0,1.,ao),(5,5),.85)),.48,1.12)
 if k=="pills":shade=np.where(paper,1-.08*sat((u-13)*.25)*sat((-z-19)*.18),shade)
 rgb*=shade[...,None]
 rough=sat(rough+pat*.035+scratch*.24+dirt*.1+chips*.12)
 dy,dx=np.gradient(height);norm=np.stack([-dx,dy,np.ones_like(dx)],2);norm/=np.linalg.norm(norm,axis=2,keepdims=True)
 _,labels=c.distanceTransformWithLabels((ids==0).astype("uint8"),c.DIST_L2,5,labelType=c.DIST_LABEL_PIXEL)
 for s,img in [('Color',rgb),('Normal',127.5*(1+norm)),('RM',np.stack([np.ones_like(rough),rough,metal],2)*255)]:
  img[ids==0]=img[ids!=0][labels[ids==0]-1]
  c.imwrite(k+s+'.png',np.clip(img[:,:,::-1],0,255).astype('uint8'))

