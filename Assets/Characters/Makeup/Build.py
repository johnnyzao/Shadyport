"""Original cosmetic shapes. Run from the repository root with OpenCV and NumPy."""
import cv2 as cv, numpy as np, json, hashlib
from pathlib import Path
out=Path('output/raven-makeup-study')
p=next((Path.home()/'Humanoit/PrivateAssets').glob('*-Fit10-Blender/Fit12/Unreal/RavenLayers'))
for d in ['masks','maps','renders']:(out/d).mkdir(parents=True,exist_ok=True)
cv.setNumThreads(3)
def read(f):return cv.imread(str(p/f),1)[:,:,::-1].copy()
def save(f,x):assert cv.imwrite(str(out/f),x[:,:,::-1] if x.ndim==3 else x)
def region(im,index):return im[:,index*2560:index*2560+2560].copy()
atlas=read('T_RavenColor.png')
base=region(atlas,2)
scar=region(atlas,1)
heart=read('T_RavenControl.png')[:,:2560,0]>0
original=read('ref_Skin_BaseColor.png')
for name in ['Normal','Control']:
 im=read('T_Raven'+name+'.png')
 for idx in [1,2]:
  cropped=region(im,idx)
  if name=='Control':cropped[:,:,0]=255;cropped[:,:,2]=0
  save('maps/'+name+str(idx)+'.png',cropped)
looks={'None':('000000','000000'),'Switchblade':('382434','64152f'),'Quill':('215659','582135'),'Breakwater':('34244e','934740'),'Afterhours':('402334','300f25'),'Masquerade':('202942','36112b'),'Solstice':('ae5021','9e392d'),'Undertow':('125565','573149')}
# Design coordinates are upright half-scale face pixels, measured from the inner eye.
def blank():return np.zeros((2048,2560),'uint8')
def blur(a,r):return cv.GaussianBlur(a,(0,0),r)
def poly(a,pts,v=255):
 cv.fillPoly(a,[np.rint(np.array(pts)*2).astype('i')],v,lineType=cv.LINE_AA)
def mask(k):
 ink,shade,lip=blank(),blank(),blank()
 if not k:return np.stack((ink,shade,lip),2)
 for sign in (-1,1):
  def pt(x,y):return (512+sign*(148+x),y)
  def shape(a,points,v=255):poly(a,[pt(*z) for z in points],v)
  def dot(a,x,y,r,v=255):cv.circle(a,tuple(int(i*2) for i in pt(x,y)),int(r*2),v,-1,cv.LINE_AA)
  def haze(x,y,w,h,ang,v):
   a=blank()
   cv.ellipse(a,tuple(int(i*2) for i in pt(x,y)),(2*w,2*h),ang*sign,0,360,v,-1)
   cv.max(shade,blur(a,24),dst=shade)
  haze(110,292,103,34,3,155 if k!=4 else 224)
  haze(147,339,85,18,-9,115 if k!=4 else 196)
  shape(ink,[(-15,340),(15,318),(53,307),(102,304),(147,308),(184,315),(206,312),(250,274),(228,312),(192,338),(149,328),(88,322),(28,328)])
  shape(ink,[(69,343),(137,339),(187,325),(217,318),(186,341),(144,349)])
  if k==1:
   shape(ink,[(141,350),(216,330),(251,300),(219,342)])
   dot(ink,221,357,5)
  if k==2:
   for x,y,w in [(100,264,82),(151,257,86),(191,262,93)]:
    shape(ink,[(x,y),(x+31,y+7),(x+w,216),(x+w-34,265),(x+6,y+14)])
   shape(ink,[(168,332),(235,319),(253,311),(215,343)])
  if k==3:
   shape(shade,[(4,315),(70,242),(165,240),(279,192),(253,252),(212,322),(184,356),(82,410),(116,367),(26,349)],225)
   shape(ink,[(103,343),(200,326),(284,222),(232,332),(144,376),(182,347),(103,370),(61,396)])
   shape(ink,[(191,362),(246,336),(212,368),(135,397)])
   shape(ink,[(68,271),(157,241),(267,206),(181,251)])
  if k==4:
   haze(164,301,96,59,-18,245)
   if sign==1:
    haze(211,348,74,25,26,176)
    haze(256,376,62,12,30,111)
    for i in range(3):shape(shade,[(122,336+i*9),(199,329+i*10),(307-i*9,401+i*7),(219,365+i*8)],138)
   else:haze(87,355,72,17,7,160)
  if k==5:
   shape(shade,[(4,331),(68,280),(105,133),(125,254),(228,307),(156,355),(107,466),(77,367)],212)
   shape(ink,[(72,282),(96,221),(101,158),(115,251),(153,281),(111,265),(99,242)])
   shape(ink,[(37,341),(97,354),(173,338),(128,371),(108,438),(95,382)])
   dot(ink,107,453,6)
   shape(ink,[(17,748),(53,738),(101,697),(72,735),(31,755),(16,757)])
  if k==6:
   cv.ellipse(ink,tuple(int(i*2) for i in pt(110,317)),(212,144),0,192,348,241,7,cv.LINE_AA)
   for x,y,r in [(107,379,9),(107,403,4),(86,379,3),(128,379,3)]:dot(ink,x,y,r)
   shape(shade,[(28,308),(63,268),(118,254),(172,276),(198,309),(136,298),(74,298)],228)
  if k==7:
   for j in range(2):
    xs=np.arange(4,269)
    ys=357+22*j+np.sin(xs/54)*18-(xs/268)**3*41
    width=(np.sin(np.pi*(xs-4)/264)**.7)*(13-5*j)
    shape(shade if j==0 else ink,list(zip(xs,ys))+list(zip(xs[::-1],(ys+width)[::-1])),245)
   for j in range(3):dot(ink,211+j*20,353-j*11,5-j)
 # Rounded cupid bow, slightly softer perimeter on the lower lip.
 points=[(0,680),(38,673),(69,676),(99,687),(132,711),(170,739),(174,753),(151,775),(106,804),(69,822),(31,828),(0,827)]
 poly(lip,[(512+x,y) for x,y in points]+[(512-x,y) for x,y in points[::-1]])
 if k==3:lip[:,1015:1033]//=3
 if k==6:lip[:1492]=(lip[:1492]*.49).astype('u1')
 if k==7:lip=(lip.astype('f')*np.exp(-((np.arange(2560)-1024)/238)**2)).astype('u1')
 return np.stack((blur(ink,1.55),blur(shade,2.4),blur(lip,7)),2)[::-1].copy()
