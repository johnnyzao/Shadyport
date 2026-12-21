"""Build the Lambo FVC panels from the Blender LOD0 export. Units in cm."""
import sys
if '--retired' not in sys.argv: raise SystemExit('Retired: the Lambo is built by Tools/Atelier/CarBody/build.py lambo. This would overwrite it with the old body.')
import numpy as np,struct,json,sys
from pathlib import Path
root=Path('Assets/Vehicles/Lambo')
f=(root/'LamboLOD0.glb').open('rb')
f.seek(12)
j=json.loads(f.read(struct.unpack('<II',f.read(8))[0]))
f.read(8)
base=f.tell()
def buf(i):
 v=j['bufferViews'][i]
 f.seek(base+v.get('byteOffset',0))
 return f.read(v['byteLength'])
def read(i,d):
 a=j['accessors'][i]
 return np.frombuffer(buf(a['bufferView']),{5126:'<f4',5123:'<u2',5125:'<u4'}[a['componentType']]).reshape(-1,d)
m=j['meshes'][0]['primitives'][0]
a=m['attributes']
idx=read(m['indices'],3)
def axes(k):return read(a[k],3)[:,[2,0,1]]*[1,-1,1]
p=axes('POSITION')*470
n=axes('NORMAL')
uv=read(a['TEXCOORD_0'],2)[idx]
assert np.all((uv>=0)&(uv<=1))
# Start each bake from the original maps, never from a previous pass.
material=j['materials'][m['material']]
pbr=material['pbrMetallicRoughness']
for suffix,ref in [('Color.jpg',pbr['baseColorTexture']),('RM.jpg',pbr['metallicRoughnessTexture']),('Normal.png',material['normalTexture'])]:
 image=j['images'][j['textures'][ref['index']]['source']]
 if '--geometry-only' not in sys.argv:
  (root/('T_Lambo_'+suffix)).write_bytes(buf(image['bufferView']))
x,y,z=p[idx].mean(1).T
w=abs(y)
slot=np.full(len(idx),'Shell',dtype='U12')
part=np.zeros(len(idx),int)
pieces=[('Body',(0,0,0))]
for hub,r in [(114,35),(-139,37)]:
 for side in [-1,1]:
  distance=np.hypot(x-hub,z-r)
  mask=(side*y>61)&(distance<r+1.3)
  part[mask]=len(pieces)
  pieces.append(('Roda_'+('D' if hub>0 else 'T')+('E' if side<0 else 'D'),(hub,side*82,r)))
  slot[mask]='rubber'
  rim=mask&(np.hypot(p[idx,0]-hub,p[idx,2]-r).max(1)<r*.82)
  slot[rim]='rim'
part[(x>133)&(x<215)&(w<54-.15*(x-133))&(z>67-.34*(x-133))]=5
pieces.append(('Hood',(133,0,79)))
for side in [-1,1]:
 mask=(part==0)&(side*y>74)&(x>-35-.33*(z-30))&(x<72)&(z>29)&(z<86-.11*x)
 # The mirror remains on the fixed quarter light when the door rises.
 mask&=~((x>40)&(x<70)&(w>87)&(z>74))
 part[mask]=len(pieces)
 pieces.append(('Door'+str(side),(72,side*91,69)))
