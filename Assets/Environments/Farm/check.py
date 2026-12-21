import bpy,json
from pathlib import Path
D=Path(__file__).resolve().parent
catalog=json.loads((D/'catalog.json').read_text())
bpy.ops.wm.open_mainfile(filepath=str(D/'Farm.blend'))
assert set(catalog)==set(bpy.context.scene.objects.keys())
for fmt in ('fbx','glb'):
 for name,c in catalog.items():
  bpy.ops.wm.read_factory_settings(use_empty=True)
  fn=D/'Meshes'/(name+'.'+fmt)
  (bpy.ops.import_scene.fbx if fmt=='fbx' else bpy.ops.import_scene.gltf)(filepath=str(fn))
  ob,=bpy.context.scene.objects
  assert abs(ob.location.length)<.001
  assert all(abs(a*100-b)<.05 for a,b in zip(ob.dimensions,c['cm'])),name
  assert len(ob.data.loop_triangles)==c['tris'],name
  assert set(c['slots'])==set(m.name for m in ob.data.materials),name
  print('PASS',name,fmt,c['cm'],c['tris'])
