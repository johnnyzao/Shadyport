import bpy as b, bmesh, pathlib
from mathutils import Vector
p=pathlib.Path(__file__).parent
b.ops.wm.read_factory_settings(use_empty=True)
b.ops.import_scene.gltf(filepath=str(p.parents[1]/'Revisao-03/modelos/socorro.glb'))
src=next(o for o in b.context.scene.objects if o.type=='MESH')
def mat(n,c,r=.56):
 m=b.data.materials.new(n);m.use_nodes=True;s=m.node_tree.nodes.get('Principled BSDF');s.inputs['Base Color'].default_value=(*c,1);s.inputs['Roughness'].default_value=r;return m
red=mat('Rescue',(.63,.021,.015)); dark=mat('Rubber',(.016,.024,.035),.8);white=mat('Cotton',(.91,.9,.81),.92);blue=mat('Seal',(.02,.29,.45));orange=mat('Pull',(.95,.26,.025))
def group(n,parent=None,loc=(0,0,0)):
 o=b.data.objects.new(n,None);b.context.collection.objects.link(o);o.parent=parent;o.location=loc;o.empty_display_size=.01;return o
kit=group('Kit');lid=group('Lid',kit,(0,.095,.025));pad=group('Compress');wrap=group('Wrapper',pad)
def box(n,x,y,z,w,d,h,m=dark,a=kit,r=2):
 b.ops.mesh.primitive_cube_add(size=1);o=b.context.object;o.name=n;o.dimensions=(w*.001,d*.001,h*.001);b.ops.object.transform_apply(location=False,rotation=False,scale=True);o.parent=a;o.location=Vector((x,y,z))*.001-a.matrix_world.translation;o.data.materials.append(m)
 if r:
  mod=o.modifiers.new('Edge','BEVEL');mod.width=r*.001;mod.segments=4;mod.harden_normals=True
 return o
# Original rounded shell, remove isolated straps, handle and markings.
bm=bmesh.new();bm.from_mesh(src.data);bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.000001)
seen=set();parts=[]
for v in bm.verts:
 if v in seen:continue
 st=[v];part=set()
 while st:
  t=st.pop()
  if t in part:continue
  part.add(t);st.extend(e.other_vert(t) for e in t.link_edges)
 seen.update(part);parts.append(part)
shell=max(parts,key=lambda s:__import__("math").prod(max(v.co[i] for v in s)-min(v.co[i] for v in s) for i in range(3)))
print('SHELL',len(shell),[(min(v.co[i] for v in shell),max(v.co[i] for v in shell)) for i in range(3)])
bmesh.ops.delete(bm,geom=list(seen-shell),context='VERTS')
for v in bm.verts:
 x,y,z=v.co;v.co=(x,(-z-.0164)*1.184,(y-.0024)*1.10)
bm.to_mesh(src.data);src.data.materials.clear();src.data.materials.append(red)
for f in src.data.polygons:f.material_index=0
src.name='Shell';src.parent=kit
def cut(o,z,h,w=300,d=300):
 cutter=box('Tool',0,0,z,w,d,h,r=0);b.context.view_layer.update();mod=o.modifiers.new('Cut','BOOLEAN');mod.object=cutter;mod.operation='DIFFERENCE';b.context.view_layer.objects.active=o;b.ops.object.modifier_apply(modifier=mod.name);b.data.objects.remove(cutter,do_unlink=True)
top=src.copy();top.data=src.data.copy();b.context.collection.objects.link(top)
cut(src,124,200);cut(src,60,200,201,171);cut(top,-74,200);top.parent=lid;top.location=-lid.location
box('Tray',0,0,-15.5,201,171,49,r=4)
for s in [-1,1]:
 box('Rim',s*104,0,24,7,175,4)
 box('Gasket',0,s*89,24,205,7,4)
 box('Anchor',-124,s*59,0,40,16,19,r=5)
 box('Hinge',s*68,94,25,42,12,12,r=5)
 box('Webbing',s*83,0,54,16,172,4,dark,lid)
 box('Supply',s*71,0,14,39,119,10,white,r=4)
 box('Band',s*71,0,19,40,23,2,blue)
box('Handle',-140,0,0,19,126,22,r=8)
for i in range(-4,5):box('Grip',-140,i*11,0,20,3,23,r=1)
box('Latch',0,-100,25,35,12,33,dark,lid,4)
box('Release',0,-106,25,24,4,17,orange,lid)
for a,y,z,m,l in [(lid,0,55.15,white,90),(lid,0,26,white,70)]:
 box('Mark',0,y,z,l,l*.31,2,m,a);box('Mark',0,y,z,l*.31,l,2.2,m,a)
box('Gauze',0,0,0,73,53,13,white,pad,5)
box('Pouch',0,0,0,78,58,14,white,wrap,4)
for s in [-1,1]:
 box('Strip',s*32,0,0,7,58.4,14.4,blue,wrap,2)
 box('Print',0,0,s*7,22,7,.6,red,wrap);box('Print',0,0,s*7,7,22,.7,red,wrap)
pad.location.z=.016
b.context.preferences.filepaths.save_version=0
b.ops.wm.save_as_mainfile(filepath=str(p/'medkit.blend'))
pad.location.z=0
b.ops.export_scene.gltf(filepath=str(p/'medkit.glb'),export_apply=True,export_animations=False)
b.ops.wm.read_factory_settings(use_empty=True)
b.ops.import_scene.gltf(filepath=str(p/'medkit.glb'))
for n in ['Shell','Shell.001','Lid','Latch','Handle','Compress']:
 o=b.data.objects[n];print(n,o.dimensions[:],o.matrix_world.translation[:])
