import bpy, sys
OUT=sys.argv[sys.argv.index('--')+1]
print("UNITS",bpy.context.scene.unit_settings.system,bpy.context.scene.unit_settings.scale_length)
for o in bpy.data.objects: o.select_set(o.type in('ARMATURE','MESH'))
bpy.ops.export_scene.fbx(filepath=OUT,use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE',
    use_armature_deform_only=False,use_mesh_modifiers=False,axis_forward='-Z',axis_up='Y',path_mode='STRIP')