part[(part==0)&(x<-83)&(x>-196)&(w<52)&(z>85+.16*(x+83))]=8
def finish_atlas():
 """Repaint the trim in body coordinates, across seams in the source atlas."""
 from PIL import Image
 path=root/'T_Lambo_Color.jpg'
 with Image.open(path) as src:
  size=src.width
  color=np.array(src)
 # Rasterise only the selected exterior faces. UVs stay on the original
 # islands, so the two sides can share the same dimensional trim rules.
 selected=((z>84)&(x<-47)&(x>-186)&(w<85))|((x>101)&(x<145)&(z>74)&(w>46))
 selected|=(x<-116)&(x>-202)&(w>73)&(z>72)&(z<98)
 selected|=(x>148)&(x<225)&(z>40)&(w>9)
 selected|=(x<-183)&(z>49)&(z<89)
 selected|=(abs(x)<65)&(w>60)&(z>74)&(z<95)
 selected|=(x<-178)&(z>85)
 selected|=(x>-103)&(x<83)&(w>73)&(z>8)&(z<41)
 selected|=(x<-39)&(x>-106)&(w>71)&(z>39)&(z<84)
 selected|=(x>-89)&(x<108)&(w<78)&(z>12)
 selected&=(part==0)|(part>=5)
 labels=np.zeros((size,size),np.uint8)
 for face,t in zip(p[idx][selected],uv[selected]):
  tri=t*size-.5
  lo=np.maximum(0,np.ceil(tri.min(0)).astype(int))
  hi=np.minimum(size,np.floor(tri.max(0)).astype(int)+1)
  if (hi<=lo).any():continue
  mat=np.vstack([tri.T,[1,1,1]])
  if abs(np.linalg.det(mat))<1.e-6:continue
  i,j=np.mgrid[lo[0]:hi[0],lo[1]:hi[1]].reshape(2,-1)
  bary=np.linalg.inv(mat)@np.vstack([i,j,np.ones(len(i))])
  keep=bary.min(0)>=-1.e-6
  i,j=i[keep],j[keep]
  a,b,h=face.T@bary[:,keep]
  b=abs(b)
  r=-a
  code=np.zeros_like(i,dtype=np.uint8)
  # Roof ends in a single swept joint with the white sail panel.
  roof=(r>54)&(r<92)&(b>28)&(b<64)&(h>107)
  code[roof]=np.where(r[roof]<77-.22*(b[roof]-35),2,1)
  # Engine cover and the recessed side scoop beneath the flying buttress.
  lid=(r>89)&(r<182)&(b<29)&(h>90)&(h<101)
  lid_color=(r<167)&(b<np.interp(r,[89,125,160,167],[27,22,16,11]))
  code[lid]=np.where(lid_color[lid],4,1)
  scoop=(r>82)&(r<188)&(b>49)&(b<81)&(h>89)&(h<111)
  outer=np.interp(r,[82,105,130,165,184],[55,66,78,73,69])
  inside=(b<outer)&(b>np.interp(r,[82,151,171,184],[54,54,59,68]))&(h>91.8)&(r<184)
  code[scoop]=np.where(inside[scoop],3,1)
  recess=(r>94)&(r<155)&(b>46)&(b<61)&(b<outer)&(h>91)&(h<np.interp(r,[88,110,130,155],[110,108,105,98]))
  code[recess]=3
  # Black triangular quarter seal ends on the diagonal of the white post.
  seal=(r>66)&(r<109)&(b>54)&(b<70)&(h>93)&(h<108)
  code[seal]=np.where(r[seal]<72+2.03*(108-h[seal]),3,code[seal])
  # Follow the recessed vent in the hood. Its inboard end is further
  # forward than its outer end. Leave windscreen, A-pillar and mirror
  # untouched and blend the white surround only on the lip itself.
  station=a+.62*(b-56)
  vent=(station>121)&(station<139)&(b>53)&(b<80)&(h>80.8)
  code[vent]=1
  # Remove the spurious Tripo graphic on the right rear wing.
  code[(r>123)&(r<198)&(b>79)&(h>78)&(h<92.5)]=1
  # Leave a plain enamel seat beneath the new optical units and vents.
  code[(a>154)&(a<202)&(b>49)&(b<83)&(h>49)&(h<78)]=1
  code[(a>199)&(a<221)&(b>11)&(b<46)&(h>46)&(h<57)]=1
  # Clean enamel under the separate tail lamp carrier and above its lip.
  code[(r>185)&(b<86)&(h>51)&(h<85)]=1
  # Carry the rear glass seal right under the roof, including the
  # previously light-coloured return on the underside of the roof lip.
  code[(r>73)&(r<84)&(b<28.4)&(h>105)]=2
  code[(r>80)&(r<98)&(b>23)&(b<30)&(h>96)&(h<111)]=3
  # Paint the inner returns all the way to the glass. The source atlas
  # carries black triangular flecks on the vertical sides of the deck.
  rail=(r>83)&(r<184)&(b>=28.8)&(b<53.5)&(h>90)
  lip=np.interp(r,[83,105,125,140,155,184],[109,108,105,102,98,90])
  code[rail&((b<44)|(h>lip))]=1
  code[(r>90)&(r<182)&(b>=27)&(b<30)&(h>90)&(h<111)]=1
  # Clear the baked mounting marks without touching the actual supports.
  code[(r>=177)&(r<215)&(h>85)&(h<94)&(b<82)]=1
  # A single satin finish across the blade, endplates and central stay.
  # The lower wing slopes down to the deck. A constant height cutoff
  # leaves a white stripe underneath both feet and the middle strut.
  deck=np.interp(b,[0,10,28,45,53,59,68,76],[91.3,91.3,91.6,90.5,89.8,89.3,87,85.5])
  deck+=(200-r)*np.interp(b,[0,28,53,76],[.118,.16,.213,.23])
  foot=(r>187)&(r<218)&((b<6)|((r>191)&(b>53.8)&(b<82)))&(h>deck+.72)&(h>89)
  code[foot|((r>186)&(h>98))]=3
  # Keep the enamel above the skirt clean, without the grey rub marks.
  code[(a>-98)&(a<75)&(b>82)&(h>16.5)&(h<27)]=1
  code[(a>-103)&(a<79)&(b>82)&(h>9)&(h<=16.8)]=3
  code[(a>55)&(a<78)&(b>83)&(h>11)&(h<22.8)]=3
  code[(a>-56)&(a<44)&(b>67)&(b<83)&(h>83.1-.098*a)&(h<91)]=3
  # Black recess behind the vanes and an unbroken outer scoop.
  recess=(r>53)&(r<102)&(h>49)&(h<75)&(b>76)&(b<92)
  code[recess&(r>55+.20*abs(h-64))&(r<72)]=3
  code[(r>81)&(r<101)&(h>62)&(h<69)&(b>96)&(h<73-.33*(r-81))]=3
  # A single curved boundary along the outer scoop, including the
  # pointed return below the door. Never colour the adjacent wheel.
  flank=(r>49)&(r<72)&(b>77)&(b<90)&(h>49)&(h<76)
  code[flank]=np.where(((r>55+.20*abs(h-64))&(h<74))[flank],3,1)
  # The lower carbon blade already has a curved edge on the source
  # island. Stop the new paint at the inside face of the inlet.
  code[(a>-33)&(a<70)&(b>80)&(h>26)&(h<38)]=1
  # Remove baked glare and markings from the crown and cabin. Leave the
  # painted exterior of the pillars, mirror housings and bonnet alone.
  cabin=(a>-78)&(a<90)&(b<72)&(h>16)&(h<107)
  code[cabin]=3
  code[cabin&(b<56)&(a>-49)&(a<33)&(h>23)]=5
  code[cabin&(b<13)&(h<76)]=3
  # One continuous return from the moving belt strip to the fixed glass.
  # The cabin mask must end at this line even across overlapping islands.
  post=(r>54)&(r<105)&(b>58)&(b<90)&(h>79)&(h<107.5)
  quarter=(h>89.45+.03*(r-55))&(r<70+1.28*(108-h))&(b<71.5+.13*(r-55))
  post&=(b>67)|(r<89)
  code[post]=np.where(quarter[post],3,1)
  # Keep the recessed intake, not the thin outer edge of the flying buttress.
  code[post&(r>91)&(b<outer)&(b>54)&(h>93)&(r>105-.55*(h-93))]=3
  code[(r>31)&(r<38)&(b>82)&(h>26)&(h<33)]=1
  code[(r>61)&(r<75)&(b>80)&(h>70)&(h<74-.14*(r-61))]=3
  code[(a>-74)&(a<41)&(b<58)&(h>108)]=2
  labels[j,i]=code
 # Expand across the padded texels to avoid a thin edge at the next mip.
 import cv2
 distance,nearest=cv2.distanceTransformWithLabels((labels==0).astype('uint8'),cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL)
 ids=np.r_[np.uint8(0),labels[labels!=0]]
 labels=np.where(distance<3.2,ids[nearest],0)
 palette=np.array([[0,0,0],[229,231,233],[24,32,55],[20,25,32],[67,78,88],[43,51,60]],np.uint8)
 mask=labels!=0
 color[mask]=palette[labels[mask]]
 Image.fromarray(color).save(path,quality=98,subsampling=0)
 for suffix,fill in [('Normal.png',[128,128,255]),('RM.jpg',[255,100,12])]:
  path=root/('T_Lambo_'+suffix)
  with Image.open(path) as src: pixels=np.array(src.convert('RGB'))
  pixels[mask]=fill
  if suffix=='RM.jpg':
   pixels[labels==2]=[255,119,10]
   pixels[labels==5]=[255,175,0]
  Image.fromarray(pixels).save(path,quality=98,subsampling=0)
if '--geometry-only' not in sys.argv:finish_atlas()
# Every geometric edge must have two incident faces, including UV cuts.
_,indices=np.unique(p,axis=0,return_inverse=True)
edges=indices.ravel()[idx[:,[0,1,1,2,2,0]]].reshape(-1,2)
_,counts=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
assert np.all(counts==2), 'Open or nonmanifold edges in LOD0'
def transfer_normals(points,faces,guide):
 """Recover smooth panel shading from the dense source, respecting creases."""
 from scipy.spatial import cKDTree
 with (root/'Original.glb').open('rb') as source:
  source.seek(12)
  doc=json.loads(source.read(struct.unpack('<II',source.read(8))[0]))
  source.read(8)
  start=source.tell()
  def attribute(name):
   index=doc['meshes'][0]['primitives'][0]['attributes'][name]
   acc=doc['accessors'][index]
   view=doc['bufferViews'][acc['bufferView']]
   source.seek(start+view.get('byteOffset',0))
   return np.frombuffer(source.read(view['byteLength']),'<f4').reshape(-1,3)[:,[2,0,1]]*[1,-1,1]
  pos=attribute('POSITION')*470
  fine=attribute('NORMAL')
 tree=cKDTree(pos)
 def unit(v):
  return v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1.e-10)
 # Mirroring glTF into Unreal changes the winding.
 a,b,c=points[faces].transpose(1,0,2)
 face=unit(np.cross(c-a,b-a))
 avg=guide[faces].sum(axis=1)
 face[(face*avg).sum(1)<0]*=-1
 corners=np.zeros((len(faces),3,3))
 # Only use samples facing this triangle. Near a crease the inward
 # probe chooses the correct side, without moving the seam itself.
 for start in range(0,len(faces),2048):
  sl=slice(start,start+2048)
  v=points[faces[sl]]
  inward=v.mean(1,keepdims=True)-v
  probe=v+unit(inward)*np.minimum(.6,np.linalg.norm(inward,axis=2,keepdims=True)*.16)
  dist,ids=tree.query(probe,k=48,workers=3)
  ns=fine[ids]
  align=(ns*face[sl,None,None,:]).sum(3)
  # Average the dominant normal cluster, not both sides of a pressed edge.
  w=np.maximum(0,(align-.45)/.55)**2*np.exp(-dist**2/2.)
  center=unit((ns*w[:,:,:,None]).sum(2))
  similarity=(ns*center[:,:,None]).sum(3)
  w*=np.clip((similarity-.82)/.16,.01,1.)**2
  result=unit((ns*w[:,:,:,None]).sum(2))
  fallback=w.sum(2)<.01
  result[fallback]=guide[faces[sl]][fallback]
  corners[sl]=result
 return corners
