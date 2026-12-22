"""blender -b DrawerChest.blend -P cena.py -- out.png view open lod engine-samples"""
import bpy,sys,json,math
from mathutils import Vector
a=sys.argv[sys.argv.index('--')+1:]; out,view,op,lod=a[0],a[1],int(a[2]),int(a[3]); mode=a[4] if len(a)>4 else 'pbr'
s=bpy.context.scene
for o in s.objects:
    k=o.name.endswith(f'LOD{lod}'); o.hide_render=not k; o.hide_set(not k)
    if op and 'Drawer2' in o.name: o.location.x-=.3264
C=json.load(open('camera.json')); V=C.get(view) or C['pair']; cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); s.collection.objects.link(co); s.camera=co
cam.sensor_width=36; cam.lens=V['lens']; cam.shift_x=V.get('sx',0); cam.shift_y=V.get('sy',0); co.location=V['loc']
if 'rot' in V: co.rotation_euler=V['rot']
else: co.rotation_euler=(Vector(V['at'])-co.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.mesh.primitive_plane_add(size=200); g=bpy.data.materials.new('g'); g.use_nodes=True; g.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(.70,.70,.70,1); g.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.8; bpy.context.object.data.materials.append(g)
w=bpy.data.worlds.new('w'); s.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.86,.88,.9,1); w.node_tree.nodes['Background'].inputs[1].default_value=.80 if mode!='graze' else .12
def area(loc,size,e,at=(0,0,.45)):
    l=bpy.data.lights.new('l','AREA'); l.size=size; l.energy=e; o=bpy.data.objects.new('l',l); o.location=loc; o.rotation_euler=(Vector(at)-Vector(loc)).to_track_quat('-Z','Y').to_euler(); s.collection.objects.link(o)
if mode=='graze': area((-.5,3,.9),.4,90)
else: area((-2.2,1.6,2.8),1.6,75); area((-1.5,-2.6,1.6),2.4,14)
if mode=='clay':
    m=bpy.data.materials['M_HouseFurniture']; b=m.node_tree.nodes['Principled BSDF']
    for i in('Base Color','Roughness','Metallic','Normal'):
        for l in list(b.inputs[i].links): m.node_tree.links.remove(l)
    b.inputs['Base Color'].default_value=(.5,.5,.5,1); b.inputs['Roughness'].default_value=.5
s.render.engine='CYCLES'; s.cycles.samples=20; s.cycles.use_denoising=True
s.render.threads_mode='FIXED'; s.render.threads=5; s.cycles.max_bounces=5
s.view_settings.view_transform='Standard'; s.render.resolution_x,s.render.resolution_y=V.get('res',(1000,1000)); s.render.resolution_percentage=int(a[5]) if len(a)>5 else 60; s.render.filepath='//'+out; bpy.ops.render.render(write_still=True)
