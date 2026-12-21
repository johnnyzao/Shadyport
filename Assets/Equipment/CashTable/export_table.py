"""blender -b --factory-startup --python-exit-code 1 -P export_table.py : FBX e mapas da pilha."""
import bpy
from pathlib import Path
H = Path(__file__).resolve().parent

def abre(nome):
    bpy.ops.wm.open_mainfile(filepath=str(H / f'{nome}.blend'))

def fbx(nome):
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.export_scene.fbx(filepath=str(H / f'{nome}.fbx'), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE',
                             use_tspace=True, bake_anim=False, add_leaf_bones=False, axis_forward='-Z', axis_up='Y')

abre('SM_MesaDinheiro')
ms = [o for o in bpy.data.objects if o.type == 'MESH']
bpy.ops.object.select_all(action='DESELECT')
for o in ms: o.select_set(True)
bpy.context.view_layer.objects.active = ms[0]
bpy.ops.object.join()
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
bpy.context.object.name = bpy.context.object.data.name = 'SM_MesaDinheiro'
fbx('SM_MesaDinheiro')

abre('SM_CashBrick')
for s in ('BaseColor', 'Normal', 'Roughness'):
    im = bpy.data.images['T_CashBrick_'+s]
    im.filepath_raw = str(H / f'T_CashBrick_{s}.png'); im.file_format = 'PNG'; im.save()
fbx('SM_CashBrick')