tris=np.concatenate([p[idx],transfer_normals(p,idx,n),uv],axis=2)
# The centre tab of the original mirror mount protrudes through the new
# windscreen. Seat it just inside the glass, preserving its roof attachment.
tx,ty,tz=tris[:,:,:3].transpose(2,0,1)
tab=(tx>34)&(tx<56)&(abs(ty)<10)&(tz>103)
v=(tx[tab]-34)/84
glass=110.8-27.3*v+1.2*v*(1-v)
tz[tab]=np.minimum(tz[tab],glass-.8)
# Fair the engine cover to a shallow crown. Blend into the existing rim
# on all four sides so the lid can still move on the original pivot.
rearward=-tx
weight=np.clip((rearward-89)/10,0,1)*np.clip((179-rearward)/10,0,1)
weight*=np.clip((25-abs(ty))/6,0,1)*np.clip((tz-89)/4,0,1)*np.clip((102-tz)/4,0,1)
crown=96.8-.00087*(rearward-111)**2-.0014*ty**2
tz+=weight*(crown-tz)
target=np.stack([-.00174*(rearward-111),.0028*ty,np.ones_like(ty)],axis=2)
blend=weight
tris[:,:,3:6]+=blend[:,:,None]*(target-tris[:,:,3:6])
tris[:,:,3:6]/=np.maximum(np.linalg.norm(tris[:,:,3:6],axis=2,keepdims=True),1.e-9)
# Fair the raised shoulders of the boot into the trailing crease. Shared
# vertices receive the same adjustment on either side of the panel cut.
fade=np.clip((19-abs(rearward-181))/10,0,1)*np.clip((52-abs(ty))/10,0,1)
fade*=np.clip((tz-89)/3,0,1)*np.clip((100-tz)/3,0,1)
deck=94.4-.17*(rearward-181)-.00012*ty**2
tz+=fade*(deck-tz)
normal=np.stack([np.full_like(tx,-.17),.00024*ty,np.ones_like(tx)],axis=2)
tris[:,:,3:6]+=fade[:,:,None]*np.clip(tris[:,:,5:6]*2,0,1)*(normal-tris[:,:,3:6])
# Recess the central roof return under the rear weatherstrip. Give the
# lip a continuous overlap on both sides, even at grazing camera angles.
roof=np.clip((11-abs(tx+75))/5,0,1)*np.clip((32-abs(ty))/7,0,1)
tz-=.82*roof*np.clip((tz-111)/3,0,1)
# Fused arch edges can project beyond the rolling circle after separation.
# Clamp only tyre vertices to avoid a once-per-turn dip below the ground.
for i,(_,origin) in enumerate(pieces[1:5],1):
 mask=part==i
 local=tris[mask,:,:3]-origin
 scale=np.minimum(1,origin[2]/np.maximum(.001,np.hypot(local[:,:,0],local[:,:,2])))
 local[:,:,0]*=scale
 local[:,:,2]*=scale
 # The sidewall follows the axle, not the uneven Tripo brake and spoke detail.
 radius=np.hypot(local[:,:,0],local[:,:,2])
 axis=np.zeros_like(local)
 axis[:,:,1]=np.sign(origin[1])
 radial=local.copy()
 radial[:,:,1]=0
 radial/=np.maximum(radius[:,:,None],.01)
 ratio=radius/origin[2]
 fraction=np.clip((ratio-.88)/.11,0.,1.)[:,:,None]
 wall=(1-fraction)*axis+fraction*radial
 normals=tris[mask,:,3:6]
 weight=np.clip((ratio-.81)/.06,0.,1.)*np.clip((abs(local[:,:,1]+origin[1])-abs(origin[1])-3)/6,0.,1.)
 weight*=np.clip((normals*wall).sum(2)*2,0.,1.)
 normals+=.85*weight[:,:,None]*(wall-normals)
 tris[mask,:,3:6]=normals/np.maximum(np.linalg.norm(normals,axis=2,keepdims=True),.001)
 tris[mask,:,:3]=local+origin
 assert abs(np.hypot(local[:,:,0],local[:,:,2]).max()-origin[2])<.001
def finish_panels():
 """Clean solid panels without moving the UV boundaries of the optics."""
 from scipy.spatial import cKDTree
 # Blank the duplicate number plate below the rear bumper. The remaining
 # colour transitions are sampled per pixel by M_Lambo.
 duplicate=(part==0)&(x<-207)&(w<26)&(z<46)&(z>29)
 # The source has light unpainted faces behind the spokes. Keep the red
 # calipers and dark alloys independent from the white body shader.
 from PIL import Image
 with Image.open(root/'T_Lambo_Color.jpg') as image:
  rgb=np.asarray(image.convert('RGB'))
  samples=.55*uv.mean(1,keepdims=True)+.45*uv
  u,v=np.minimum((samples*image.size).astype(int),np.array(image.size)-1).transpose(2,0,1)
  bright=np.median(rgb[v,u].min(2),axis=1)>102
 backing=(slot=='rim')&bright
 slot[duplicate|backing]='onyx'
 tris[duplicate|backing,:,6:]=-1
 # Bilateral filtering across coincident UV islands. Fit only the dominant
 # tangent plane within a panel, leaving silhouette and shut lines in place.
 mask=slot=='Shell'
 coords=tris[mask,:,:3].reshape(-1,3)
 normals=tris[mask,:,3:6].reshape(-1,3)
 tree=cKDTree(coords)
 result=np.empty_like(normals)
 for start in range(0,len(coords),2048):
  sl=slice(start,start+2048)
  dist,ids=tree.query(coords[sl],k=96,workers=3)
  guide=normals[sl,None,:]
  align=(normals[ids]*guide).sum(2)
  height=((coords[ids]-coords[sl,None,:])*guide).sum(2)
  weight=np.exp(-dist**2/90-height**2/3)*np.clip((align-.82)/.15,0,1)**2
  avg=(weight[:,:,None]*normals[ids]).sum(1)
  result[sl]=avg/np.maximum(np.linalg.norm(avg,axis=1,keepdims=True),1.e-9)
 tris[mask,:,3:6]=result.reshape(-1,3,3)
