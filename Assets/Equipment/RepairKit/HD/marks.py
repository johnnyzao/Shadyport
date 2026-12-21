from base import *
P=Path('masks');P.mkdir(exist_ok=True)
def read(n):
 a=cv.imread('repairkit-maps/'+n+'.png',-1)
 return a.astype('f')/(65535 if a.dtype==np.uint16 else 255)
def scalar(a):return a if a.ndim==2 else a[:,:,2]
id=np.rint(scalar(read('material_id'))*255).astype('i')
d,z,x=read('position')[:,:,:3].transpose(2,0,1)
x=x*322-161;z=z*217-50;d=d*174.6-80.6
cur=scalar(read('curvature'));ao=scalar(read('ambient_occlusion'))
edge=cv.imread('vtd/edge_chips.png',0)/255.
atlas={im['name']:unpack(im['bufferView'])[:,:,::-1].copy() for im in doc['images']}
rgb,nrm,orm=[atlas['repairkit'+k].astype('f') for k in ('Color','Normal','RM')]
used=np.zeros(id.shape,bool);height=np.zeros_like(z)
def apply(k,where,X,Y,paths,kind,strength=1):
 a,b=np.where(where);u=X[a,b];v=Y[a,b]
 mask=np.zeros_like(u)
 for w,opacity,pts in paths:
  for (xx,yy),(xx2,yy2) in zip(pts,pts[1:]):
   dx=xx2-xx;dy=yy2-yy;t=np.clip(((u-xx)*dx+(v-yy)*dy)/(dx*dx+dy*dy),0,1)
   dist=(u-xx-t*dx)**2+(v-yy-t*dy)**2
   mask=np.maximum(mask,opacity*np.exp(-dist/(2*w*w)))
 # Distinct sparse strokes independent of procedural grain. Modulate only within each mark.
 if k=='F':mask*=np.where(np.sin(u*2.85+.9)+np.cos(u*1.35)>.6,.13,1.)
 if k in ('A','C'):mask*=np.where(np.sin(u*2.0+v*.45)>.76,.53,1.08)
 if kind=='chip':mask*=np.clip(.77+.21*cur[a,b]+.11*edge[a,b]+.06*ao[a,b],0,1)
 mask=np.clip(mask*dict(A=.88,C=.76,D=1.2,E=1.15,F=.73,I=.70).get(k,1)*strength,0,1)
 out=np.zeros_like(z,dtype='uint8');out[a,b]=np.rint(mask*255).astype('uint8')
 cv.imwrite(str(P/(k+'.png')),out)
 ij=out>0;f=out[ij].astype('f')/255
 print(k,len(f),round(float(f.max()),3));assert f.max()>.05
 used[ij]=True
 target,rough,relief={'chip':([212,207,197],121,.32),'scuff':([160,182,204],133,.18),'nick':([65,51,46],158,.34),'dent':([14,25,48],140,.53)}[kind]
 rgb[ij]+=f[:,None]*(np.array(target)-rgb[ij])
 orm[:,:,1][ij]+=f*(rough-orm[:,:,1][ij])
 if kind=='chip':orm[:,:,2][ij]+=f*(236-orm[:,:,2][ij])
 height[ij]-=relief*f
# Front, in source pixels (projected by the two clasp centres and the lower radius).
U=762+2.748*x;V=535-.086*(U-762)-2.74*z
front=(id==2)&(d>71)
apply('A',front,U,V,[
 (.62,.51,[(1109,358),(1126,360),(1134,361)]),(.58,.42,[(1136,362),(1153,365)]),
 (.55,.44,[(1120,355),(1126,355),(1135,358)]),(.51,.32,[(1137,357),(1147,358),(1156,359)]),
 (.48,.35,[(1127,363),(1138,365),(1147,366)]),(.54,.28,[(1132,360),(1144,359)])],'scuff')
