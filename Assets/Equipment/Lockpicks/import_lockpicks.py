"""UnrealEditor-Cmd -run=pythonscript: the pick, the tension wrench and the broken pick in /Game/Shadyport/Equipment/Lockpicks."""
from pathlib import Path
import unreal as ue

SRC = Path(__file__).resolve().parent
FOLDER = '/Game/Shadyport/Equipment/Lockpicks'
TOOLS, LIB, EDIT, MP = ue.AssetToolsHelpers.get_asset_tools(), ue.EditorAssetLibrary, ue.MaterialEditingLibrary, ue.MaterialProperty


def bring(source, name, options=None):
    t = ue.AssetImportTask()
    for k, x in dict(filename=str(SRC / source), destination_path=FOLDER, destination_name=name, options=options, automated=True, save=False, replace_existing=True).items(): t.set_editor_property(k, x)
    TOOLS.import_asset_tasks([t])
    a = LIB.load_asset(f'{FOLDER}/{name}'); assert a, name
    return a


def save(a): assert LIB.save_loaded_asset(a, only_if_is_dirty=False), a.get_path_name()


ue.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
maps = {}
for name in ('BaseColor', 'Normal', 'ORM'):
    t = maps[name] = bring(f'T_Lockpick_{name}.png', f'T_Lockpick_{name}')
    t.set_editor_property('srgb', name == 'BaseColor')
    t.set_editor_property('compression_settings', dict(BaseColor=ue.TextureCompressionSettings.TC_DEFAULT, Normal=ue.TextureCompressionSettings.TC_NORMALMAP, ORM=ue.TextureCompressionSettings.TC_MASKS)[name])
    # The source is OpenGL. This is the only place it is turned to DirectX.
    t.set_editor_property('flip_green_channel', name == 'Normal')
    # Seven centimetres in the hand never fill more than this.
    t.set_editor_property('max_texture_size', 512)
    save(t)
p = f'{FOLDER}/M_Lockpick'
mat = LIB.load_asset(p) if LIB.does_asset_exist(p) else TOOLS.create_asset('M_Lockpick', FOLDER, ue.Material, ue.MaterialFactoryNew())
EDIT.delete_all_material_expressions(mat)
kinds = dict(BaseColor=ue.MaterialSamplerType.SAMPLERTYPE_COLOR, Normal=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL, ORM=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
for name, pins in (('BaseColor', (('RGB', MP.MP_BASE_COLOR),)), ('Normal', (('RGB', MP.MP_NORMAL),)), ('ORM', (('R', MP.MP_AMBIENT_OCCLUSION), ('G', MP.MP_ROUGHNESS), ('B', MP.MP_METALLIC)))):
    n = EDIT.create_material_expression(mat, ue.MaterialExpressionTextureSample)
    n.set_editor_property('texture', maps[name]); n.set_editor_property('sampler_type', kinds[name])
    for pin, to in pins: assert EDIT.connect_material_property(n, pin, to), (name, pin)
EDIT.recompile_material(mat); save(mat)
for n, low in (('SM_Lockpick', -2.94), ('SM_Lockpick_Wrench', -2.99), ('SM_Lockpick_Stub', 2.05)):
    o = ue.FbxImportUI()
    for k in ('automated_import_should_detect_type', 'import_materials', 'import_textures', 'import_as_skeletal', 'import_animations'): o.set_editor_property(k, False)
    o.set_editor_property('mesh_type_to_import', ue.FBXImportType.FBXIT_STATIC_MESH); d = o.get_editor_property('static_mesh_import_data')
    for k, x in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, build_nanite=False, normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items(): d.set_editor_property(k, x)
    m = bring(n + '.fbx', n, o)
    m.set_material(0, mat); save(m)
    b = m.get_bounding_box()
    assert abs(b.min.z - low) < .06 and abs(b.max.z - 11.2) < .02 and abs(b.max.x - .41) < .02, (n, b)
    ue.log(f'LOCKPICKS {n} z {b.min.z:.2f}..{b.max.z:.2f} y {b.min.y:.2f}..{b.max.y:.2f} triangles {m.get_num_triangles(0)}')
ue.log('LOCKPICKS PASS')