finish_panels()
# Remove teeth left by the fused Tripo wheel/body boundary. Only move
# fixed sheet metal, keeping the wheel mesh and its steering pivot intact.
for hub,r in [(114,35),(-139,37)]:
 distance=np.hypot(tx-hub,tz-r)
 fixed=((slot=='Shell')&(part==0))[:,None]&(abs(ty)>60)&(tz>9)
 scale=np.where(fixed,np.maximum(1,(r+2.7)/np.maximum(distance,1)),1)
 tx[:]=hub+(tx-hub)*scale
 tz[:]=r+(tz-r)*scale
# FVC2 selects the paint atlas for any section with positive UVs.
# The tread and sidewalls use the fleet rubber material at every angle.
tris[slot=='rubber',:,6:]=-1
# Shape the highlight as one crown. The analytic gradient is shared
# across UV islands and fades out before the gutters and glass seals.
crown=119.68-.00174*(tx+26)**2-.00051*ty**2-.000000235*ty**4
weight=np.clip((tx+77)/10,0,1)*np.clip((41-tx)/9,0,1)*np.clip((57-abs(ty))/10,0,1)
# The inner headliner reaches crown - 1.76 cm. Keep the two skins
# distinct, including their opposite normals, across shared UV seams.
weight*=np.clip((tz-crown+1.65)/.65,0,1)
weight=weight*weight*(3-2*weight)
tz+=weight*(crown-tz)
slope=np.stack([.00348*(tx+26),.00102*ty+.00000094*ty**3,np.ones_like(tx)],axis=2)
slope/=np.linalg.norm(slope,axis=2,keepdims=True)
blend=weight
tris[:,:,3:6]+=blend[:,:,None]*(slope-tris[:,:,3:6])
# Clip in the rest pose, before subtraction of the hinge transforms.
# Half-spaces are in cm. The last plane on each door wraps below the
# fixed mirror bracket. The boot extends below the spoiler supports.
def cut_panels():
 source=tris[slot=='Shell']
 result={}
 outlines={}
 for k in (5,6,7,8,9,10,12,11):
  side=-1 if k in (6,9) else 1
  if k==5:
   planes=[(1,0,0,-133),(-1,0,0,201),(-.15,1,0,73.95),(-.15,-1,0,73.95),(.34,0,1,-112.22)]
  elif k==8:
   planes=[(-1,0,0,-84),(1,0,0,155),(0,1,0,50),(0,-1,0,50),(0,0,1,-84.4)]
  elif k==12:
   # Leave both flying buttresses on the body. The deck flares behind
   # the intake, picking up the feet of the wing and the trailing lip.
   planes=[(-1,0,0,-155),(1,0,0,222.5),(-.2,1,0,19),(-.2,-1,0,19),(0,0,1,-83.5),(1,.44,0,239.22),(1,-.44,0,239.22)]
  elif k==11:
   # The second convex cell collects both overhangs and the endplates
   # above the gap between the spoiler and the rear bumper.
   planes=[(-1,0,0,-187),(0,0,1,-92.1)]
  elif k in (6,7):
   # Main door reaches the glass rebate. Split the section under the
   # stationary quarter light separately to preserve its concave corner.
   planes=[(1,0,.33,25.1),(-1,0,0,43),(0,0,1,-29),(-.088,0,-1,85.3),
           (0,side,0,-58.5)]
  else:
   planes=[(1,0,0,-43),(-1,0,0,72),(0,0,1,-29),(0,0,-1,73.5),(0,side,0,-58.5)]
  planes=np.array(planes,float)
  signed=source[:,:,:3]@planes[:,:3].T+planes[:,3]
  inside=signed.min(axis=(1,2))>=-1.e-7
  outside=(signed.max(axis=1).min(axis=1)<1.e-7)&~inside
  if k in (6,7):
   # Faces wholly below the bracket need no internal split between
   # the two convex regions of the same moving door.
   low=(source[:,:,2].max(1)<73.5)&(source[:,:,0].min(1)<43)
   common=low&(source[:,:,0].max(1)<=72)&(signed[:,:,[0,2,4]].min((1,2))>=0)
   inside|=common
   outside&=~inside
  moving=[]
  fixed=[]
  edges=[]
  def fan(poly,target):
   for j in range(1,len(poly)-1):
    target.append([poly[0],poly[j],poly[j+1]])
  def area(faces):
   ab=faces[:,1]-faces[:,0]
   ac=faces[:,2]-faces[:,0]
   return abs(ab[:,6]*ac[:,7]-ac[:,6]*ab[:,7]).sum()
  max_error=0.
  for face in source[~inside&~outside]:
   poly=list(face)
   remainder=[]
   for plane in planes:
    distances=[v[:3]@plane[:3]+plane[3] for v in poly]
    keep=[]
    reject=[]
    for j,end in enumerate(poly):
     start=poly[j-1]
     a,b=distances[j-1],distances[j]
     if a*b<0:
      t=a/(a-b)
      split=start+t*(end-start)
      keep.append(split)
      reject.append(split)
     if b>=0:keep.append(end)
     if b<=0:reject.append(end)
    fan(reject,remainder)
    poly=keep
    if len(poly)<3:break
   if len(poly)<3:
    fixed.append(face)
    continue
   children=[]
   fan(poly,children)
   moving.extend(children)
   fixed.extend(remainder)
   # Check coverage while the parent is still known, since mirrored
   # and overlapping atlas islands cannot be distinguished by UV alone.
   fragments=np.array(children+remainder)
   expected=area(face[None])
   assert abs(area(fragments)-expected)<1.e-12
   error=abs(area(fragments.astype('<f4').astype(float))-expected)
   max_error=max(max_error,error)
   assert error<2.e-8

   for j,end in enumerate(poly):
    start=poly[j-1]
    d=np.array([start[:3],end[:3]])@planes[:,:3].T+planes[:,3]
    shared=np.flatnonzero(abs(d).max(0)<1.e-6)
    if not len(shared):continue
    a,b=start[:3],end[:3]
    mid=(a+b)*.5
    if np.linalg.norm(a-b)<.001:continue
    # The inner liner and underside never receive an exterior seam.
    if k==11 or (k==12 and mid[0]<-187 and mid[2]>92.1):continue
    if (k==8 and shared[0]==1) or (k==12 and shared[0]==0):continue
    if k==12 and shared[0]==4:
     edges.append((a,b,4))
     continue
    if k in (5,8,12):
     if shared[0]==4 or mid[2]<(70 if k!=5 else 46):continue
    elif shared[0]==4 or abs(mid[1])<76:continue
    if k in (6,7) and shared[0]==1:
     # Stop precisely on the horizontal segment under the fixed mirror.
     if max(a[2],b[2])<=73.5:continue
     if min(a[2],b[2])<73.5:
      joint=a+(b-a)*((73.5-a[2])/(b[2]-a[2]))
      if a[2]<73.5:a=joint
      else:b=joint
    if k in (9,10) and shared[0]==0:continue
    edges.append((a,b,int(shared[0])))
  result[k]=np.concatenate([source[inside],np.asarray(moving)],axis=0)
  source=np.concatenate([source[outside],np.asarray(fixed)],axis=0)
  outlines[k]=edges
  print('Clipped',k,len(moving),len(fixed),'edges',len(edges),'max UV error',max_error)
 for k in (6,7):
  result[k]=np.concatenate([result[k],result.pop(k+3)])
  outlines[k].extend(outlines.pop(k+3))
 result[8]=np.concatenate([result[8],result.pop(12),result.pop(11)])
 outlines[8].extend(outlines.pop(12))
 result[0]=source
 assert not ((source[:,:,0].mean(1)<-187)&(source[:,:,2].mean(1)>92.1)).any()
 for panel in result.values():
  normal=panel[:,:,3:6]
  normal/=np.maximum(1.e-9,np.linalg.norm(normal,axis=2,keepdims=True))
 return result,outlines
