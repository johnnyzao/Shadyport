"""Run from Blender 5.2 with Nilo.blend open. Writes a separate editable action."""
import bpy, math, sys, os
from math import sin,cos,pi,sqrt
from mathutils import Vector as V, Matrix as M, Quaternion as Q
s=bpy.context.scene
rig=next(o for o in s.objects if o.type=='ARMATURE')
bones=rig.pose.bones
root=os.path.dirname(bpy.data.filepath)
rig.animation_data_clear()
# The back strap runs from shoulder to bag, round the outside of the jacket.
path=[(-.282,.068,2.818),(-.273,.143,2.795),(-.233,.210,2.735),(-.168,.233,2.666),
      (-.066,.249,2.578),(.048,.248,2.48),(.155,.212,2.382),(.244,.160,2.312),
      (.305,.093,2.245),(.324,.006,2.188),(.331,-.096,2.113),(.34,-.165,2.067)]
points=[]
for i,xyz in enumerate(path):
    p=V(xyz)
    tangent=V(path[min(i+1,len(path)-1)])-V(path[max(0,i-1)])
    normal=V((p.x+.035,2.7*(p.y-.018),max(0,p.z-2.67)*4)).normalized()
    width=tangent.cross(normal).normalized()*.038
    for sign in (-1,1):points.append(p+sign*width)
mesh=bpy.data.meshes.new('Nylon')
mesh.from_pydata(points,[],[(i,i+1,i+3,i+2) for i in range(0,len(points)-2,2)])
web=bpy.data.objects.new('Alça dorsal',mesh)
s.collection.objects.link(web)
mesh.materials.append(next(m for m in bpy.data.materials if 'nylon' in m.name))
web.modifiers.new('Curvatura','SUBSURF').render_levels=2
web.modifiers.new('Espessura','SOLIDIFY').thickness=.009
web.modifiers.new('Orla','BEVEL').width=.003
bpy.context.view_layer.update()
web.parent=rig
web.parent_type='BONE'
web.parent_bone='chest'
web.matrix_world=M.Identity(4)
# Separate rigid stitches would float away from the flexing trouser legs.
for o in s.objects:
    if o.name.startswith(('Calças • costura lateral','Calças • pesponto superior','Calças • pesponto inferior','Casaco • pesponto das mangas')):
        o.hide_render=True
        o.hide_set(True)
pivot=bpy.data.objects.new('Eixo de apresentação',None)
s.collection.objects.link(pivot)
rig.parent=pivot
def rot(x=0,y=0,z=0):
    return Q((0,0,1),math.radians(z))@Q((0,1,0),math.radians(y))@Q((1,0,0),math.radians(x))
def orient(name,q):
    b=bones[name]
    a=b.bone.matrix_local.to_quaternion()
    up=world[b.parent.name] if b.parent else Q()
    b.rotation_mode='QUATERNION'
    b.rotation_quaternion=a.inverted()@up.inverted()@q@a
    b.keyframe_insert(data_path='rotation_quaternion',frame=frame,group=name)
    world[name]=q
def arc(t,knots):
    for (a,x,dx),(b,y,dy) in zip(knots,knots[1:]):
        if t<=b:
            r=(t-a)/(b-a)
            return x+(y-x)*r*r*(3-2*r)+(b-a)*r*(1-r)*(dx*(1-r)-dy*r)
sole={}
dg=bpy.context.evaluated_depsgraph_get()
for side in ('L','R'):
    shoe=next(o for o in s.objects if o.name.endswith(' sola '+side))
    ankle=bones['foot.'+side].bone.head_local
    sole[side]=[shoe.matrix_world@v.co-ankle for v in shoe.evaluated_get(dg).data.vertices]
