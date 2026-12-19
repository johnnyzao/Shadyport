from pathlib import Path
import json
import unreal as u
import time

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
SRC = ROOT / 'Assets/Equipamento/Mochilas/Duffel/Drop'
DEST = '/Game/Shadyport/Equipamento/Saco'
LIB, TOOLS, EDIT = u.EditorAssetLibrary, u.AssetToolsHelpers.get_asset_tools(), u.MaterialEditingLibrary
MP = u.MaterialProperty
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')


def put(o, **kw):
    for k, v in kw.items(): o.set_editor_property(k, v)
    return o


def load(file, options=None):
    job = put(u.AssetImportTask(), filename=str(file), destination_path=DEST, automated=True, replace_existing=True,
              replace_existing_settings=True, save=False)
    if options: put(job, options=options)
    TOOLS.import_asset_tasks([job])
    o = LIB.load_asset(f'{DEST}/{file.stem}')
    assert o, file
    return o


def save(o):
    # Um jogo aberto pode ter o ficheiro preso durante uns segundos.
    for _ in range(20):
        if LIB.save_loaded_asset(o, False): return
        time.sleep(2)
    raise AssertionError(f'{o} está em uso por outro Unreal')


def material(name, color, rough, metal=0., normal=None, skinned=False, two_sided=False):
    path = f'{DEST}/{name}'
    m = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(name, DEST, u.Material, u.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(m)
    put(m, two_sided=two_sided)
    S = u.MaterialSamplerType

    def sample(t, kind, y):
        return put(EDIT.create_material_expression(m, u.MaterialExpressionTextureSample, -500, y), texture=t, sampler_type=kind)

    def value(v, prop, y):
        n = put(EDIT.create_material_expression(m, u.MaterialExpressionConstant, -300, y), r=v)
        assert EDIT.connect_material_property(n, '', prop)
    if isinstance(color, u.Texture): assert EDIT.connect_material_property(sample(color, S.SAMPLERTYPE_COLOR, 0), 'RGB', MP.MP_BASE_COLOR)
    else:
        n = put(EDIT.create_material_expression(m, u.MaterialExpressionConstant3Vector, -300, 0), constant=u.LinearColor(*color))
        assert EDIT.connect_material_property(n, '', MP.MP_BASE_COLOR)
    if isinstance(rough, u.Texture): assert EDIT.connect_material_property(sample(rough, S.SAMPLERTYPE_MASKS, 300), 'G', MP.MP_ROUGHNESS)
    else: value(rough, MP.MP_ROUGHNESS, 300)
    value(metal, MP.MP_METALLIC, 420)
    if normal: assert EDIT.connect_material_property(sample(normal, S.SAMPLERTYPE_NORMAL, 600), 'RGB', MP.MP_NORMAL)
    if skinned:    # sem MORPH_TARGETS, o jogo troca a correia pelo material cinzento de origem
        for use in (u.MaterialUsage.MATUSAGE_SKELETAL_MESH, u.MaterialUsage.MATUSAGE_MORPH_TARGETS): EDIT.set_material_usage(m, use)
    EDIT.recompile_material(m)
    save(m)
    return m


SLOTS = {k: LIB.load_asset(f'{DEST}/{k}') for k in ('M_Duffel','M_Duffel_Webbing','M_Duffel_Metal')}
assert LIB.does_asset_exist('/Game/Shadyport/Equipamento/Dinheiro/SM_CashStack')
SLOTS['M_Duffel_Inside'] = material('M_Duffel_Inside',(.009,.009,.012),.85)
assert all(SLOTS.values())
LODS = [(1., 1.), (.5, .35), (.25, .16), (.1, .07)]


def options(skinned):
    o = put(u.FbxImportUI(), automated_import_should_detect_type=False, import_as_skeletal=skinned, import_mesh=True,
            mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH if skinned else u.FBXImportType.FBXIT_STATIC_MESH,
            import_materials=False, import_textures=False, import_animations=False)
    if skinned:
        put(o, create_physics_asset=False)
        d = put(o.get_editor_property('skeletal_mesh_import_data'), import_morph_targets=True, use_t0_as_ref_pose=False)
    else:
        d = put(o.get_editor_property('static_mesh_import_data'), combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False)
    put(d, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    return o


SM = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
SK = u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
for name in ('SM_Duffel_Drop',):
    mesh = load(SRC / f'{name}.fbx', options(False))
    slots = mesh.get_editor_property('static_materials')
    for i, s in enumerate(slots):
        key = str(s.get_editor_property('material_slot_name'))
        assert key in SLOTS, key
        mesh.set_material(i, SLOTS[key])
    reduce = u.StaticMeshReductionOptions()
    put(reduce, auto_compute_lod_screen_size=False,
        reduction_settings=[put(u.StaticMeshReductionSettings(), percent_triangles=p, screen_size=z) for p, z in LODS])
    assert SM.set_lods(mesh, reduce) == len(LODS)
    SM.remove_collisions(mesh)
    SM.add_simple_collisions(mesh, u.ScriptCollisionShapeType.BOX)
    save(mesh)
    b = mesh.get_bounds()
    u.log(f'DUFFEL {name} slots={len(slots)} tris={[mesh.get_num_triangles(i) for i in range(len(LODS))]} centro={b.origin} extensão={b.box_extent}')
    assert 20 < b.box_extent.x < 32, 'escala'

    assert len(slots)==4 and abs(b.origin.z-b.box_extent.z)<.1
    assert SM.get_simple_collision_count(mesh)==1
u.log('DUFFEL_DROP_OK')
u.SystemLibrary.quit_editor()