panels,outlines=cut_panels()
def geometry(i):
 sections={s:tris[(part==i)&(slot==s)] for s in np.unique(slot[part==i]) if s!='Shell'}
 if i in panels:sections['Shell']=panels[i]
 return sections
def quad(a,b,c,d):
 t=np.array([[a,b,c],[a,c,d],[c,b,a],[d,c,a]],float)
 v=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
 return np.concatenate([t,np.repeat((v/np.linalg.norm(v,axis=1)[:,None])[:,None,:],3,1),np.full((4,3,2),-1.)],2)
def skin(a,b,c,d,inside):
 """Unreal front faces wind clockwise. A closed volume needs no backfaces."""
 faces=quad(a,b,c,d)[:2].copy()
 inward=inside-faces[:,:,:3].mean(1)
 flip=(faces[:,0,3:6]*inward).sum(1)<0
 faces[flip]=faces[flip,::-1]
 faces[~flip,:,3:6]*=-1
 return faces
def bridge(rings,out):
 rings=np.asarray(rings)
 centers=rings.mean(axis=1)
 for end,near in [(0,1),(-1,-2)]:
  out.append(skin(*rings[end],centers[near]))
 for i,(a,b) in enumerate(zip(rings,rings[1:])):
  center=(centers[i]+centers[i+1])*.5
  out.extend(skin(a[j-1],a[j],b[j],b[j-1],center) for j in range(4))
def box(x,y,z,l,b,h):
 corners=np.array([[x+i*l/2,y+k*b/2,z+j*h/2] for i in [-1,1] for k in [-1,1] for j in [-1,1]])
 return np.vstack([skin(*corners[q],np.array([x,y,z])) for q in [[0,1,3,2],[4,5,7,6],[0,2,6,4],[1,3,7,5],[0,1,5,4],[2,3,7,6]]])
def reduce_lines(edges):
 """Collapse collinear trim samples within 0.8 mm of the exact cut.
 Panel faces and UVs remain untouched. Preserve every plane junction."""
 from collections import defaultdict
 graph=defaultdict(list)
 def key(p):return tuple(p.round(5))
 for j,(a,b,plane) in enumerate(edges):
  graph[(plane,key(a))].append(j)
  graph[(plane,key(b))].append(j)
 seen=set()
 def simplify(points):
  a,b=points[0],points[-1]
  v=b-a
  u=np.clip((points-a)@v/max(v@v,1.e-10),0,1)
  error=np.linalg.norm(points-a-u[:,None]*v,axis=1)
  m=error.argmax()
  if error[m]<=.08 or m in (0,len(points)-1):
   return [(a,b,0)]
  return simplify(points[:m+1])+simplify(points[m:])
 result=[]
 for (plane,start),neighbors in sorted(graph.items(),key=lambda entry:len(entry[1])):
  for index in neighbors:
   if index in seen:continue
   path=[]
   point=start
   while index not in seen:
    seen.add(index)
    a,b,_=edges[index]
    if key(a)!=point:a,b=b,a
    if not path:path.append(a)
    path.append(b)
    point=key(b)
    others=graph[plane,point]
    if len(others)!=2:break
    index=others[1] if others[0]==index else others[0]
   result.extend(simplify(np.array(path)))
 return result
def border(edges,axis,width,lift):
 # Use the actual intersection segments on the moving piece. Shared
 # endpoints get one common mitre, including at the corners of a panel.
 from collections import defaultdict
 directions=defaultdict(list)
 strips=[]
 def key(v):return tuple(v.round(5))
 axis=np.asarray(axis,float)
 for a,b,_ in edges:
  across=np.cross(axis,b-a)
  length=np.linalg.norm(across)
  if length<1.e-5:continue
  across/=length
  directions[key(a)].append(across)
  directions[key(b)].append(across)
  strips.append((a,b,across))
 def pair(v,across):
  dirs=np.array(directions[key(v)])
  dirs[(dirs@across)<0]*=-1
  offset=dirs.mean(0)
  offset*=width*.5/max(.56,offset@across)
  return v+lift*axis-offset,v+lift*axis+offset
 result=[]
 for a,b,across in strips:
  left,right=pair(a,across)
  end,start=pair(b,across)
  result.append(skin(left,right,start,end,(a+b)*.5-axis))
 return np.vstack(result)
def lining(i,edges):
 # Connect the cut perimeter to an inset backing. The inner end of each
 # return sits on a common plane, so no paper edge shows when raised.
 sides=[]
 if i in (6,7):
  sign=-1 if i==6 else 1
  center=np.array([5,sign*70,55])
  def back(p):return np.array([p[0],sign*58.2,p[2]])
  # Backing, padded insert and pull. The original lining is cut with
  # the door; the replacement surface covers its uneven inner finish.
  profile=[(-34.67,29),(72,29),(72,73.5),(43,73.5),(43,81.52),(-54.68,90.11)]
  pts=[np.array([a,sign*58.2,h]) for a,h in profile]
  for j in range(1,len(pts)-1):
   a,b,c=pts[0],pts[j],pts[j+1]
   sides.append(skin(a,b,c,(a+c)*.5+(b-a)*.001,center)[:1])
  sides.extend([box(1,sign*57.5,53,64,3,4),box(26,sign*56.5,64,16,2,2)])
 else:
  if i==5:
   center=np.array([165,0,66])
   def back(p):return np.array([p[0],p[1],74.4-.34*(p[0]-133)])
   bounds=[(133,-54),(133,54),(201,43.8),(201,-43.8)]
  else:
   center=np.array([-133,0,98])
   def back(p):return np.array([p[0]+.09*max(0,-p[0]-155),p[1],87+.043*(p[0]+84)])
   bounds=[(-84,-50),(-84,50),(-155,50),(-155,-50)]
   tip=(239.22-.44*19)/1.088
   extent=.2*tip+19
   tail=[(-155,-50),(-155,50),(-tip,extent),(-tip,-extent)]
   sides.append(skin(*[back(a) for a in [(-tip,-extent),(-tip,extent),(-222.5,38),(-222.5,-38)]],center))
   sides.append(skin(*[back(a) for a in tail],center))
  sides.append(skin(*[back(a) for a in bounds],center))
 for a,b,_ in edges:
  if np.linalg.norm(np.cross(a-b,a-back(a)))<.001:continue
  if i in (6,7) and max(abs(a[1]),abs(b[1]))<75:continue
  sides.append(skin(a,b,back(b),back(a),center))
 return np.vstack(sides)
def panel_geometry(i):
 sections=geometry(i)
 if i in outlines:
  axis=(0,0,1) if i in (5,8) else (0,-1 if i==6 else 1,0)
  edges=reduce_lines(outlines[i])
  sections['onyx']=np.vstack([border(edges,axis,.88 if i in (5,8) else .62,.27 if i in (5,8) else .18),lining(i,edges)])
 return sections
