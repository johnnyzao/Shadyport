import bpy,bmesh,json
from mathutils import Matrix,Vector
from math import pi,cos,sin
from pathlib import Path
D=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
mats=[]
for name,h,metal,rough in [('Iron','35434A',.7,.48),('Zinc','9CAAA8',.8,.34),('Cobalt','205697',.2,.39),('Rubber','192127',0,.72),('Brass','DF953F',.55,.38),('Paper','EEDDB6',0,.78),('Ice','D7F7FF',0,.25),('Rose','FF74BC',0,.3),('Oak','975C37',0,.65),('Enamel','48756E',.2,.44)]:
 m=bpy.data.materials.new('Farm_'+name);m.use_nodes=True
 c=tuple((x/255)**2.2 for x in bytes.fromhex(h))+(1,)
 m.diffuse_color=c
 s=m.node_tree.nodes.get('Principled BSDF').inputs
 s['Base Color'].default_value=c;s['Metallic'].default_value=metal;s['Roughness'].default_value=rough
 if name in ('Ice','Rose'):s['Emission Color'].default_value=c;s['Emission Strength'].default_value=2
 mats.append(m)
models={}
def start(name):
 global parts
 parts=models['SM_'+name]=[]
def box(x,y,z,w,d,h,m=0,rot=0,axis='Y',n=0):
 parts.append(((x,y,z),(w,d,h),m,rot,axis,n))
def cyl(x,y,z,r,h,m=1,axis='Z',n=16):
 box(x,y,z,2*r,2*r,h,m,0 if axis=='Z' else pi/2,'X' if axis=='Y' else 'Y',n)
def rod(a,b,r,m=1):
 v=Vector(b)-Vector(a)
 parts.append(((Vector(a)+Vector(b))/2,(2*r,2*r,v.length),m,v.to_track_quat('Z','Y').to_matrix().to_4x4(),None,10))
def frame(w,d,h):
 for x in (-w/2+5,w/2-5):
  for y in (-d/2+5,d/2-5):
   box(x,y,h/2,5,5,h)
   box(x,y,2,8,8,4,3)
   box(x,y,h-12,6,6,9,2)
  box(x,0,18,4,d-10,5)
 for y in (-d/2+5,d/2-5):
  box(0,y,h-8,w-10,4,7)
  for x in (-w/2+5,0,w/2-5):cyl(x,y-2,h-8,1,1,1,'Y',8)
 box(0,0,h-2,w,d,4,1)
start('Table');frame(240,90,80)
for x in (-90,-30,30,90):
 for i in range(12):
  t=i*pi/6
  box(x+22*cos(t),22*sin(t),80.06,2,9,.12,2,t,'Z')
for plus in (0,1):
 start('LightPlus' if plus else 'Light')
 w=218 if plus else 170
 d=70 if plus else 38
 box(0,0,6,w,d,10)
 for x in (-w/2+4,w/2-4):
  box(x,0,6,8,d+2,12,2)
  for y in (-12,12):cyl(x,y,59,.55,94)
 for i in range(-1-plus,2+plus):box(0,i*12,1,w-18,8,2,7 if i%2 else 6)
 for i in range(-9,10):box(i*8,0,13,2,d-4,4,1)
start('Tripod')
for i in range(3):
 t=i*2*pi/3
 rod((0,0,50),(32*cos(t),32*sin(t),1.1),2,4)
cyl(0,0,120,2,186)
for z in (50,135,200):cyl(0,0,z,4,9,3)
for x in (-22,22):
 box(x,0,214,3,7,30,4)
 cyl(x,0,225,4,6,1,'X')
box(0,0,201,46,6,4,4)
for y,z,w,h,m in [(0,225,40,28,0),(-6,219,36,24,6)]:
 box(0,y,z,w,10 if not y else 2,h,m,pi/4,'X')
for x in range(-16,17,4):box(x,5,230,2,6,25,1,pi/4,'X')
start('Irrigation')
cyl(0,37,85,2,234,2,'X')
for x in (-90,-30,30,90):
 cyl(x,37,85,3,7,4,'X')
 cyl(x,37,83,3,6,3)
 rod((x,37,85),(x,25,106),1.2,2)
 rod((x,25,106),(x,12,108),1.2,2)
 cyl(x,12,106,2,5,4)
