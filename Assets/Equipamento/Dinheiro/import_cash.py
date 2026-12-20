"""Import the complete cash stack with Nanite and paper PBR maps."""
from pathlib import Path
import unreal as ue

HERE = Path(__file__).resolve().parent
SRC = HERE  # malha original do Tripo, sem retopologia
FOLDER = '/Game/Shadyport/Equipamento/Dinheiro'
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
LIB = ue.EditorAssetLibrary
EDIT = ue.MaterialEditingLibrary
def ingest(file, destination, name, options=None):
    task = ue.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path=destination, destination_name=name, automated=True,
                     save=False, replace_existing=True, replace_existing_settings=True).items():
        task.set_editor_property(k, v)
    if options: task.set_editor_property('options', options)
    TOOLS.import_asset_tasks([task])
    obj = LIB.load_asset(f'{destination}/{name}')
    if not obj: raise RuntimeError(f'Import failed: {file} -> {destination}/{name}')
    return obj


def save(asset):
    if not LIB.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError('Save failed: ' + asset.get_path_name())


def texture(stem, name, srgb, compression, flip=False):
    tex = ingest(SRC / f'T_CashStack_{stem}.png', FOLDER, name)  # texturas do Tripo, tal como vêm
    tex.set_editor_property('srgb', srgb)
    tex.set_editor_property('compression_settings', compression)
    if flip: tex.set_editor_property('flip_green_channel', True)  # glTF (OpenGL) -> Unreal (DirectX)
    save(tex)
    return tex


def material(color, normal, rm):
    key, path = 'M_CashStack', f'{FOLDER}/M_CashStack'
    mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(
        key, FOLDER, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)

    def sample(tex, kind, y):
        n = EDIT.create_material_expression(mat, ue.MaterialExpressionTextureSample, -600, y)
        n.set_editor_property('texture', tex)
        n.set_editor_property('sampler_type', kind)
        return n
    c = sample(color, ue.MaterialSamplerType.SAMPLERTYPE_COLOR, -300)
    n = sample(normal, ue.MaterialSamplerType.SAMPLERTYPE_NORMAL, 0)
    m = sample(rm, ue.MaterialSamplerType.SAMPLERTYPE_MASKS, 300)
    assert EDIT.connect_material_property(c, 'RGB', ue.MaterialProperty.MP_BASE_COLOR)
    assert EDIT.connect_material_property(n, 'RGB', ue.MaterialProperty.MP_NORMAL)
    assert EDIT.connect_material_property(m, 'G', ue.MaterialProperty.MP_ROUGHNESS)
    assert EDIT.connect_material_property(m, 'B', ue.MaterialProperty.MP_METALLIC)
    mat.set_editor_property('used_with_instanced_static_meshes', True)
    save(mat)
    return mat



def mesh(stem, mat):
    s = ue.FbxImportUI()
    s.set_editor_property('automated_import_should_detect_type', False)
    s.set_editor_property('mesh_type_to_import', ue.FBXImportType.FBXIT_STATIC_MESH)
    for k in ('import_materials', 'import_textures', 'import_as_skeletal', 'import_animations'):
        s.set_editor_property(k, False)
    d = s.get_editor_property('static_mesh_import_data')
    d.set_editor_property('combine_meshes', True)
    d.set_editor_property('auto_generate_collision', True)
    d.set_editor_property('normal_import_method', ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    d.set_editor_property('build_nanite', True)
    sm = ingest(SRC / f'{stem}.fbx', FOLDER, stem, s)
    nanite = sm.get_editor_property('nanite_settings')
    nanite.set_editor_property('enabled', True)
    sm.set_editor_property('nanite_settings', nanite)
    for i in range(len(sm.get_editor_property('static_materials'))):
        sm.set_material(i, mat)
    save(sm)
    b = sm.get_bounding_box()
    ue.log(f'CASH_MESH {stem} nanite={sm.get_editor_property("nanite_settings").enabled} tris={sm.get_num_triangles(0)} min=({b.min.x:.2f},{b.min.y:.2f},{b.min.z:.2f}) '
           f'max=({b.max.x:.2f},{b.max.y:.2f},{b.max.z:.2f})')
    return sm


mat = material(texture('BaseColor', 'T_CashStack_BaseColor', True, ue.TextureCompressionSettings.TC_DEFAULT),
                   texture('Normal', 'T_CashStack_Normal', False, ue.TextureCompressionSettings.TC_NORMALMAP, flip=True),
               texture('RM', 'T_CashStack_RM', False, ue.TextureCompressionSettings.TC_MASKS))
sm = mesh('SM_CashStack', mat)
box = sm.get_bounding_box()
for actual, target in zip((box.min.x, box.min.y, box.min.z, box.max.x, box.max.y, box.max.z),
                          (-7.5, -3.5, 0, 7.5, 3.5, 1.8)):
    assert abs(actual - target) < .02, (actual, target)
assert sm.get_editor_property('nanite_settings').enabled and sm.get_material(0) == mat
ue.log('CASH_IMPORT PASS')