body=[(name,origin,panel_geometry(i)) for i,(name,origin) in enumerate(pieces)]
def arch_liners():
 # Continuous inner return, rounded lip and inset outer edge. Widths
 # follow cross sections sampled on both sides of the original fenders.
 strips=[]
 stations=[-30,-20,-10,0,10,25,50,90,130,150,170,180,190,200,210]
 for hub,r,widths in [
     (114,35,[94,95,93,94,94,93.5,94.4,94.6,94.3,93.6,92.4,91.7,91.6,96.8,97]),
     (-139,37,[90,93,94.4,95.6,96.6,98,99.4,99.6,99.5,99,98.4,98.7,98.3,97.8,98])]:
  for side in (-1,1):
   rings=[]
   for angle in np.linspace(-29 if hub>0 else -24,215,31):
    a=np.deg2rad(angle)
    radial=np.array([np.sign(hub)*np.cos(a),0,np.sin(a)])
    width=np.interp(angle,stations,widths)
    base=np.array([hub,0,r])
    rings.append([base+radial*(r+dr)+[0,side*b,0] for dr,b in
                  [(1.85,56),(1.75,width-.85),(2.25,width+.12),(4.1,width-2.4)]])
   for left,right in zip(rings,rings[1:]):
    middle=(left[0]+right[0])*.5
    inward=middle-base-[0,side*56,0]
    inside=middle+[0,side*22,0]+.04*inward
    for k in range(3):
     strips.append(skin(left[k],right[k],right[k+1],left[k+1],inside))
   # Close the bottom of the return against the sill. The top of the
   # wheel well stays behind the swept outer face of the steering tyre.
   # Only the inboard end meets a sill. Leave the opposite return
   # tucked into its bumper so it cannot protrude below the valance.
   lip=rings[-1][1]
   dx=np.sign(lip[0]-hub)
   edge=min(abs(lip[1]),95)
   bridge([[(x,side*61,12),(x,side*edge,12),(x,side*edge,17),(x,side*61,17)]
           for x in (lip[0]+dx*2,lip[0]+dx*10)],strips)
 return np.vstack(strips)
body[0][2]['Bay15181C']=arch_liners()
def quarter_bead():
 # Cut the glass baseline through the actual shoulder faces. A narrow
 # separate bead spans the cut, retaining the underlying shell topology.
 mesh=body[0][2]['Shell'][:,:,:3]
 signed=np.minimum(mesh[:,:,2]-89.45+.03*(mesh[:,:,0]+55),
                   71.5-.13*(mesh[:,:,0]+55)-abs(mesh[:,:,1]))
 edges=[]
 for face,d in zip(mesh[(signed.min(1)<0)&(signed.max(1)>=0)],
                   signed[(signed.min(1)<0)&(signed.max(1)>=0)]):
  pts=[]
  for j in range(3):
   if (d[j-1]<0)!=(d[j]<0):
    pts.append(face[j-1]+(face[j]-face[j-1])*d[j-1]/(d[j-1]-d[j]))
  a,b=sorted(pts,key=lambda v:v[0])
  if b[0]<=-91.6 or a[0]>=-54.9 or abs(a[1]+b[1])<134 or b[0]-a[0]<.0001:continue
  lo,hi=np.clip((np.array([-91.6,-54.9])-a[0])/(b[0]-a[0]),0,1)
  edges.append((a+lo*(b-a),a+hi*(b-a),0))
 return np.vstack([border([e for e in edges if e[0][1]*s>0],(0,.35*s,.94),1.25,.18) for s in [-1,1]])
body[0][2]['Bay151B21']=quarter_bead()
def fascia(key,profile,depth):
 """Loft solid bumper sections between paired stations (width, x, z)."""
 sections=body[0][2]
 panels=[]
 for side in [-1,1]:
  rings=[]
  for width,top,high,bottom,low in profile:
   rings.append([(top,side*width,high),(bottom,side*width,low),
                 (bottom+depth,side*width,low),(top+depth,side*width,high)])
  bridge(rings,panels)
 if key in sections:panels.append(sections[key])
 sections[key]=np.vstack(panels)
# Recessed front ducts, a solid lower lip along both outer shoulders.
fascia('Bay10151C',[(26,218,36,221,28),(44,213,37,218,24),
                     (69,197,40,204,23),(76,190,35,196,24),(79,186,30,190,27)],-5)
fascia('onyx',[(0,235,18,234,14),(33,229,18,228,14),(65,217,18,216,14),
               (79,201,18,201,14),(89,176,18,175,14)],-8)
# Full-width rear lamp carrier, inset red lenses and stepped bumper shelf.
fascia('Bay141A23',[(0,-229,82,-226,71),(28,-228,82,-226,70),(33,-227,82,-226,68),
                     (45,-225,82,-225,67),(68,-216,82,-216,67),(80,-210,77,-210,70)],6)
fascia('ruby',[(36,-228.3,78,-228.3,76),(52,-225.3,80,-225.3,73),
               (69,-218.3,80,-218.3,73),(78,-213.3,77,-213.3,74)],6)
fascia('onyx',[(0,-232,47,-230,35),(44,-229,47,-225,35),
               (54,-227,43,-222,32),(60,-224,39,-219,29)],12)
# Bridge the return between the diffuser and the outer corners.
fascia('onyx',[(54,-221,43,-216,29),(72,-211,42,-207,28),(82,-206,43,-202,32)],10)
def plates():
 # World +Y is the driver's right. Reverse the baseline at the front.
 black=[body[0][2]['onyx']]
 white=[]
 for direction,x0,z0 in [(1,228,30.5),(-1,-225,63)]:
  black.append(box(x0-direction*4,0,z0,8,47,14))
  white.append(box(x0+direction*.2,0,z0,.5,45.8,12.8))
  def stroke(left,bottom,right,top):
   y0,y1=-direction*left,-direction*right
   a=x0+direction*.55
   black.append(quad((a,y0,z0+bottom),(a,y1,z0+bottom),(a,y1,z0+top),(a,y0,z0+top)))
  for center in [-16,-8,8,16]:
   stroke(center-2.8,3.2,center+2.8,4.6)
   if center==-16:
    stroke(center-2.8,-4.6,center+2.8,-3.2)
    for edge in [center-2.1,center+2.1]:
     stroke(edge-.7,-3.2,edge+.7,3.2)
   else:
    a=x0+direction*.55
    black.append(quad(*[(a,-direction*(center+y),z0+z)
                         for y,z in [(1.2,3.2),(2.8,3.2),(-.7,-4.6),(-2.3,-4.6)]]))
  stroke(-2.2,-.7,2.2,.7)
 body[0][2]['onyx']=np.vstack(black)
 body[0][2]['BayD8DFE4']=np.vstack(white)
plates()
# The original nose shield was baked into the shared map. Follow the
# measured slope with a small inset face and a contrasting perimeter.
def nose_shield(scale,lift):
 outline=[(-2.6,-2.9),(-2.6,2.9),(.6,2.5),(3.3,0),(.6,-2.5)]
 def point(x,y):
  return np.array([207+x*scale,y*scale,57.7-.58*x*scale+lift])
 centre=point(0,0)
 ring=[point(x,y) for x,y in outline]
 faces=[]
 for i,v in enumerate(ring):
  t=quad(centre,ring[i-1],v,centre+v-ring[i-1])[0]
  if t[0,5]>0:t=t[::-1]
  else:t[:,3:6]*=-1
  faces.append(t)
 return np.array(faces)
