"""Run in Blender after Auroch.py. Reopen the runtime geometry at its actual hinges."""
import bpy,struct,numpy as np
from pathlib import Path
bpy.ops.wm.read_factory_settings(use_empty=True)
colors={'rim':'8B939F','paint':'FAFAF8','onyx':'151619','rubber':'151619','aluminium':'828891','caliper':'D52D22','ruby':'AD1419','slate':'444C55','window':'344958'}
def part_names(label,key,t,offset):
 # Each child retains the local coordinates and pivot of its FVC panel.
 x,y,z=(t[:,:3].reshape(-1,3,3).mean(1)+offset).T
 side=np.where(y<0,'.L','.R')
 groups=np.full(len(x),'',dtype='<U40')
 def lateral(base):return np.char.add(base,side)

 if label.startswith('Roda_'):
  groups[:]='Tyre' if key=='rubber' else 'Alloy' if key=='rim' else 'Barrel'
 elif key=='window':
  groups[:]=np.where(x>0,'Windscreen',lateral('QuarterGlass')) if label=='Body' else 'RearGlass' if label=='Boot' else 'SideGlass'
 elif key=='Bay272A30': groups[:]='Steering'
 elif key=='Bay15181C': groups[:]=np.where(x>0,lateral('FrontArch'),lateral('RearArch'))
 elif key in ('Bay27384C','BayECF6FF','ruby'):groups[:]=lateral('RearLamp' if key=='ruby' else 'Headlamp')
 elif key=='Bay192138': groups[:]=lateral('Mirror')
 elif key=='Bay131920': groups[:]=np.where(x>180,'Grille',np.where(x<-185,'Diffuser','Belt'))
 elif key=='Bay242932' or key=='onyx':groups[:]='Inner'
 elif key=='paint' and label=='Body':
  groups[(x>42)&(x<90)&(abs(y)>91)&(z>109)]=lateral('Mirror')[(x>42)&(x<90)&(abs(y)>91)&(z>109)]
  groups[(z>150)]='Roof'
 elif key in ('Bay414D59','Bay252D38','BayB7252C','Bay9EAAB6','Bay95E6F5') and label=='Body':
  groups[:]=np.where(x>50,'Dash',np.where(abs(y)<14,'Console',np.where(x<-52,lateral('RearSeat'),lateral('FrontSeat'))))
 return groups
def material_for(key,t):
 if t[0,6]>=0:
  raise ValueError(key)
 material=bpy.data.materials.get(key) or bpy.data.materials.new(key)
 rgb=bytes.fromhex(colors.get(key,key[3:] if key.startswith('Bay') else '777777'))
 material.diffuse_color=(*[(c/255.)**2.2 for c in rgb],1)
 if key=='window':
  material.use_nodes=True
  node=material.node_tree.nodes.get('Principled BSDF')
  node.inputs['Alpha'].default_value=.48
  node.inputs['Base Color'].default_value=material.diffuse_color
  material.surface_render_method='DITHERED'
 material.roughness={'BayE6E9ED':.32,'Bay182037':.43,'ruby':.19,'window':.12,'onyx':.42}.get(key,.34)
 material.metallic=.6 if key=='aluminium' else .04
 return material

for name in ['auroch','aurochBay']:
 with open('Assets/Vehicles/Auroch/Plain/'+name+'.fvc','rb') as f:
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
    if group=='Steering':
     trim.location=(.29,.37,1.06)
     coords-=np.array(trim.location,dtype='f')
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
root=Path('Assets/Vehicles/Auroch').resolve()
bpy.ops.file.pack_all()
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Auroch.blend'),compress=True)
bpy.ops.export_scene.gltf(filepath=str(root/'Auroch.glb'))
