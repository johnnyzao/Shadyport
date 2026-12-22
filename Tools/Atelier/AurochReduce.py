"""Run in Blender. Weld the dense shell before reduction, keeping corner UVs."""
import bpy
from pathlib import Path
root=Path('Assets/Vehicles/Auroch').resolve()
out=Path('output/auroch-fase2').resolve()
out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(root/'Auroch-original.glb'),import_shading='SMOOTH')
o=bpy.context.object
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.mesh.remove_doubles(threshold=0.000002)
bpy.ops.object.mode_set(mode='OBJECT')
for lod,count in enumerate((33500,16000,7700)):
    m=o.modifiers.new('Reduction','DECIMATE')
    m.ratio=count/len(o.data.polygons)
    bpy.ops.object.modifier_apply(modifier=m.name)
    bpy.ops.export_scene.gltf(filepath=str(out/f'raw{lod}.glb'),export_yup=True)

