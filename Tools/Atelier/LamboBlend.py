"""Run in Blender after Lambo.py. Reopen the runtime geometry at its actual hinges."""
import sys
if '--retired' not in sys.argv: raise SystemExit('Retired: the Lambo is built by Tools/Atelier/CarBody/build.py lambo. This would overwrite it with the old body.')
import bpy,struct,numpy as np
from pathlib import Path
bpy.ops.wm.read_factory_settings(use_empty=True)
root=Path('Assets/Vehicles/Lambo').resolve()
bpy.ops.import_scene.gltf(filepath=str(root/'LamboLOD0.glb'))
surface=bpy.context.object.data.materials[0]
# The intermediary GLB intentionally retains untouched source maps. Pack
# the corrected atlases into both editable and exchange versions.
for node in surface.node_tree.nodes:
 if node.type!='TEX_IMAGE':continue
 targets={link.to_node.type for link in node.outputs['Color'].links}
 kind='Normal.png' if 'NORMAL_MAP' in targets else ('Color.jpg' if node.image.colorspace_settings.name=='sRGB' else 'RM.jpg')
 node.image=bpy.data.images.load(str(root/('T_Lambo_'+kind)),check_existing=True)
 node.image.colorspace_settings.name='sRGB' if kind=='Color.jpg' else 'Non-Color'
 print('Atlas',kind)
bpy.ops.object.delete()
colors={'paint':'FAFAF8','onyx':'151619','rubber':'151619','aluminium':'828891','caliper':'D52D22','ruby':'AD1419','slate':'444C55','window':'344958'}
def part_names(label,key,t,offset):
 # Each child retains the local coordinates and pivot of its FVC panel.
 x,y,z=(t[:,:3].reshape(-1,3,3).mean(1)+offset).T
 side=np.where(y<0,'.L','.R')
 groups=np.full(len(x),'',dtype='<U40')
 def lateral(base):return np.char.add(base,side)
 if label.startswith('Roda_'):
  if key=='rubber':groups[:]='Tyre'
  return groups
 if label=='Body' and key=='BayE6E9ED':
  groups[(x>143)&(z<54)]='FrontBumper'
  groups[(x<-170)&(z<57)]='RearBumper'
  sail=(x<-54)&(x>-170)&(z>78)&(abs(y)>46)
  groups[sail]=lateral('RearPillar')[sail]
  return groups
 if key=='window':
  groups[:]=np.where(x>0,'Windscreen','RearGlass') if label=='Body' else 'SideGlass'
 elif key=='Bay141920' and label=='Boot':groups[:]='Wing'
 elif key in ('BayBEA064','Bay181C24'):groups[:]='NoseBadge'
 elif key=='Bay434E58':groups[:]='EngineCover'
 elif key=='Bay182037':groups[:]='Roof'
 elif key=='Bay192138':groups[:]=lateral('Mirror')
 elif key=='Bay151A22':groups[:]=np.where(z>85,lateral('RearIntake'),lateral('SideIntake'))
 elif key=='Bay15181C':groups[:]=np.where(x>0,lateral('FrontArch'),lateral('RearArch'))
 elif key=='Bay151B21':groups[:]=lateral('QuarterBead')
 elif key=='Bay121820':
  groups[:]=np.where(x>20,'WindscreenTrim',lateral('QuarterTrim')) if label=='Body' else 'BeltSeal'
 elif key=='Bay242932':groups[:]='CabinLiner' if label=='Body' else 'DoorLiner'
 elif key=='Bay131920':groups[:]=np.where(x>155,'FrontApron',np.where(x<-170,'RearApron','Undertray'))
 elif key=='Bay161C24':groups[:]='RearValance'
 elif key=='Bay141A23':groups[:]='LampCarrier'
 elif key=='ruby':groups[:]=lateral('TailLight')
 elif key=='Bay27384C':groups[:]=np.where(x>140,lateral('Headlight'),lateral('QuarterGlass'))
 elif key=='BayECF6FF':groups[:]=lateral('LightGuide')
 elif key=='Bay171D25':groups[:]=lateral('BonnetVent')
 elif key=='Bay394656':groups[:]=np.where(x>0,lateral('VentFins'),lateral('IntakeFins'))
 elif key=='Bay10151C':groups[:]=lateral('FrontDuct')
 elif key=='BayD8DFE4':groups[:]=np.where(x>0,'FrontPlate','RearPlate')
 elif key=='onyx' and label in ('Door1','Door-1','Boot','Hood'):groups[:]='InnerTrim'
 return groups

