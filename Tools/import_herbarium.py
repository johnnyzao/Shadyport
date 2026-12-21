"""Run in the UE editor with -ExecutePythonScript. Import the five Herbarium trees and their custom LODs."""
from pathlib import Path
import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
SRC = ROOT / 'Assets/Environments/Herbarium'
DEST = '/Game/Shadyport/Environments/Herbarium'
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
edit = u.MaterialEditingLibrary
sm = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')


def put(obj, **props):
    for key, value in props.items():
        obj.set_editor_property(key, value)
    return obj


def load(file, options=None):
    task = put(u.AssetImportTask(), filename=str(file), destination_path=DEST,
               automated=True, replace_existing=True, replace_existing_settings=True, save=False)
    if options:
        put(task, options=options)
    tools.import_asset_tasks([task])
    assert task.imported_object_paths, file
    return lib.load_asset(task.imported_object_paths[0])


def material(key):
    name = 'M_Herbarium_' + key
    path = DEST + '/' + name
    m = lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name, DEST, u.Material, u.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    put(m, two_sided=True)
    edit.set_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    comp, sampler, mp = u.TextureCompressionSettings, u.MaterialSamplerType, u.MaterialProperty
    def node(cls,x,y):
        return edit.create_material_expression(m,cls,x,y)
    def sample(tag, compression, kind, y):
        tex = load(SRC / f'T_{key}_{tag}.png')
        put(tex, srgb=tag=='Color', compression_settings=compression, flip_green_channel=tag=='Normal')
        assert lib.save_loaded_asset(tex, False)
        return put(node(u.MaterialExpressionTextureSample,-610,y),texture=tex,sampler_type=kind)
    color = sample('Color',comp.TC_DEFAULT,sampler.SAMPLERTYPE_COLOR,-350)
    normal = sample('Normal',comp.TC_NORMALMAP,sampler.SAMPLERTYPE_NORMAL,140)
    orm = sample('ORM',comp.TC_MASKS,sampler.SAMPLERTYPE_MASKS,440)
    mul = node(u.MaterialExpressionMultiply,-210,-200)
    assert edit.connect_material_expressions(color,'RGB',mul,'A')
    assert edit.connect_material_expressions(node(u.MaterialExpressionVertexColor,-610,-70),'',mul,'B')
    assert edit.connect_material_property(mul,'',mp.MP_BASE_COLOR)
    assert edit.connect_material_property(normal,'RGB',mp.MP_NORMAL)
    for channel, prop in [('R',mp.MP_AMBIENT_OCCLUSION),('G',mp.MP_ROUGHNESS),('B',mp.MP_METALLIC)]:
        assert edit.connect_material_property(orm,channel,prop)
    edit.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    return m


materials = {key:material(key) for key in ('Bark','Leaf')}
for i in range(1,6):
    opt = put(u.FbxImportUI(), automated_import_should_detect_type=False, import_mesh=True,
              import_as_skeletal=False, mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
              import_materials=False, import_textures=False, import_animations=False)
    put(opt.static_mesh_import_data, combine_meshes=True, auto_generate_collision=False,
        generate_lightmap_u_vs=False, vertex_color_import_option=u.VertexColorImportOption.REPLACE,
        normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    mesh = load(SRC / f'SM_Herbarium_{i}_L1.fbx',opt)
    for idx in (1,2):
        result = sm.import_lod(mesh,idx,str(SRC / f'SM_Herbarium_{i}_L{idx+1}.fbx'))
        assert result==idx,(idx,result)
    slots = mesh.get_editor_property('static_materials')
    assert len(slots)==2,slots
    for j, slot in enumerate(slots):
        mesh.set_material(j,materials[str(slot.get_editor_property('material_slot_name'))])
    assert sm.set_lod_screen_sizes(mesh,[1.,.32,.105])
    assert sm.get_lod_count(mesh)==3
    assert lib.save_loaded_asset(mesh,False)
    u.log(f'HERB {mesh.get_name()} {mesh.get_bounding_box()} {sm.get_lod_screen_sizes(mesh)}')
u.log('HERB IMPORT OK')