body[0][2]['BayBEA064']=nose_shield(1,.63)
body[0][2]['Bay181C24']=nose_shield(.78,.74)
# Gasket and cap at the root of each mirror. Loft rounded rings over the
# irregular support, overlapping the shell at the root and the housing above.
boots=[]
for side in [-1,1]:
 rings=[]
 for cx,cy,cz,rx,ry in [(55,84,74,7.8,5.5),(55,85,77,8.2,5.7),
                        (55,87,79,6.8,4.7),(56,92,86,5.7,3.8)]:
  rings.append([(cx+rx*np.cos(t),side*(cy+ry*np.sin(t)),cz-.5*ry*np.sin(t))
                for t in np.arange(16)*np.pi/8])
 for a,b in zip(rings,rings[1:]):
  boots.extend(quad(a[i-1],a[i],b[i],b[i-1]) for i in range(len(a)))
# Fit a solid trapezoidal grille over each measured recess. The low
# bevel intersects the white shell, with a graphite face above the lip.
grilles=[]
for side in [-1,1]:
 rings=[]
 for width,inner,outer,height in [(54.5,125.5,135.2,84.2),(63,120.4,128.8,84.9),
                                  (72,114.6,121.5,85.0),(78,111,116.8,84.4)]:
  rings.append([(inner,side*width,height),(outer,side*width,height-.25),
                (outer+.65,side*width,80.5),(inner-.55,side*width,80.5)])
 bridge(rings,grilles)
 # Lower seal of the fixed quarter light, tucked beneath the mirror
 # root and A-pillar. The inboard edge intersects the window plane.
 rings=[]
 for x0,width,height in [(43,79.8,80.9),(49,80,80.5),(56,80.2,79.8),(65,81.8,80.7),(76,82.2,82),
                         (85,81.6,83.5),(95,81.2,84.5),(102,78.9,84.4)]:
  rings.append([(x0,side*(width-5),height+.65),(x0,side*width,height),
                (x0,side*(width+.65),height-4.1),(x0,side*(width-5),height-4.1)])
 bridge(rings,boots)
# The headlight rim follows the crease above the wheel arch. The lens
# and the branched light guides are sampled on the same ruled surface.
lenses=[]
guides=[]
fins=[]
wing_caps=[]
stations=np.array([(160,78,79.8,71.9,71.5),(169,70,78,70.2,67.1),
                   (179,61,75.2,67.2,62.6),(187,53,71,64,59.7),
                   (193,53,65,61,57.5),(197,62,63,56.9,56.6)])
for side in [-1,1]:
 def lens(x0,v,lift=0):
  lo,hi,zi,zo=[np.interp(x0,stations[:,0],col) for col in stations.T[1:]]
  return (x0,side*(lo+v*(hi-lo)),zi+v*(zo-zi)+lift)
 for dest,start,end,inset,z0,z1 in [(boots,160,197,0,.4,-4.5),(lenses,161.5,196,.075,.76,.1)]:
  spans=[start,169,179,187,193,end]
  bridge([[lens(a,inset,z0),lens(a,1-inset,z0),lens(a,1-inset,z1),lens(a,inset,z1)]
          for a in spans],dest)
 # Carry each leg above both triangles of the ruled lens. The arms
 # reach inside the central strip rather than ending on its edge.
 for path in [[(168,.53,.09),(169,.53,.09),(179,.51,.054),(187,.48,.05),(192,.48,.07)],
              [(179,.22,.062),(183,.36,.055),(187,.48,.048)],
              [(179,.79,.062),(183,.65,.055),(187,.48,.048)]]:
  bridge([[lens(a,v-b,1.63),lens(a,v+b,1.63),lens(a,v+b,.48),lens(a,v-b,.48)]
          for a,v,b in path],guides)
 # Nose slots below the hood. One continuous frame per side replaces
 # the low-resolution painted outline.
 bridge([[(x0,side*b,h),(x0+5,side*b,h-2.6),(x0+5,side*b,h-6),(x0,side*b,h-6)]
         for b,x0,h in [(15,212.4,54.3),(28,209,54.7),(41,204.5,55.7)]],boots)
 # Bridge the rear roof joint with a continuous seal laid over the
 # change in curvature, tapering into the edge of the quarter window.
 rings=[]
 for b,x0,h in [(0,-79,115.6),(25,-79,115.2),(30,-78,115.5),(42,-75.5,115),
                (49,-74,114.3),(54,-73,112.8),(57,-72,111.4),(60,-71.5,109.5),(62,-71,107.3)]:
  # Cover the full width of the stepped return under the rear glass.
  edge=3.25 if b<=25 else 1.6
  step=7.1 if b<=25 else (4.1 if b==30 else 1.6)
  top=h+(1.48 if b<=25 else (.82 if b==30 else .22))
  rings.append([(x0-edge,side*b,h-.3),(x0+step,side*b,top),
                (x0+step,side*b,h-2.1),(x0-edge,side*b,h-3.1)])
 bridge(rings,boots)
 # Return around the upper edge of the flying buttress. The drop is
 # deeper at the hollow centre, then disappears into the rear haunch.
 rings=[]
 for r,w0,h,drop in [(87,55,111.1,1.2),(96,54.8,110.5,2.4),(106,54.3,109.8,4),
                     (116,53.8,109.1,6.6),(125,53.5,108.3,8.4),
                     (132,53.4,107.5,9.5),(139,54,106.1,2.2),(149,54,103.7,1.5),
                     (158,55.7,101.2,1.5),(166,58.5,98.8,1.3),(173,62,96.2,1.1),(181,67,92.6,1.1)]:
  # Feather both width and height into the skin instead of leaving a
  # blunt exposed end at the transition to the rear haunch.
  fade=np.clip((r-160)/21,0.,1.)
  h-=1.4*fade
  rings.append([(-r,side*(w0-1+fade),h),(-r,side*(w0+.9-.65*fade),h-.15),
                (-r,side*(w0+.9-.65*fade),h-drop),(-r,side*(w0-1.6+fade),h-drop)])
 bridge(rings,boots)
 # One folded sill cap per side. The body line follows the pinched
 # floor between the two wheel arches and turns up at each end.
 bridge([[(a,side*(w0-1.3),high),(a,side*w0,high-1.3),
          (a,side*(w0-.5),12),(a,side*(w0-6),12)]
         for a,w0,high in [(-99,98.6,21),(-88,98.8,18),(-71,97.8,17),
                           (-45,94.8,16.9),(-10,93,16.8),(37,92,16.9),
                           (57,95.3,19),(68,97.5,23),(76,97.6,23)]],boots)
 # Dark end caps seat the rear wing in the existing aerofoil.
 bridge([[(a,side*(w0-1.1),high),(a,side*w0,high-.6),
          (a,side*w0,low),(a,side*(w0-3),low)]
         for a,w0,low,high in [(-215,82,99,106),(-209,85,96,109),
                              (-199,85.8,95,107),(-191,82.5,94,102)]],wing_caps)
 # Close the underside of the original wing tip beneath the carbon cap.
 bridge([[(a,side*(w0-5),high),(a,side*w0,high),
          (a,side*w0,low),(a,side*(w0-5),low)]
         for a,w0,low,high in [(-214,82,96,105),(-204,84,94,106),(-192,82,94,101)]],wing_caps)
 # Recessed intake vanes sit behind the leading edge of each opening.
 for h,start,end in [(69,-71,-59),(63,-71,-58),(57,-67,-59)]:
  bridge([[(a,side*(w0-2),h+.65),(a,side*(w0+1),h+.65),
           (a,side*(w0+1),h-.65),(a,side*(w0-2),h-.65)]
          for a,w0 in [(start,81.4),(end,83.5)]],fins)
 # Vent blades span the long axis of the inset beneath the windscreen.
 for b in [58,63,68,73]:
  x0=125.5-.62*(b-54.5)
  width=9.6-.23*(b-54.5)
  bridge([[(a,side*(b-.55),85.5),(a,side*(b+.55),85.5),
           (a,side*(b+.55),83.5),(a,side*(b-.55),83.5)]
          for a in [x0+.2,x0+width-.3]],fins)
