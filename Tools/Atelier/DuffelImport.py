"""Unreal 5.9 Python script: imports the finished Duffel into /Game/Shadyport/Equipment/Duffel.

Run after Duffel.py and DuffelTextures.py. The LODs need the editor subsystems, so
run with UnrealEditor-Cmd, -RenderOffscreen and -ExecutePythonScript=, without -run or -NullRHI. It only touches that folder.
"""
from pathlib import Path
import json
import unreal as u
import time

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
SRC = ROOT / 'Assets/Equipment/Backpacks/Duffel'
DEST = '/Game/Shadyport/Equipment/Duffel'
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
    # An open game may hold the file for a few seconds.
    for _ in range(20):
        if LIB.save_loaded_asset(o, False): return
        time.sleep(2)
    raise AssertionError(f'{o} is in use by another Unreal')


def texture(name, kind):
    t = load(SRC / f'{name}.png')
    C = u.TextureCompressionSettings
    put(t, srgb=kind == 'color', compression_settings={'color': C.TC_DEFAULT, 'normal': C.TC_NORMALMAP, 'mask': C.TC_MASKS}[kind])
    if kind == 'normal': put(t, flip_green_channel=True)   # OpenGL to DirectX
    save(t)
    return t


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
    if skinned:    # without MORPH_TARGETS, the game swaps the strap for the original grey material
        for use in (u.MaterialUsage.MATUSAGE_SKELETAL_MESH, u.MaterialUsage.MATUSAGE_MORPH_TARGETS): EDIT.set_material_usage(m, use)
    EDIT.recompile_material(m)
    save(m)
    return m


fabric = material('M_Duffel', texture('T_Duffel_Color', 'color'), texture('T_Duffel_RM', 'mask'), normal=texture('T_Duffel_Normal', 'normal'),
                  two_sided=True)   # a slit that escapes the lining shows the back of the fabric, in the LODs too
web = material('M_Duffel_Webbing', texture('T_Duffel_Webbing_Color', 'color'), .82, normal=texture('T_Duffel_Webbing_Normal', 'normal'), skinned=True)
metal = material('M_Duffel_Metal', (.075, .078, .082), .36, .9, skinned=True)
SLOTS = {'M_Duffel': fabric, 'M_Duffel_Webbing': web, 'M_Duffel_Metal': metal}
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
for name in ('SM_Duffel', 'SM_Duffel_Display'):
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
    u.log(f'DUFFEL {name} slots={len(slots)} tris={[mesh.get_num_triangles(i) for i in range(len(LODS))]} centre={b.origin} extent={b.box_extent}')
    assert 20 < b.box_extent.x < 32, 'escala'

for sex in 'MF':
    mesh = load(SRC / f'SK_Duffel_Strap_{sex}.fbx', options(True))
    slots = list(mesh.get_editor_property('materials'))
    for s in slots:
        key = str(s.get_editor_property('material_slot_name'))
        assert key in SLOTS, key
        put(s, material_interface=SLOTS[key])
    put(mesh, materials=slots)
    morphs = [str(m) for m in mesh.get_all_morph_target_names()]
    assert len(morphs) == 4, morphs
    # A single level of detail. It is 2 thousand triangles and the reduced one showed up next to the camera, jagged.
    assert SK.get_lod_count(mesh) == 1
    save(mesh)
    save(mesh.get_editor_property('skeleton'))
    rest = u.AnimPoseExtensions.get_reference_pose(mesh.get_editor_property('skeleton'))
    root = u.AnimPoseExtensions.get_ref_bone_pose(rest, 'root', u.AnimPoseSpaces.WORLD)
    assert abs(root.scale3d.x - 1) < 1e-3, f'root with scale {root.scale3d.x}: the strap would not be visible in the game'
    b = mesh.get_bounds()
    u.log(f'DUFFEL {mesh.get_name()} morphs={morphs} centre={b.origin} extent={b.box_extent}')
u.log('DUFFEL_OK')
u.SystemLibrary.quit_editor()
