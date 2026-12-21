import bpy as b, os
from math import *
from pathlib import Path
os.chdir(Path(__file__).parent)
for key in ['pills','kit']:
 b.ops.wm.open_mainfile(filepath=os.path.abspath(key+'.blend'))
 b.context.preferences.filepaths.save_version=0
 if key=='pills':
  for o in list(b.context.scene.objects):
   if o.name.startswith(('Ink','Stripe','Paper')): b.data.objects.remove(o,do_unlink=True)
  vs=[];fs=[]
  for j in range(65):
   for i in range(129):
    u=i/128;v=j/64;t=max(0,12-(1-u)*83-v*44);a=radians(-225+188*u)-(t-4*sin(t/4))/25.32*.62;r=25.32+ (1-cos(t/4))*3
    vs.append((r*sin(a+pi/2)/1000,-r*cos(a+pi/2)/1000,(-31+44*v+(t-4*sin(t/4))*.45)/1000))
    n=len(vs)-1
    if i*j:fs.append((n-130,n-129,n,n-1))
  m=b.data.meshes.new('Paper');m.from_pydata(vs,[],fs);o=b.data.objects.new('Paper',m);b.context.collection.objects.link(o);m.materials.append(b.data.materials.new('Paper'))
  o.modifiers.new('Sheet','SOLIDIFY').thickness=.00016
 b.ops.object.select_all(action='SELECT');b.context.view_layer.objects.active=list(b.context.scene.objects)[0]
 b.ops.object.convert(target='MESH')
 for o in b.context.scene.objects:
  o.data.materials[0].name={'(0.44':'Red','(0.02':'Rubber','(0.89':'Latch','(0.21':'Steel','(0.33':'Amber','(0.86':'White'}.get(o.data.materials[0].name[:5],o.data.materials[0].name)
 b.ops.object.mode_set(mode='EDIT');b.ops.mesh.select_all(action='SELECT')
 b.ops.uv.smart_project(angle_limit=1.15,island_margin=.0018,margin_method='FRACTION',rotate_method='AXIS_ALIGNED')
 b.ops.object.mode_set(mode='OBJECT')
 b.ops.wm.save_as_mainfile(filepath=os.path.abspath(key+'-uv.blend'))
 b.ops.object.join()
 b.ops.export_scene.gltf(filepath=os.path.abspath(key+'-uv.glb'),export_apply=True)