apply('B',front,U,V,[(.58,.22,[(1128,331),(1133,329)]),(.54,.16,[(1139,322),(1145,320)]),(.63,.28,[(1086,342),(1087,342)]),(.55,.21,[(1114,342),(1117,343)]),(.55,.2,[(1096,353),(1097,353)])],'scuff')
apply('C',front,U,V,[(.59,.32,[(936,504),(944,498),(956,486)]),(.57,.48,[(958,484),(964,475),(967,467)]),(.57,.37,[(968,488),(974,477),(983,456)])],'scuff')
lip=front&(z>86)&(z<97)&(d>74.9)
apply('D',lip,x,z,[(.27,.85,[(-153.7,93.1),(-152.4,93)]),(.25,.68,[(-154,93),(-153,93)]),(.26,.9,[(-151,93.1),(-149.7,93)]),(.25,.75,[(-148.4,93),(-144.4,93.1)]),(.24,.91,[(-143.6,93),(-141,93.1)]),(.26,.87,[(-150,90.4),(-147.3,90.5)]),(.27,.55,[(-146.6,90.4),(-143.2,90.4)])],'chip')
apply('E',lip,x,z,[(.27,.65,[(137,93),(138,93)]),(.28,.92,[(139,93.1),(143,93.2)]),(.24,.7,[(144.5,93.2),(146.5,93.1)]),(.29,.64,[(140,90.2),(142,90.1)]),(.23,.72,[(144,90.3),(146,90.4)]),(.27,.63,[(135,87.6),(139,87.6)])],'chip')
shoe=(id==6)&(d>73)
apply('F',shoe,x,z+1.85,[(.28,.8,[(-151,24),(-149.2,24.3)]),(.22,.78,[(-148,24.3),(-144,24.2)]),(.26,.74,[(-143,24.3),(-142,24.4)]),(.24,.64,[(-140,24.3),(-137,24.2)]),(.25,.87,[(-136,24.3),(-132,24.2)]),(.31,.8,[(-131,24),(-128,23.5),(-126,22.4)]),(.33,.86,[(-144,9.85),(-143.9,10.55)])],'chip')
apply('G',shoe,x,z+1.85,[(.28,.48,[(141,24.1),(144,24.1)]),(.26,.45,[(120,7),(119.6,5.6)])],'scuff')
apply('H',(id==2)&(d>63)&(z>110),x,z,[(.41,.84,[(-131,117.8),(-130.65,118.3)])],'dent')
apply('I',(id==8)&(d>83),x,z,[(.37,.85,[(-114,-32.6),(-113.6,-33.5)]),(.34,.55,[(-114.2,-42),(-113.55,-42.4)])],'nick')
dy,dx=np.gradient(height)
N=nrm/127.5-1
N[:,:,0]-=dx;N[:,:,1]+=dy
N/=np.maximum(np.linalg.norm(N,axis=2,keepdims=True),1e-6)
nrm[used]=(N[used]+1)*127.5
replace={}
for im in doc['images']:
 name=im['name'];img={'repairkitColor':rgb,'repairkitNormal':nrm,'repairkitRM':orm}[name]
 arr=np.rint(np.clip(img,0,255)).astype('uint8')
 assert np.array_equal(arr[~used],atlas[name][~used])
 assert np.array_equal(arr[id==5],atlas[name][id==5])
 print(name,np.count_nonzero(np.any(arr!=atlas[name],axis=2)),'changed, 0 outside')
 raw=cv.imencode('.png',arr[:,:,::-1],[cv.IMWRITE_PNG_COMPRESSION,6])[1].tobytes()
 Path(name+'.png').write_bytes(raw);replace[im['bufferView']]=raw
# Preserve every non-image buffer view verbatim.
blocks=[replace[i] if i in replace else data(i) for i in range(len(views))]
binary=bytearray()
for v,block in zip(views,blocks):
 v['byteOffset']=len(binary);v['byteLength']=len(block);binary+=block;binary+=bytes(-len(binary)%4)
doc['buffers'][0]['byteLength']=len(binary)
header=json.dumps(doc,separators=(',',':'),ensure_ascii=False).encode();header+=b' '*(-len(header)%4)
Path('repairkit.glb').write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(header)+len(binary),len(header),b'JSON')+header+struct.pack('<I4s',len(binary),b'BIN\0')+binary)
print('mask',used.sum(),used.mean())
