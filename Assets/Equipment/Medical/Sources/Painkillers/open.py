# Painkillers bottle with a separate cap, hollow neck and pill. Reads the approved pills.blend without altering it.
# blender -b --factory-startup --python-exit-code 1 -P frasco.py -- <pills-pbr.glb> <output folder>
import bpy,sys,math,os
from mathutils import Vector
src,out=sys.argv[sys.argv.index('--')+1:][:2]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
O={o.name:o for o in bpy.data.objects if o.type=='MESH'}
for o in O.values(): o.select_set(False)
def join(names,name):
    obs=[O[n] for n in names]
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]
    bpy.ops.object.join(); r=bpy.context.view_layer.objects.active; r.name=name
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True); r.select_set(False); return r
cap=[n for n in O if n in('Cap','Top','Rim') or n.startswith('Knurl')]
body=[n for n in O if n not in cap]
B=join(body,'Bottle'); C=join(cap,'Cap')
def mat(n,c,r,m=0):
    x=bpy.data.materials.new(n); x.use_nodes=True; p=x.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value=(*c,1); p.inputs['Roughness'].default_value=r; p.inputs['Metallic'].default_value=m; return x
amber=mat('amber neck',(.33,.10,.015),.35); dark=mat('inside',(.025,.010,.004),.9); white=mat('caplet',(.86,.84,.78),.45); liner=mat('liner',(.62,.60,.55),.7)
def lathe(name,prof,m,n=48):
    v=[];f=[]
    for r,z in prof:
        for k in range(n): a=2*math.pi*k/n; v.append((r*math.cos(a),r*math.sin(a),z))
    for i in range(len(prof)-1):
        for k in range(n): f.append((i*n+k,i*n+(k+1)%n,(i+1)*n+(k+1)%n,(i+1)*n+k))
    me=bpy.data.meshes.new(name); me.from_pydata(v,[],f); me.materials.append(m)
    for p in me.polygons: p.use_smooth=True
    o=bpy.data.objects.new(name,me); bpy.context.collection.objects.link(o); return o
def disc(name,r,z,m,up=True):
    me=bpy.data.meshes.new(name); n=48; v=[(r*math.cos(2*math.pi*k/n),r*math.sin(2*math.pi*k/n),z) for k in range(n)]
    me.from_pydata(v,[],[tuple(range(n)) if up else tuple(reversed(range(n)))]); me.materials.append(m)
    o=bpy.data.objects.new(name,me); bpy.context.collection.objects.link(o); return o
neck=lathe('NeckTube',[(.0224,.0255),(.0224,.0338),(.0218,.0345),(.0201,.0345),(.0195,.0338),(.0195,.0288)],amber)
floor=disc('Floor',.0196,.0289,dark)
under=disc('Liner',.0245,.0243,liner,False)
def caplet(name,m=white):
    L=.0082;R=.0036;prof=[]
    for k in range(9): a=-math.pi/2+math.pi/2*k/8; prof.append((max(R*math.cos(a),1e-5),-(L-R)+R*math.sin(a)))
    for k in range(9): a=math.pi/2*k/8; prof.append((max(R*math.cos(a),1e-5),(L-R)+R*math.sin(a)))
    return lathe(name,prof,m,20)
inside=[]
for i,(x,y,a) in enumerate([(-.008,.004,.3),(.007,-.006,1.2),(.004,.010,2.1),(-.004,-.011,2.7)]):
    q=caplet('In%d'%i); q.rotation_euler=(math.pi/2,0,a); q.location=(x,y,.0308); inside.append(q)
P=caplet('Pill')
def merge(a,bs):
    for o in bpy.data.objects: o.select_set(False)
    for o in [a,*bs]: o.select_set(True)
    bpy.context.view_layer.objects.active=a; bpy.ops.object.join()
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
merge(B,[neck,floor,*inside]); merge(C,[under]); C.parent=B
for im in bpy.data.images:
    if im.size[0]>1024: im.scale(1024,1024)
os.makedirs(out,exist_ok=True)
for o in list(bpy.data.objects):
    if o.type!='MESH': bpy.data.objects.remove(o)
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out,'frasco-estudo.blend'),compress=True)
bpy.ops.export_scene.gltf(filepath=os.path.join(out,'frasco.glb'),export_format='GLB',export_image_format='JPEG',export_jpeg_quality=90)
for o in bpy.data.objects: print('OBJ',o.name,len(o.data.polygons),[round(c,4) for v in (o.bound_box[0],o.bound_box[6]) for c in v])