start('Tank')
cyl(0,0,65,29,130,9,n=32)
for z in (4,20,105,126):cyl(0,0,z,30,5,0,n=32)
cyl(0,0,133,16,6,3,n=32)
cyl(0,-29,66,2,92,6)
for z in range(24,113,8):box(5,-29,z,6,2,1,4)
cyl(0,-30,14,4,14,4,'Y')
start('Vent')
cyl(0,26,0,41,34,0,'Y',40)
cyl(0,8,0,37,2,3,'Y',40)
for i in range(24):
 t=i*pi/12
 box(39*cos(t),0,39*sin(t),5,14,11,1,-t)
for x in (-32,32):
 for z in (-32,32):cyl(x,8,z,6,8,2,'Y')
start('Rotor')
for i in range(8):
 t=i*pi/4
 box(21*cos(t),0,21*sin(t),27,3,11,9,-t-.22)
cyl(0,0,0,10,8,1,'Y',48)
cyl(0,-4,0,7,3,2,'Y',40)
for i in range(8):cyl(8*cos(i*pi/4),-4,8*sin(i*pi/4),.8,2,4,'Y',8)
for name,w in [('Shelf',140),('ShelfPlus',220),('Locker',120)]:
 start(name)
 for x in (-w/2+2,w/2-2):
  for y in (-23,23):box(x,y,90,4,4,180,2)
  for z in range(10,180,15):cyl(x,-25,z,.7,1,1,'Y',8)
 for z in (20,60,100,140,180):
  box(0,0,z-2,w,50,4,1)
  box(0,-25,z-2,w-8,1,3,4 if w==220 else 0)
 if name=='Locker':
  box(0,24,90,w,2,180)
  for x in (-20,20):box(x,0,98,2,47,158)
 else:
  for s in (-1,1):rod((-w/2+2,23,90-83*s),(w/2-2,23,90+83*s),1)
def plan(x,y,z):
 box(x,y,z+.12,40,26,.24,2)
 cyl(x-18,y,z+1.6,1.6,27,2,'Y')
 for i in range(-4,5):box(x+2,y+i*2.6,z+.26,32,.16,.04,5)
 for i in range(-3,4):box(x+2+i*4,y,z+.29,.16,22,.04,5)
start('Blueprint');plan(0,0,0)
start('JobCard')
box(0,0,.1,14,14,.2,5)
for i in range(8):box(0,-5+i*1.35,.22,11,.1,.04,8)
for x,y,l,t in [(-2,-1,4,-.8),(2,.6,9,.85)]:box(x,y,.3,l,1.5,.1,4,t,'Z')
cyl(-5,5,.25,1,.2,4,n=48)
cyl(-5,5,.4,.6,.15,3,n=32)
for name in ('Process','Guns','BitolaStand'):
 start(name);frame(200,70 if name=='BitolaStand' else 80,100 if name=='BitolaStand' else 90)
 if name=='BitolaStand':
  for i in range(13):box((i-6)*15,-32,53,14.7,4,85,8 if i%3 else 9)
  for z in (18,82):box(0,-34,z,198,2,6)
  plan(-32,0,100)
  for x in (20,57):
   box(x,0,107,34,32,14,9)
   box(x,0,115,35,33,3,0)
   for a in (-10,10):box(x+a,-17,112,4,2,8,4)
 elif name=='Process':
  box(-56,0,96,44,36,12,9)
  box(-56,-18,96,26,2,7,3)
  cyl(-56,0,104,17,4,1,n=32)
  for x in (-6,38):
   box(x,0,91,40,34,2,0)
   for y in (-16,16):box(x,y,94,40,2,5,1)
   for a in (-19,19):box(x+a,0,94,2,30,5,1)
  box(79,15,97,32,26,14,2)
  for i in range(5):box(79,15,104+i,18,8,1,5)
  for i in range(6):box(75,-15,90.4+i*.8,22,17,.8,5,.04*i,'Z')
  cyl(-80,26,119,2,58,0)
  rod((-80,26,147),(-40,0,139),2)
  cyl(-40,0,136,10,7,4)
  cyl(-40,0,132,8,1,6)
  for i in range(20):
   t=pi*i/10
   box(-6+6*cos(t),6*sin(t),95,2,2,6,4,t,'Z')
 else:
  box(0,36,138,196,5,96)
  for i in range(11):
   x=-85+i*10
   box(x,30,143,3,4,36-i%3*6,1)
   box(x,30,130,5,6,15,4 if i%2 else 2)
   box(x,32,156,7,4,4,1)
  box(53,33,144,54,1,40,2)
  for i in range(8):box(53,32,128+i*4,42,.5,.3,5)
  for x in (31,75):box(x,32,163,9,1,5,5,.25)
  box(0,25,186,196,28,5)
  box(0,18,183,178,9,2,6)
  plan(-40,-10,90)
  cyl(40,-12,94,15,8,0)
  box(40,-12,102,36,20,8,2)
  for x in (28,52):
   box(x,-12,111,8,21,14,2)
   box(x,-12,118,9,22,3,1)
  cyl(62,-12,103,2,18,1,'X')
  cyl(69,-12,104,1,25)
