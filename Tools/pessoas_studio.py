from pathlib import Path
import bpy, math, sys
from mathutils import Vector
ROOT=Path(__file__).resolve().parents[1]
folder=ROOT/'.artifacts/human-shadyport'
def point(o,target):
    o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
def lamp(name,x,y,z,power,size,rgb):
    bpy.ops.object.light_add(type='AREA',location=(x,y,z))
    ob=bpy.context.object
    ob.data.energy=power
    ob.data.color=rgb
    ob.data.shape='DISK'
    ob.data.size=size
    point(ob,(0,0,1.48))
for name in ['Duarte','Leonor']:
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'Assets/Personagens/Modelos'/(name+'.blend')))
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.samples=15
    scene.cycles.max_bounces=3
    scene.cycles.use_denoising=True
    scene.render.image_settings.file_format='PNG'
    scene.world=bpy.data.worlds.new("Slate")
    scene.world.color=(.075,.114,.145)
    lamp('North',-1.6,-2.35,2.95,122,1.6,(1,.88,.76))
    lamp('Fill',1.8,-1.7,1.85,35,1.75,(.73,.85,1))
    lamp('Edge',.75,.95,2.32,42,.95,(.98,.92,.82))
    bpy.ops.object.camera_add()
    cam=scene.camera=bpy.context.object
    cam.data.lens=72
    rig=next(o for o in scene.objects if o.type=='ARMATURE')
    from mathutils import Matrix
    for side,sign in [('l',1),('r',-1)]:
        bone=rig.pose.bones['upperarm_'+side]
        M=bone.matrix.copy()
        p=M.to_translation()
        bone.matrix=Matrix.Translation(p)@Matrix.Rotation(sign*math.radians(26),4,'Y')@Matrix.Translation(-p)@M
    bpy.context.view_layer.update()
    for label,pos,aim,w,h in [('face',(.31,-.925,1.68),(0,-.045,1.605),820,930),('body',(.58,-4.05,1.24),(0,0,.9),680,1088)]:
        cam.location=pos; point(cam,aim)
        scene.render.resolution_x=w;scene.render.resolution_y=h
        scene.render.filepath=str(folder/(name+label+'.png'))
        bpy.ops.render.render(write_still=True)
