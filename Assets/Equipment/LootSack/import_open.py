"""Import the light open sack: -run=pythonscript -script=<this file>. It uses the material of the tied sack, so no renderer is needed."""
from pathlib import Path
import unreal as ue

SRC = Path(__file__).resolve().parent
FOLDER, NAME = '/Game/Shadyport/Equipment/LootSack', 'SM_LootSack_Open'
ui = ue.FbxImportUI()
for k, v in dict(automated_import_should_detect_type=False, mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH, import_materials=False,
                 import_textures=False, import_as_skeletal=False, import_animations=False).items():
    ui.set_editor_property(k, v)
data = ui.get_editor_property('static_mesh_import_data')
for k, v in dict(combine_meshes=True, auto_generate_collision=False, build_nanite=False,
                 normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
    data.set_editor_property(k, v)
task = ue.AssetImportTask()
for k, v in dict(filename=str(SRC / f'{NAME}.fbx'), destination_path=FOLDER, destination_name=NAME, automated=True, save=False,
                 replace_existing=True, replace_existing_settings=True, options=ui).items():
    task.set_editor_property(k, v)
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
sack = ue.EditorAssetLibrary.load_asset(f'{FOLDER}/{NAME}')
assert sack
nanite = sack.get_editor_property('nanite_settings')
nanite.set_editor_property('enabled', False)
sack.set_editor_property('nanite_settings', nanite)
material = ue.EditorAssetLibrary.load_asset(f'{FOLDER}/M_LootSack')
assert material
sack.set_material(0, material)
assert sack.get_num_triangles(0) == 384, sack.get_num_triangles(0)
box = sack.get_bounding_box()
assert -31 < box.min.z < -28 and 0 <= box.max.z < 2 and 20 < box.max.x - box.min.x < 24, box
assert ue.EditorAssetLibrary.save_loaded_asset(sack, only_if_is_dirty=False)
ue.log(f'OPEN_SACK PASS {box}')