# Continuous bevel below the rear lamps. It closes the jagged dark
# edge of the source grille without covering the registration plate.
fascia('Bay161C24',[(24,-226,74,-216,60),(43,-225,73,-215,60),
                     (55,-221,71,-210,60),(65,-217,71,-204,61),
                     (74,-213,72,-198,62),(80,-210,73,-195,66)],12)
body[0][2]['Bay27384C']=np.vstack(lenses)
body[0][2]['BayECF6FF']=np.vstack(guides)
body[0][2]['Bay394656']=np.vstack(fins)
body[0][2]['Bay171D25']=np.vstack(grilles)
body[0][2]['onyx']=np.vstack([body[0][2]['onyx'],*boots])
# Glazing is missing from the source openings. Span the seals with single
# continuous sheets. Do not tag dashboard, roof or seat faces as glass.
def sheet(surface,cols,rows):
 grid=[[surface(i/cols,j/rows) for i in range(cols+1)] for j in range(rows+1)]
 return np.vstack([quad(a[i],a[i+1],b[i+1],b[i])
                   for a,b in zip(grid,grid[1:]) for i in range(cols)])
def gasket(section,surface,cols,rows,axis,width):
 perimeter=[surface(i/cols,0) for i in range(cols)]
 perimeter+=[surface(1,j/rows) for j in range(rows)]
 perimeter+=[surface(1-i/cols,1) for i in range(cols)]
 perimeter+=[surface(0,1-j/rows) for j in range(rows)]
 perimeter=np.array(perimeter)
 trim=border([(a,b,0) for a,b in zip(perimeter,np.roll(perimeter,-1,axis=0))],axis,width,.16)
 section['onyx']=np.vstack([section['onyx'],trim])
def windscreen(u,v):
 k=2*u-1
 return (34+84*v-(3+12*v)*k*k,k*(53+16*v),110.8-27.3*v-5.0*k*k*(1-v)+1.2*v*(1-v))
def rear(u,v):
 return (-83+5*v,(2*u-1)*(48-3*v),90+23*v)
body[0][2]['window']=np.vstack([sheet(windscreen,16,5),sheet(rear,3,1)])
gasket(body[0][2],windscreen,16,5,(.32,0,.95),1.2)
gasket(body[0][2],rear,3,1,(-1,0,.2),1.3)
for side in [-1,1]:
 def side_window(u,v):
  # Both ends terminate in the same belt moulding as the moving skin.
  x0=-54.85+97.85*u
  x1=-52+86*u
  return (x0*(1-v)+x1*v,side*(77.5-22.5*v+2*v*(1-v)),
          (88.7-10.0*u)*(1-v)+(109.5-2*u+1.6*4*u*(1-u))*v)
 door=body[6 if side<0 else 7][2]
 door['window']=sheet(side_window,8,3)
 gasket(door,side_window,8,3,(0,.85*side,.53),1.12)
 sill=[]
 bridge([[(a,side*73,h+1.35),(a,side*80.3,h+1.15),(a,side*82,h-1.8),(a,side*68,h-4)]
         for a,h in [(-55.65,89.93),(-54.7,89.84),(-31,87.4),(0,84.2),(28,81.4),(43,79.9)]],sill)
 door['onyx']=np.vstack([door['onyx'],*sill])
 # The smoked, fixed triangle bridges the A-pillar and the mirror. It
 # uses the lens material, not the windscreen's destructible pane slot.
 triangle=quad((43,side*77.5,79.5),(94,side*76,82),(35,side*55.5,107.5),(34,side*55,107.5))
 body[0][2]['Bay27384C']=np.vstack([body[0][2]['Bay27384C'],triangle])
def tub(i,floor,center):
 # Fixed tub meets the same clipped contour as the moving skin. Recess
 # the wall slightly so the two returns cannot fight when shut.
 walls=[]
 for a,b,_ in reduce_lines(outlines[i]):
  def foot(p):
   # Tuck the base forward of the lamps and plate carrier.
   return np.array([p[0]+.28*max(0,-p[0]-155),p[1],floor])
  if np.linalg.norm((b-a)[:2])<.001:continue
  outward=(a+b)*.5-center
  outward[2]=0
  outward/=np.linalg.norm(outward)
  a=a+.12*outward
  b=b+.12*outward
  walls.append(skin(a,b,foot(b),foot(a),(a+b)*.5+outward))
 return walls
liner=[*tub(5,41,np.array([164,0,41])),*tub(8,56,np.array([-150,0,56])),
       box(167,0,39.5,70,111,3),box(-140,0,54.5,115,129,3)]
# Low ribs on each floor and a raised service cover in the nose.
for x,h,length in [(166,41,52),(-143,56,101)]:
 for y in (-26,-13,13,26):liner.append(box(x,y,h+.28,length,1.3,.7))
bay=[('Body',(0,0,0),{'rubber':np.vstack(liner),'aluminium':box(158,0,43,42,52,4)})]
for side in [-1,1]:
 for name,x,z in [('base',153,48),('rod',153,68)]:
  bay.append((name+str(side),(x,side*44,z),{'aluminium':box(x,side*44,58,1.3,1.3,20)}))
boot=panel_geometry(8)
boot['Bay141920']=np.vstack(wing_caps)
bay.append(('Boot',(-83,0,97),boot))
def write(name,items):
 with open('Content/Shadyport/Fleet/'+name+'.fvc','wb') as out:
  def num(n):out.write(struct.pack('<I',n))
  def string(s):num(len(s));out.write(s.encode())
  out.write(b'FVC2');num(len(items))
  for label,origin,sections in items:
   print(label,sum(map(len,sections.values())))
   assert sections and len(sections)<=40
   string(label);out.write(struct.pack('<3f',*origin));num(len(sections))
   for key,t in sections.items():
    t=t.copy();t[:,:,:3]-=origin
    assert np.isfinite(t).all()
    string(key);num(len(t)*3);out.write(t.astype('<f4').tobytes())
from LamboCabin import finish_cabin
finish_cabin(body,bay)
from LamboTopology import rebuild
rebuild(body,bay)
if '--measure' in sys.argv:sys.exit(0)
write('lambo',body)
write('lamboBay',bay)