for frame in range(1,26):
    t=(frame-1)/24
    u=t*2*pi
    world={'root':Q()}
    pelvis=bones['pelvis']
    move=V((.042*sin(u-.25),0,-.077-.030*cos(2*u-.67)))
    pelvis.location=pelvis.bone.matrix_local.to_quaternion().inverted()@move
    pelvis.keyframe_insert(data_path='location',frame=frame,group='pelvis')
    hp=rot(0,2.1*sin(u),-5*cos(u))
    orient('pelvis',hp)
    orient('spine',rot(1,-1.2*sin(u),-1*cos(u)))
    chest=rot(3.1+.8*cos(2*u),-2*sin(u),5.5*cos(u-.16))
    orient('chest',chest)
    orient('neck',rot(1.3,-1*sin(u),2*cos(u)))
    orient('head',rot(-.8+.65*cos(2*u-.45),-.65*sin(u),.75*cos(u)))
    for k,sg in [('L',1),('R',-1)]:
        h=(t+(0 if sg==1 else .5))%1
        top=bones['thigh.'+k].bone
        low=bones['shin.'+k].bone
        A=pelvis.bone.head_local+move+hp@(top.head_local-pelvis.bone.head_local)
        y=arc(h,[(0,-.445,1.63),(.54,.435,1.63),(.64,.513,0),(.965,-.473,0),(1,-.445,1.63)])
        tilt=arc(h,[(0,10,-55),(.115,0,0),(.435,0,0),(.62,-37,-20),(.84,0,155),(.952,12,0),(1,10,-55)])
        foot=rot(-tilt,0,-sg*2)
        lift=.137*max(0,sin(pi*(h-.55)/.45))**2 if h>.55 else 0
        # Rotate about the heel at landing and the metatarsal at push-off.
        z=.1412-min((foot@v).z for v in sole[k])+lift
        C=V((sg*(.151+.033*lift/.137),y,z))
        vec=C-A
        axis=vec.normalized()
        d=min(vec.length,top.length+low.length-.001)
        proj=(top.length**2-low.length**2+d*d)/(2*d)
        pole=V((sg*.105,-1,0))
        K=A+axis*proj+(pole-axis*pole.dot(axis)).normalized()*sqrt(max(0,top.length**2-proj**2))
        orient('thigh.'+k,(top.tail_local-top.head_local).rotation_difference(K-A))
        orient('shin.'+k,(low.tail_local-low.head_local).rotation_difference(A+d*axis-K))
        orient('foot.'+k,foot)
    orient('upper_arm.R',chest@rot(-15*cos(u-.24),-7,0))
    orient('forearm.R',chest@rot(-17*cos(u-.36)-6,-5,0))
    orient('upper_arm.L',chest@rot(.64*cos(u-.14),0,0))
    orient('forearm.L',chest@rot(.48*cos(u-.26),0,0))
rig.animation_data.action.name='Marcha | 24 fotogramas | no lugar'
rig['Pose']='Ciclo de marcha no lugar. Os fotogramas 1 e 25 coincidem.'
s.frame_start=1;s.frame_end=24;s.render.fps=24;s.frame_set(7)
s.camera=next(o for o in s.objects if o.type=='CAMERA' and o.name.startswith('01'))
s.camera.data.ortho_scale=4.18
s.render.resolution_x=800;s.render.resolution_y=900;s.render.resolution_percentage=100
s.render.filepath='//Marcha-'
bpy.context.preferences.filepaths.save_version=0
if '--check' not in sys.argv:bpy.ops.wm.save_as_mainfile(filepath=os.path.join(root,'Nilo-Marcha.blend'),compress=True)
try:
    prefs=bpy.context.preferences.addons['cycles'].preferences;prefs.compute_device_type='OPTIX';prefs.get_devices()
    for dev in prefs.devices:dev.use=dev.type=='OPTIX'
    if any(d.use for d in prefs.devices):s.cycles.device='GPU'
except Exception: pass
s.cycles.samples=4;s.cycles.max_bounces=2;s.cycles.use_denoising=True
s.render.use_persistent_data=True
def camera(a):
    pivot.rotation_euler.z=-a-.55
    a=-.55
    s.camera.location=(11*sin(a),-11*cos(a),3.25)
    s.camera.rotation_euler=(math.atan2(11,1.39),0,a)
if '--check' in sys.argv:
    s.render.resolution_percentage=55
    for i,angle in [(1,-.7),(7,-1.45),(13,2.5)]:
        s.frame_set(i);camera(angle);s.render.filepath=os.path.join(root,'.teste%d.png'%i);bpy.ops.render.render(write_still=True)
elif '--filme' in sys.argv:
    if hasattr(s.render.image_settings,'media_type'): s.render.image_settings.media_type='VIDEO'
    s.render.image_settings.file_format='FFMPEG'
    s.render.ffmpeg.format='MPEG4';s.render.ffmpeg.codec='H264';s.render.ffmpeg.constant_rate_factor='HIGH'
    s.render.resolution_percentage=80
    for i in range(1,74):
        camera(-.55-2*pi*(i-1)/72)
        pivot.keyframe_insert(data_path='rotation_euler',frame=i)
    # A cyclic strip repeats the native 24-frame walk while the camera orbits.
    a=rig.animation_data
    act=a.action
    slot=a.action_slot
    a.action=None
    strip=a.nla_tracks.new().strips.new('Marcha',1,act)
    strip.action_slot=slot;strip.repeat=3
    s.frame_end=72;s.render.filepath=os.path.join(root,'Nilo-360.mp4')
    if '--validar' not in sys.argv:bpy.ops.render.render(animation=True)
