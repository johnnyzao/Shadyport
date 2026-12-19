"""blender -b --factory-startup --python-exit-code 1 -P drop.py"""
from pathlib import Path
from math import sin,cos,pi,copysign
import bpy,bmesh
from mathutils import Matrix,Vector

out=Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(out.parent/'Duffel.blend'))
scene=bpy.context.scene
scene.unit_settings.scale_length=1
bpy.context.preferences.filepaths.save_version=0
# Work in cm. Level the two end clips, then centre the main zip.
rot=Matrix.Rotation(.439,3,'Y')
def height(x,y):
    return 19.2+.65*cos(.33*x+.25*y)+.45*sin(.5*y)+.004*x*x

def finish(o,b):
    b.to_mesh(o.data)
    b.free()
    o.data.update()

for o in list(scene.objects):
    if o.type!='MESH' or o.name.startswith(('SK_', 'Handle_', 'Slider_Top','Pull_Cord_Top')):
        bpy.data.objects.remove(o,do_unlink=True)
        continue
    o.parent=None
    o.matrix_world=Matrix.Identity(4)
    o.hide_viewport=False
    o.hide_set(False)
    o.hide_render=False
    b=bmesh.new()
    b.from_mesh(o.data)
    for v in b.verts:
        x,y,z=rot@(v.co*100-Vector((0,0,19)))
        x,y,z=.864*x,.864*(y-3.1),.864*(z+11)
        if o.name=='Strap_Display':
            # Lay the display sling down the back and return it along the ground.
            t=max(0,z-17)
            y-=min(t,13)*.84
            z-=2.14*max(0,t-3)
            if z<2:
                z=.18+.16*z
        v.co=(x,y,max(0,z)-height(x,y))
    if o.name in ('Body','Lining'):
        bmesh.ops.bisect_plane(b,geom=list(b.verts)+list(b.edges)+list(b.faces),
            plane_co=(0,0,0),plane_no=(0,0,1),clear_outer=True,dist=1e-6)
    for v in b.verts:
        x,y,d=v.co
        z=max(0,d+height(x,y))
        if o.name in ('Body','Lining'):
            # Fold the last centimetres over the binding of the lining.
            f=max(0,1+d/3.6)**2
            radius=((x/17.8)**4+(y/7.55)**4)**.25
            if radius>.1:
                k=1+f*(1/radius-1)
                x,y=x*k,y*k
                z=max(0,d+height(x,y))
        v.co=Vector((x,y,z))*.01
    finish(o,b)

def material(name,rgb,rough):
    m=bpy.data.materials.new('M_Duffel_'+name)
    m.use_nodes=True
    p=m.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=(*rgb,1)
    p.inputs['Roughness'].default_value=rough
    return m,p

inside,_=material('Inside',(.009,.009,.012),.85)
def make(name,verts,faces,mat):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata([Vector(v)*.01 for v in verts],[],faces)
    mesh.materials.append(mat)
    mesh.uv_layers.new(name='UVMap')
    o=bpy.data.objects.new(name,mesh)
    scene.collection.objects.link(o)
    b=bmesh.new()
    b.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(b,faces=list(b.faces))
    assert all(e.is_manifold and e.is_contiguous for e in b.edges)
    finish(o,b)
    return o

# Double-wall lining with rolled lip and solid bottom. Cross section goes
# from the outside bottom up over the zip tape and down to the inside floor.
N=80
rings=[(15,6,3),(17,7,15),(18.4,8,-.4),(18.25,8.05,.14),
       (17.85,7.7,.45),(17.3,7.25,.25),(16.95,7.05,-.2),(16.7,7,13.2)]
verts=[]
faces=[]
def curve(t):
    return copysign(abs(t)**.5,t)