start('Panel')
box(0,0,60,80,17,120)
box(0,-9,60,74,2,112,9)
for i in range(6):
 x=(i%3-1)*21;z=42+36*(i//3)
 box(x,-11,z,16,3,26,3)
 box(x,-14,z,11,5,6,4)
 cyl(x,-13,z+9,2,2,1,'Y')
for i in range(10):box(0,-11,9+i*2,53,2,1)
start('WeaponSafe')
box(0,2,57.5,85,61,115)
box(0,-28,57,76,8,105,3)
box(0,-32,57,71,2,99,9)
for z in (21,91):
 cyl(37,-31,z,4,21)
 for x in (-29,29):cyl(x,-34,z,2,2,1,'Y')
cyl(14,-35,70,10,5,0,'Y',32)
cyl(14,-38,70,7,4,1,'Y',32)
for i in range(24):
 t=i*pi/12
 box(14+8*cos(t),-38,70+8*sin(t),2,1,.5,4,-t)
cyl(-15,-37,51,6,9,1,'Y')
for i in range(3):
 t=i*2*pi/3
 rod((-15,-41,51),(-15+18*cos(t),-41,51+18*sin(t)),2,4)
report={}
for name,parts in models.items():
 for seg in (1,2,3,4,5,6):
  bm=bmesh.new()
  for p,d,m,t,axis,n in parts:
   M=Matrix.Translation(Vector(p)*.01)@(Matrix.Rotation(t,4,axis) if axis else t)@Matrix.Diagonal(Vector((*[v*.01 for v in d],1)))
   if name in ('SM_WeaponSafe','SM_BitolaStand'):M=Matrix.Rotation(pi/2,4,'Z')@M
   if n:vs=bmesh.ops.create_cone(bm,cap_ends=True,segments=n,radius1=.5,radius2=.5,depth=1,matrix=M)['verts']
   else:vs=bmesh.ops.create_cube(bm,size=1,matrix=M)['verts']
   for v in vs:
    for f in v.link_faces:f.material_index=m
   edges=list({e for v in vs for e in v.link_edges if not n or abs((M.inverted()@e.verts[0].co).z-(M.inverted()@e.verts[1].co).z)<.1})
   bmesh.ops.bevel(bm,geom=edges,offset=min(.005,min(d)*.0015),segments=seg,affect='EDGES',clamp_overlap=True,material=m)
  tris=sum(len(f.verts)-2 for f in bm.faces)
  if tris>=2000:break
  bm.free()
 print(name,tris,flush=True)
 assert 2000<=tris<=10000 and all(e.is_manifold for e in bm.edges)
 mesh=bpy.data.meshes.new(name)
 for i in sorted(set(f.material_index for f in bm.faces)):
  mesh.materials.append(mats[i])
  for f in bm.faces:
   if f.material_index==i:f.material_index=len(mesh.materials)-1
 bm.to_mesh(mesh);bm.free();mesh.update()
 ob=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(ob)
 bpy.ops.object.select_all(action='DESELECT');ob.select_set(True);bpy.context.view_layer.objects.active=ob
 bpy.context.view_layer.update()
 report[name]=dict(tris=tris,cm=[round(x*100,2) for x in ob.dimensions],slots=[m.name for m in mesh.materials])
 bpy.ops.export_scene.fbx(filepath=str(D/'Meshes'/(name+'.fbx')),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,use_triangles=True)
 bpy.ops.export_scene.gltf(filepath=str(D/'Meshes'/(name+'.glb')),use_selection=True,export_format='GLB')
 ob.location=(len(report)%4*3.5,len(report)//4*3,0)
(D/'catalog.json').write_text(json.dumps(report,indent=2))
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Farm.blend'))
