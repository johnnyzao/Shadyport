import bpy, sys
from mathutils import Matrix
OUT=sys.argv[sys.argv.index('--')+1]
a=[o for o in bpy.data.objects if o.type=='ARMATURE'][0]; m=[o for o in bpy.data.objects if o.type=='MESH'][0]
b4=set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath='C:/Users/guiga/Projects/Shadyport/Assets/Characters/Models/Street/fbx/SK_Rua_F.fbx')
ref=[o for o in bpy.data.objects if o not in b4 and o.type=='ARMATURE'][0]
def rot(M): return M.to_quaternion().to_matrix().to_4x4()
Wref={b.name:rot(ref.matrix_world@b.matrix_local) for b in ref.data.bones}
chain=[]
def walk(b):
    chain.append(b.name)
    for c in b.children: walk(c)
for s in 'lr': walk(a.data.bones['clavicle_'+s])
bpy.context.view_layer.objects.active=a; bpy.ops.object.mode_set(mode='POSE')
worst=0
for n in chain:
    if n not in Wref: continue
    pb=a.pose.bones[n]; bpy.context.view_layer.update()
    head=(a.matrix_world@pb.matrix).to_translation()
    cur=rot(a.matrix_world@pb.matrix)
    worst=max(worst,cur.to_quaternion().rotation_difference(Wref[n].to_quaternion()).angle*57.3)
    pb.matrix=a.matrix_world.inverted()@(Matrix.Translation(head)@Wref[n]@Matrix.Diagonal(a.matrix_world.to_scale()).to_4x4())
bpy.context.view_layer.update()
print("RESTMATCH bones",len(chain),"max_turn_deg",round(worst,1))
bpy.ops.object.mode_set(mode='OBJECT')
for o in [o for o in bpy.data.objects if o not in b4]: bpy.data.objects.remove(o)
# bake the pose into the mesh, keep the weights, then make the pose the rest
bpy.context.view_layer.objects.active=m
mod=[md for md in m.modifiers if md.type=='ARMATURE'][0]
bpy.ops.object.modifier_copy(modifier=mod.name)
cp=m.modifiers[-1]; bpy.ops.object.modifier_move_to_index(modifier=cp.name,index=0); bpy.ops.object.modifier_apply(modifier=cp.name)
bpy.context.view_layer.objects.active=a; bpy.ops.object.mode_set(mode='POSE'); bpy.ops.pose.select_all(action='SELECT'); bpy.ops.pose.armature_apply(selected=False); bpy.ops.object.mode_set(mode='OBJECT')
bpy.ops.wm.save_as_mainfile(filepath=OUT)