def paint(src,m,eye,mouth):
 # Optical density preserves luminance variations and the original pore pattern.
 rgb=src.astype('f')
 for i,color,strength in [(1,eye,.93),(0,'0b0913',.98),(2,mouth,.95)]:
  a=m[:,:,i:i+1].astype('f')*(strength/255)
  tint=np.array(list(bytes.fromhex(color)),dtype='f')
  rgb+=a*(tint*(.55+rgb[:,:,:1]/344)-rgb)
 return np.clip(rgb+.5,0,255).astype('u1')
report={}
for k,(name,(eye,mouth)) in enumerate(looks.items()):
 m=mask(k)
 save('masks/'+name+'.png',m)
 result=paint(base,m,eye,mouth)
 save('maps/'+name+'.png',result)
 support=(m>0).any(2)
 assert not np.any(result[~support]!=base[~support])
 assert not k or (m.max((0,1))>0).all()
 assert not np.any(m[:,:,1].astype('i')*m[:,:,2])
 report[name]={'shadow':eye,'lips':mouth,'coverage':np.count_nonzero(m,axis=(0,1)).tolist(),'mask_sha256':hashlib.sha256((out/'masks'/(name+'.png')).read_bytes()).hexdigest()}
 print(name,report[name],flush=True)
 if name=='Breakwater':
  for state,src in [('Marked',scar),('Bare',base)]:
   source=src.copy()
   if state=='Marked':source[heart]=original[heart]
   variant=paint(source,m,eye,mouth)
   variant[heart]=source[heart]
   save('maps/'+state+'.png',variant)
  for state,eyes,lips in [('LipSwap',eye,'211a35'),('EyeSwap','137e89',mouth)]:
   variant=paint(base,m,eyes,lips)
   diff=(variant!=result).any(2)
   assert diff.any() and not np.any(diff & (m[:,:,2 if state=='LipSwap' else 1]==0))
   save('maps/'+state+'.png',variant)
  save('maps/Tone.png',paint((base*[.70,.57,.53]).astype('u1'),m,eye,mouth))
(out/'measurements.json').write_text(json.dumps(report,indent=2))
