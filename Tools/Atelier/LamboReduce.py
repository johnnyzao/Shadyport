import bpy,os
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=os.path.abspath('Assets/Veiculos/Lambo/Original.glb'),import_shading='SMOOTH')
o=bpy.context.object
print(o.dimensions,flush=True)
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
# Stitch coincident UV islands before decimation. Blender keeps UVs per
# loop, so adjacent atlas islands share a single geometric boundary.
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.mesh.remove_doubles(threshold=0.000002)
bpy.ops.object.mode_set(mode='OBJECT')
m=o.modifiers.new('LOD0','DECIMATE');m.ratio=63400/len(o.data.polygons)
bpy.ops.object.modifier_apply(modifier=m.name)
bpy.ops.export_scene.gltf(filepath=os.path.abspath('Assets/Veiculos/Lambo/LamboLOD0.glb'),export_yup=True)
