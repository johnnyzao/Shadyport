import bpy, math, mathutils, sys, os
a=sys.argv[sys.argv.index('--')+1:]
src,out,which=a[0],a[1],a[2]   # which: spin|actions
os.makedirs(out,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
if src.endswith('.blend'):
    with bpy.data.libraries.load(src) as (df,dt): dt.objects=[n for n in df.objects]
    obs=[o for o in dt.objects if o]
    for o in obs: s.collection.objects.link(o)
else:
    bpy.ops.import_scene.gltf(filepath=src); obs=[o for o in s.objects if o.type=='MESH']
    for o in obs:
        o.data.transform(mathutils.Matrix.Rotation(math.pi,4,'Z')@o.matrix_world); o.matrix_world=mathutils.Matrix.Identity(4); o.parent=None
    for o in list(s.objects):
        if o.type!='MESH': bpy.data.objects.remove(o)
V=[o.matrix_world@v.co for o in obs for v in o.data.vertices]
mn=mathutils.Vector([min(v[i] for v in V) for i in range(3)]); mx=mathutils.Vector([max(v[i] for v in V) for i in range(3)])
ctr=(mn+mx)/2; L=(mx-mn).x
root=bpy.data.objects.new('root',None); s.collection.objects.link(root)
for o in obs: o.parent=root; o.matrix_parent_inverse=mathutils.Matrix.Translation(-ctr)
s.render.engine='BLENDER_EEVEE_NEXT' if 'BLENDER_EEVEE_NEXT' in [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items] else 'BLENDER_EEVEE'
s.render.film_transparent=True
s.render.resolution_x=1400; s.render.resolution_y=700
s.render.image_settings.file_format='WEBP'; s.render.image_settings.color_mode='RGBA'; s.render.image_settings.quality=88
s.view_settings.view_transform='AgX'; s.view_settings.look='AgX - Medium High Contrast'; s.view_settings.exposure=-0.3
w=bpy.data.worlds.new('w'); s.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(0.75,0.77,0.75,1); w.node_tree.nodes['Background'].inputs[1].default_value=0.25
def light(n,loc,e,size):
    l=bpy.data.objects.new(n,bpy.data.lights.new(n,'AREA')); l.data.energy=e; l.data.size=size; s.collection.objects.link(l)
    l.location=loc; l.rotation_euler=(-mathutils.Vector(loc)).to_track_quat('-Z','Y').to_euler()
light('key',(1.2,1.6,1.8),110,1.5); light('fill',(-1.6,1.2,0.4),35,2.0); light('rim',(-0.6,-1.8,1.2),90,1.2); light('top',(0,0,2.4),30,2.5)
cam=bpy.data.objects.new('cam',bpy.data.cameras.new('cam')); s.collection.objects.link(cam); s.camera=cam
cam.data.lens=60
D=L*2.35
def look(el,az=0):
    e=math.radians(el); cam.location=(0,D*math.cos(e),D*math.sin(e)); cam.rotation_euler=(-mathutils.Vector(cam.location)).to_track_quat('-Z','Y').to_euler()
def shot(path): s.render.filepath=path; bpy.ops.render.render(write_still=True)
if which=='spin':
    look(14)
    for f in range(48):
        root.rotation_euler=(0,0,math.radians(-f*7.5+45)); shot(f'{out}/{f}.webp')
    root.rotation_euler=(0,0,0); look(0); shot(f'{out}/48.webp')
    cam.location=(0,0.0001,D); cam.rotation_euler=(0,0,math.pi); shot(f'{out}/49.webp')
    sm=1400; s.render.resolution_x=480; s.render.resolution_y=240; look(14); root.rotation_euler=(0,0,math.radians(22.5)); shot(f'{out}/thumb.webp')
else:
    look(4); root.rotation_euler=(0,0,math.radians(8))
    mag=[o for o in obs if 'Magazine' in o.name][0]
    mv=[v.co for v in mag.data.vertices]; mc=mathutils.Vector([(min(v[i] for v in mv)+max(v[i] for v in mv))/2 for i in range(3)])
    # mag pivot empty at its bbox centre (ReloadBake pivot)
    piv=bpy.data.objects.new('piv',None); s.collection.objects.link(piv); piv.parent=root; piv.matrix_parent_inverse=mathutils.Matrix.Translation(-ctr); piv.location=mc
    mag.parent=piv; mag.matrix_parent_inverse=mathutils.Matrix.Translation(-mc)@mathutils.Matrix.Translation(-ctr).inverted()@mathutils.Matrix.Translation(-ctr)
    mag.matrix_parent_inverse=mathutils.Matrix.Translation(-mc)
    sm=lambda x0,x1,t: (lambda u:u*u*(3-2*u))(min(1,max(0,(t-x0)/(x1-x0))))
    R=1.32; N=round(R*24)+1
    for f in (range(N) if 'noreload' not in a else []):
        t=f/(N-1)
        off=mathutils.Vector((0,0,0)); rot=(0,0,0); hid=False
        if t<.23:
            p=sm(.10,.23,t); off=mathutils.Vector((4.5,11,-0.6))*p*0.01; rot=(0,math.radians(5*p),0)
        elif t<.38: hid=True
        else:
            l=1-sm(.47,.71,t); off=mathutils.Vector((7,13,-2.8))*l*0.01; rot=(math.radians(-5*l),math.radians(8*l),math.radians(-12*l))
        piv.location=mc+off; piv.rotation_euler=rot; mag.hide_render=hid
        shot(f'{out}/recarga_{f:02d}.webp')
    mag.hide_render=False; piv.location=mc; piv.rotation_euler=(0,0,0)
    # muzzle flash card at the muzzle
    mz=max((v for o in obs for v in [ (o.matrix_world@vv.co) for vv in o.data.vertices]),key=lambda v:v.x)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.035,location=(0,0,0)); fl=bpy.context.object
    fl.parent=root; fl.matrix_parent_inverse=mathutils.Matrix.Translation(-ctr); fl.location=(mx.x+0.03,0,mz.z if False else ctr.z+0.0); 
    # place at bore height: average z of verts within 2cm of muzzle
    bz=[vv.co.z for o in obs for vv in o.data.vertices if vv.co.x>mx.x-0.02]
    fl.location=(mx.x+0.035,0,sum(bz)/len(bz)); fl.scale=(1.6,0.7,0.7)
    m=bpy.data.materials.new('flash'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear()
    e=nt.nodes.new('ShaderNodeEmission'); e.inputs[0].default_value=(1,0.62,0.25,1); e.inputs[1].default_value=40
    o2=nt.nodes.new('ShaderNodeOutputMaterial'); nt.links.new(e.outputs[0],o2.inputs[0]); fl.data.materials.append(m)
    # fire: 8 frames @24fps, recoil 3.0 deg (RecoilPitch), recover over .13 s
    base_rot=root.rotation_euler.copy()
    for f in range(8):
        k=[0,1,.75,.45,.22,.08,0,0][f]
        root.rotation_euler=(base_rot.x,base_rot.y-math.radians(3.0)*k,base_rot.z)
        root.location=(-0.012*k*math.cos(math.radians(8)),-0.012*k*math.sin(math.radians(8))*-1,0)
        fl.hide_render= f!=1
        shot(f'{out}/disparo_{f:02d}.webp')
    fl.hide_render=True
    for f in range(4):
        k=[0,.15,.05,0][f]; root.rotation_euler=(base_rot.x,base_rot.y-math.radians(3.0)*k*.3,base_rot.z); root.location=(0,0,0)
        shot(f'{out}/vazio_{f:02d}.webp')