for j,(a,b,h) in enumerate(rings):
    for i in range(N):
        t=i*2*pi/N
        x,y=a*curve(cos(t)),b*curve(sin(t))
        verts.append((x,y,h if h>2 else height(x,y)+h))
        if j:
            k=(j-1)*N+i
            l=(j-1)*N+(i+1)%N
            faces.append((k,l,l+N,k+N))
faces.extend([tuple(reversed(range(N))),tuple(range(len(verts)-N,len(verts)))])
liner=make('Zip_Lining',verts,faces,inside)
for f in liner.data.polygons:
    f.use_smooth=len(f.vertices)==4

# Space the metal stops by arc length, including the rounded corners.
track=[Vector(v) for v in verts[4*N:5*N]]
lengths=[(b-a).length for a,b in zip(track,track[1:]+track[:1])]
pitch=sum(lengths)/144
remaining=0
teeth=[]
quads=[]
for i,length in enumerate(lengths):
    a,b=track[i],track[(i+1)%N]
    along=(b-a).normalized()
    across=along.cross(Vector((0,0,1))).normalized()
    while remaining<length:
        centre=a+along*remaining
        start=len(teeth)
        for dz in (-.11,.085):
            for dx,dy in ((-1,-1),(1,-1),(1,1),(-1,1)):
                teeth.append(centre+along*(dx*.185)+across*(dy*.19)+Vector((0,0,dz)))
        for face in [(0,3,2,1),(4,5,6,7)]+[(k,(k+1)%4,(k+1)%4+4,k+4) for k in range(4)]:
            quads.append(tuple(start+k for k in face))
        remaining+=pitch
    remaining-=length
make('Zip_Teeth',teeth,quads,bpy.data.materials['M_Duffel_Metal'])

# The official stack was finished from Cash.glb. Keep one shared mesh in all copies.
from math import radians
with bpy.data.libraries.load(str(out.parents[2]/'Dinheiro/CashStack.blend')) as (src,dst):
    dst.objects=['SM_CashStack']
master=dst.objects[0]
bundles=[]
def stack(x,y,z,yaw=0,size=1):
    obj=bpy.data.objects.new('SM_CashStack',master.data)
    scene.collection.objects.link(obj)
    obj.location=Vector((x,y,z))*.01
    obj.rotation_euler=(0,0,radians(yaw))
    obj.scale=(size,size,1)
    bundles.append(obj)

for layer in range(4):
    for x in (-6.5,6.5):
        for y in (-3.03,3.03):
            stack(x,y,13.2+1.8*layer,size=.86)
stack(-8.1,.2,20.4,12)
stack(8.1,-.7,20.4,-8)
assert len(bundles)==18 and len(master.data.loop_triangles)==22965
bpy.context.view_layer.update()
bpy.ops.object.select_all(action='SELECT')
assert all(o.select_get() for o in bundles)
bpy.context.view_layer.objects.active=bpy.data.objects['Body']
bpy.ops.file.make_paths_relative()
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Duffel_Drop.blend'),relative_remap=True)
bpy.ops.export_scene.gltf(filepath=str(out/'Duffel_Drop.glb'),export_format='GLB')
import json,struct
data=(out/'Duffel_Drop.glb').read_bytes()
doc=json.loads(data[20:20+struct.unpack_from('<I',data,12)[0]])
instances=[n['mesh'] for n in doc['nodes'] if 'CashStack' in n['name']]
assert len(instances)==18 and len(set(instances))==1, instances
# UE attaches the same Nanite mesh as an ISM. Do not bake another 413k triangles into the bag.
for obj in bundles:
    obj.select_set(False)
bpy.ops.object.convert(target='MESH')
bpy.ops.object.join()
obj=bpy.context.object
obj.name='SM_Duffel_Drop'
print('DROP',obj.dimensions[:],len(obj.data.loop_triangles),[s.name for s in obj.material_slots])
bpy.ops.export_scene.fbx(filepath=str(out/'SM_Duffel_Drop.fbx'),use_selection=True,bake_anim=False,mesh_smooth_type='FACE')
