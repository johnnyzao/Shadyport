import bpy, sys
from mathutils import Matrix, Vector
OUT=sys.argv[sys.argv.index('--')+1]; FR=int(sys.argv[sys.argv.index('--')+2])
ours=[o for o in bpy.data.objects if o.type=='ARMATURE'][0]; mesh=[o for o in bpy.data.objects if o.type=='MESH'][0]
before=set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=r'C:/Users/guiga/Projects/Shadyport/output/conceito-personagens/tripo_femea_h35/rig_maos/MM_Idle.fbx')
manny=[o for o in bpy.data.objects if o not in before and o.type=='ARMATURE'][0]
for o in bpy.data.objects:
    if o not in before and o.type=='MESH': o.hide_render=True
act=manny.animation_data.action; bpy.context.scene.frame_set(FR)
print("ACTION",act.name,act.frame_range,"manny scale",tuple(manny.scale))
def world(obj,pb): return obj.matrix_world@pb.matrix
def restworld(obj,b): return obj.matrix_world@b.matrix_local
order=[]
def walk(b):
    order.append(b.name)
    for c in b.children: walk(c)
for b0 in ours.data.bones:
    if b0.parent is None: walk(b0)
Ow={}
for n in order:
    b=ours.data.bones[n]
    if n not in manny.pose.bones: Ow[n]=(Ow[b.parent.name] if b.parent else ours.matrix_world)@((restworld(ours,b.parent).inverted() if b.parent else ours.matrix_world.inverted())@restworld(ours,b)); continue
    mp=manny.pose.bones[n]
    Mw=world(manny,mp); Mpar=world(manny,mp.parent) if mp.parent else manny.matrix_world
    L=Mpar.inverted()@Mw
    if b.parent:
        R=restworld(ours,b.parent).inverted()@restworld(ours,b)
        Ow[n]=Ow[b.parent.name]@(Matrix.Translation(R.to_translation())@L.to_quaternion().to_matrix().to_4x4())
    else:
        Ow[n]=ours.matrix_world@(Matrix.Translation(L.to_translation())@L.to_quaternion().to_matrix().to_4x4())
for n in order:
    ours.pose.bones[n].matrix=ours.matrix_world.inverted()@Ow[n]
    bpy.context.view_layer.update()
manny.hide_render=True
sc=bpy.context.scene; sc.render.engine='BLENDER_WORKBENCH'; sc.display.shading.light='STUDIO'; sc.render.resolution_x=1000; sc.render.resolution_y=1000
cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); sc.collection.objects.link(co); sc.camera=co; cam.type='ORTHO'
hl=ours.matrix_world@ours.pose.bones['hand_l'].head; hr=ours.matrix_world@ours.pose.bones['hand_r'].head
for name,loc,tgt,osz in (('body',(0,-3,0.95),(0,0,0.95),1.95),('hl',tuple(hl+Vector((0.25,-1,-0.06))),tuple(hl+Vector((0,0,-0.06))),0.32),('hr',tuple(hr+Vector((-0.25,-1,-0.06))),tuple(hr+Vector((0,0,-0.06))),0.32),('hl_out',tuple(hl+Vector((1,0,-0.06))),tuple(hl+Vector((0,0,-0.06))),0.32)):
    co.location=loc; cam.ortho_scale=osz; co.rotation_mode='QUATERNION'; co.rotation_quaternion=(Vector(tgt)-Vector(loc)).to_track_quat('-Z','Y')
    sc.render.filepath=f"{OUT}_{name}.png"; bpy.ops.render.render(write_still=True)
def wp(o,n): return o.matrix_world@o.pose.bones[n].head
for a,b in (('upperarm_l','lowerarm_l'),('lowerarm_l','hand_l'),('hand_l','middle_01_l'),('clavicle_l','upperarm_l'),('thigh_l','calf_l')):
    d1=(wp(ours,b)-wp(ours,a)).normalized(); d2=(wp(manny,b)-wp(manny,a)).normalized()
    print("DIR",a,round(d1.angle(d2)*57.3,1),tuple(round(x,2) for x in d1),tuple(round(x,2) for x in d2))