def material_for(key,t):
 if t[0,6]>=0:
  assert key=='rim'
  return surface
 material=bpy.data.materials.get(key) or bpy.data.materials.new(key)
 rgb=bytes.fromhex(colors.get(key,key[3:] if key.startswith('Bay') else '777777'))
 material.diffuse_color=(*[(c/255.)**2.2 for c in rgb],1)
 material.roughness={'BayE6E9ED':.32,'Bay182037':.43,'ruby':.19,'window':.12,'onyx':.42}.get(key,.34)
 material.metallic=.6 if key=='aluminium' else .04
 return material

for name in ['lambo','lamboBay']:
 with open('Content/Shadyport/Fleet/'+name+'.fvc','rb') as f:
  assert f.read(4)==b'FVC2'
  def num():return struct.unpack('<I',f.read(4))[0]
  def string():return f.read(num()).decode()
  for i in range(num()):
   label=string()
   offset=np.frombuffer(f.read(12),'<f4')
   mesh=bpy.data.meshes.new(label)
   obj=bpy.data.objects.new(name+'_'+label,mesh)
   bpy.context.collection.objects.link(obj)
   obj.location=offset*[.01,-.01,.01]
   pieces={}
   for _section in range(num()):
    key=string()
    t=np.frombuffer(f.read(num()*32),'<f4').reshape(-1,8)
    names=part_names(label,key,t,offset)
    for group in np.unique(names):
     part=t.reshape(-1,3,8)[names==group].reshape(-1,8)
     pieces.setdefault(group,[]).append((key,part))
   assert '' in pieces,label
   for group,batches in pieces.items():
    if group:
     mesh=bpy.data.meshes.new(group)
     trim=bpy.data.objects.new(obj.name+'_'+group,mesh)
     bpy.context.collection.objects.link(trim)
     trim.parent=obj
    else:mesh=obj.data
    data=[]
    mat=[]
    for k,(key,part) in enumerate(batches):
     mesh.materials.append(material_for(key,part))
     data.append(part)
     mat.extend([k]*(len(part)//3))
    t=np.vstack(data)
    coords=(t[:,:3]*[.01,-.01,.01]).astype('f')
    tri=coords.reshape(-1,3,3)
    valid=~(tri==np.roll(tri,1,axis=1)).all(2).any(1)
    mat=np.asarray(mat)[valid]
    t=t.reshape(-1,3,8)[valid].reshape(-1,8)
    coords=tri[valid].reshape(-1,3)
    verts,ind=np.unique(coords,axis=0,return_inverse=True)
    faces=ind.reshape(-1,3)
    a,b,c=coords.reshape(-1,3,3).transpose(1,0,2)
    reverse=(np.cross(b-a,c-a)*(t[::3,3:6]*[1,-1,1])).sum(1)<0
    faces[reverse]=faces[reverse,::-1]
    mesh.from_pydata(verts.tolist(),[],faces.tolist())
    mesh.polygons.foreach_set('material_index',np.array(mat,'i'))
    mesh.update()
    loops=t[:,6:8].reshape(-1,3,2).copy()
    loops[reverse]=loops[reverse,::-1]
    loops[:,:,1]=1-loops[:,:,1]
    mesh.uv_layers.new(name='UVMap').data.foreach_set('uv',loops.ravel())
    normals=t[:,3:6].reshape(-1,3,3)*[1,-1,1]
    normals[reverse]=normals[reverse,::-1]
    mesh.normals_split_custom_set(normals.reshape(-1,3).tolist())
  assert not f.read(1)
root=Path('Assets/Vehicles/Lambo').resolve()
bpy.ops.file.pack_all()
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Lambo.blend'),compress=True)
bpy.ops.export_scene.gltf(filepath=str(root/'Lambo.glb'))
