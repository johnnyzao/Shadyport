"""Import the loot sack: -run=pythonscript -script=<this file>. Destination /Game/Shadyport/Equipment/LootSack."""
from pathlib import Path
import unreal as ue

SRC = Path(__file__).resolve().parent
FOLDER = '/Game/Shadyport/Equipment/LootSack'
TOOLS, LIB, EDIT = ue.AssetToolsHelpers.get_asset_tools(), ue.EditorAssetLibrary, ue.MaterialEditingLibrary


def ingest(file, name, options=None):
    task = ue.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path=FOLDER, destination_name=name, automated=True,
                     save=False, replace_existing=True, replace_existing_settings=True).items():
        task.set_editor_property(k, v)
    if options:
        task.set_editor_property('options', options)
    TOOLS.import_asset_tasks([task])
    asset = LIB.load_asset(f'{FOLDER}/{name}')
    assert asset, name
    return asset


def save(asset):
    assert LIB.save_loaded_asset(asset, only_if_is_dirty=False), asset.get_path_name()


path = f'{FOLDER}/M_LootSack'
mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset('M_LootSack', FOLDER, ue.Material, ue.MaterialFactoryNew())
EDIT.delete_all_material_expressions(mat)
C, S, P = ue.TextureCompressionSettings, ue.MaterialSamplerType, ue.MaterialProperty
for row, (stem, srgb, packing, kind) in enumerate((
        ('BaseColor', True, C.TC_DEFAULT, S.SAMPLERTYPE_COLOR), ('Normal', False, C.TC_NORMALMAP, S.SAMPLERTYPE_NORMAL),
        ('RM', False, C.TC_MASKS, S.SAMPLERTYPE_MASKS))):
    tex = ingest(SRC / f'T_LootSack_{stem}.png', f'T_LootSack_{stem}')
    tex.set_editor_property('srgb', srgb)
    tex.set_editor_property('compression_settings', packing)
    tex.set_editor_property('flip_green_channel', stem == 'Normal')  # OpenGL -> DirectX, once
    save(tex)
    node = EDIT.create_material_expression(mat, ue.MaterialExpressionTextureSample, -600, row * 300)
    node.set_editor_property('texture', tex)
    node.set_editor_property('sampler_type', kind)
    for pin, target in {'BaseColor': [('RGB', P.MP_BASE_COLOR)], 'Normal': [('RGB', P.MP_NORMAL)],
                        'RM': [('G', P.MP_ROUGHNESS), ('B', P.MP_METALLIC)]}[stem]:
        assert EDIT.connect_material_property(node, pin, target)
EDIT.recompile_material(mat)
save(mat)
ui = ue.FbxImportUI()
for k, v in dict(automated_import_should_detect_type=False, mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH, import_materials=False,
                 import_textures=False, import_as_skeletal=False, import_animations=False).items():
    ui.set_editor_property(k, v)
data = ui.get_editor_property('static_mesh_import_data')
for k, v in dict(combine_meshes=True, auto_generate_collision=False, build_nanite=True,
                 normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
    data.set_editor_property(k, v)
sack = ingest(SRC / 'SM_LootSack.fbx', 'SM_LootSack', ui)
nanite = sack.get_editor_property('nanite_settings')
nanite.set_editor_property('enabled', True)
sack.set_editor_property('nanite_settings', nanite)
sack.set_material(0, mat)
save(sack)
box = sack.get_bounding_box()
size = [box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z]
assert all(abs(a - b) < .1 for a, b in zip(size, (16.08, 15.63, 20.1))), size
ue.log(f'LOOT_SACK PASS {size}')
