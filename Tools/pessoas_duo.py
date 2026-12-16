"""Produce a paired, clothed portrait straight from the rigged game meshes."""
import bpy, math
from mathutils import Vector, Matrix
from pathlib import Path
root=Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
for name,x,depth,angle,turn in [('Duarte',-.211,.075,22.,-14.),('Leonor',.218,-.10,-26.,14.)]:
    with bpy.data.libraries.load(str(root/'Assets/Personagens/Modelos'/(name+'.blend'))) as (src,dst):
        dst.objects=src.objects
    for ob in dst.objects:
        scene.collection.objects.link(ob)
    arm=next(ob for ob in dst.objects if ob.type=='ARMATURE')
    arm.location=(x,depth,0 if name=='Duarte' else -.028)
    arm.rotation_euler.z=math.radians(angle)
    for side,sign in [('l',1),('r',-1)]:
        bone=arm.pose.bones['upperarm_'+side]
        M=bone.matrix.copy(); p=M.to_translation()
        bone.matrix=Matrix.Translation(p)@Matrix.Rotation(sign*math.radians(24),4,'Y')@Matrix.Translation(-p)@M
    bone=arm.pose.bones['head']
    M=bone.matrix.copy(); p=M.to_translation()
    bone.matrix=Matrix.Translation(p)@Matrix.Rotation(math.radians(turn),4,'Z')@Matrix.Rotation(math.radians(-3),4,'X')@Matrix.Translation(-p)@M
    bpy.context.view_layer.update()
def orientation(target):
    o=bpy.context.object
    o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
def lamp(position,power,size,rgb):
    bpy.ops.object.light_add(type='AREA',location=position)
    ob=bpy.context.object
    ob.data.energy=power
    ob.data.color=rgb
    ob.data.shape='DISK'
    ob.data.size=size
    orientation((0,0,1.56))
scene.render.engine='CYCLES'
scene.cycles.samples=20
scene.cycles.max_bounces=4
scene.cycles.use_denoising=True
scene.render.image_settings.file_format='PNG'
scene.world=bpy.data.worlds.new("Fog")
scene.world.color=(.045,.07,.095)
lamp((-.94,-1.62,2.38),67,.93,(1,.82,.67))
lamp((1.1,-1.5,1.8),26,1.0,(.72,.87,1))
lamp((1.2,.62,2.42),73,.68,(.81,.94,1))
lamp((-1.4,.51,1.95),38,.85,(1,.67,.40))
bpy.ops.object.camera_add(location=(0,-2.24,1.655))
cam=scene.camera=bpy.context.object
cam.data.lens=76
orientation((0,0,1.576))
scene.render.resolution_x=1440
scene.render.resolution_y=900
scene.render.filepath=str(root/'.artifacts/human-shadyport/Duarte-Leonor.png')
bpy.ops.render.render(write_still=True)
