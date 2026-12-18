import bpy
A='C:/Users/guiga/Projects/Shadyport/Assets/Equipamento/Armas/Northwind/'
bpy.ops.wm.open_mainfile(filepath=A+'Northwind.blend')
b=bpy.data.objects['Northwind_Body']; m=bpy.data.objects['Northwind_Magazine']
def sel(*obs):
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]
# parts glb (preview / Blender)
sel(b,m); bpy.ops.export_scene.gltf(filepath=A+'SM_Northwind_Parts.glb',use_selection=True,export_format='GLB',export_yup=True)
# parts fbx
bpy.ops.export_scene.fbx(filepath=A+'SM_Northwind_Parts.fbx',use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,add_leaf_bones=False,path_mode='COPY',embed_textures=True,mesh_smooth_type='FACE')
# joined single mesh (drop-in for the ReloadBake island split)
c1=b.copy(); c1.data=b.data.copy(); c2=m.copy(); c2.data=m.data.copy()
for c in (c1,c2): bpy.context.scene.collection.objects.link(c)
sel(c1,c2); bpy.ops.object.join(); c1.name='SM_Northwind'
bpy.ops.export_scene.fbx(filepath=A+'SM_Northwind.fbx',use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,add_leaf_bones=False,path_mode='COPY',embed_textures=True,mesh_smooth_type='FACE')
bpy.ops.export_scene.gltf(filepath=A+'SM_Northwind.glb',use_selection=True,export_format='GLB')
print('JOINED tris',sum(len(p.vertices)-2 for p in c1.data.polygons))
