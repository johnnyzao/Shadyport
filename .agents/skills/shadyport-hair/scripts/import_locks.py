"""Runs inside Unreal through import_locks.ps1: one static mesh with four levels, then photographs of levels 1 and 2 around the head.
LOCKS_FBX folder of the FBX files, LOCKS_NAME cut, LOCKS_DEST package folder, LOCKS_BODY skeletal mesh to stand under the hair,
LOCKS_COLOUR r,g,b for the photographs, LOCKS_OUT folder of the photographs, LOCKS_SCALP material for the Hair_Scalp slot,
LOCKS_CARDS another material for the locks, LOCKS_SCREENS screen sizes of the four levels."""
import math, os, time
import unreal as u
from pathlib import Path

env = os.environ
SRC, NAME, DEST, OUT = Path(env['LOCKS_FBX']), env['LOCKS_NAME'], env['LOCKS_DEST'], Path(env['LOCKS_OUT'])
HAIR = '/Game/Shadyport/People/Street/Hair'
LIB = u.EditorAssetLibrary
u.load_module('StaticMeshEditor')
SM = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
cards = LIB.load_asset(env.get('LOCKS_CARDS') or HAIR + '/M_Raven_Locks')
assert cards, 'the hair material is missing'
scalp = LIB.load_asset(env['LOCKS_SCALP']) if env.get('LOCKS_SCALP') else None


def put(o, **k):
    for a, v in k.items():
        o.set_editor_property(a, v)
    return o


def save(a):
    for _ in range(20):
        if LIB.save_loaded_asset(a, False):
            return
        time.sleep(3)
    raise RuntimeError('not saved ' + a.get_name())


def fbx(suffix):
    o = put(u.FbxImportUI(), automated_import_should_detect_type=False, import_as_skeletal=False, import_mesh=True, mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
            import_materials=False, import_textures=False, import_animations=False)
    put(o.get_editor_property('static_mesh_import_data'), auto_generate_collision=False, generate_lightmap_u_vs=False,
        normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, vertex_color_import_option=u.VertexColorImportOption.IGNORE)
    t = put(u.AssetImportTask(), filename=str(SRC / f'SM_{NAME}{suffix}.fbx'), destination_path='/Game/Shadyport/People/Street/LocksTemp', automated=True, replace_existing=True,
            replace_existing_settings=True, save=False, options=o)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    m = t.get_objects()[0]
    for i, s in enumerate(m.get_editor_property('static_materials')):
        cap = 'Scalp' in str(s.material_slot_name)
        assert scalp or not cap, 'the scalp slot needs LOCKS_SCALP'
        m.set_material(i, scalp if cap else cards)
    return m


levels = [fbx(s) for s in ('', '_1', '_2', '_3')]
path = f'{DEST}/SM_{NAME}'
if LIB.does_asset_exist(path):
    LIB.delete_asset(path)
mesh = LIB.duplicate_asset(levels[0].get_path_name(), path)
assert mesh
for i in (1, 2, 3):
    assert SM.set_lod_from_static_mesh(mesh, i, levels[i], 0, True) == i
assert SM.set_lod_screen_sizes(mesh, [float(x) for x in (env.get('LOCKS_SCREENS') or '1,.10,.04,.015').split(',')])
save(mesh)
u.log(f'LOCKS_IMPORTED {path} triangles {[mesh.get_num_triangles(i) for i in range(mesh.get_num_lods())]}')

act = u.get_editor_subsystem(u.EditorActorSubsystem)
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
AWAY = 50000   # clear of the level that happens to be open
at = lambda x, y, z: u.Vector(x, y, z + AWAY)
look = u.MathLibrary.find_look_at_rotation
if env.get('LOCKS_BODY'):
    body = act.spawn_actor_from_class(u.SkeletalMeshActor, at(0, 0, 0)).skeletal_mesh_component
    skin = LIB.load_asset(env['LOCKS_BODY'])
    assert skin, 'no body at ' + env['LOCKS_BODY']
    body.set_skinned_asset_and_update(skin)
    body.set_forced_lod(1)
for x, y, z, power, size in ((-150, 280, 260, 8, 90), (230, 190, 170, 3.2, 120), (-60, -280, 230, 6, 90), (160, 170, 40, 3, 160), (-190, 120, 40, 3, 160), (0, 250, 30, 2, 160)):
    k = act.spawn_actor_from_class(u.RectLight, at(x, y, z), look(at(x, y, z), at(0, 0, 130))).light_component
    k.set_mobility(u.ComponentMobility.MOVABLE)
    k.set_editor_property('intensity_units', u.LightUnits.CANDELAS)
    k.set_intensity(power)
    k.set_source_width(size)
    k.set_source_height(size)
    k.set_attenuation_radius(900)
sky = act.spawn_actor_from_class(u.SkyLight, at(0, 0, 300)).light_component
sky.set_mobility(u.ComponentMobility.MOVABLE)
sky.set_intensity(.25)
hair = act.spawn_actor_from_class(u.StaticMeshActor, at(0, 0, 0)).static_mesh_component
hair.set_mobility(u.ComponentMobility.MOVABLE)
hair.set_static_mesh(mesh)
hair.create_dynamic_material_instance(0, cards).set_vector_parameter_value('Color', u.LinearColor(*map(float, env.get('LOCKS_COLOUR', '.27,.293,.32').split(',')), 1))
box = mesh.get_bounding_box()
mid = box.max.z - 9
cams = []
for a in range(0, 360, 45):
    r = math.radians(a)
    eye, aim = at(130 * math.sin(r), 130 * math.cos(r), mid), at(0, 1, mid)
    rt = u.RenderingLibrary.create_render_target2d(world, 640, 640, u.TextureRenderTargetFormat.RTF_RGBA8_SRGB, u.LinearColor(.2, .2, .22, 1))
    k = act.spawn_actor_from_class(u.SceneCapture2D, eye, look(eye, aim)).capture_component2d
    put(k, texture_target=rt, capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR, capture_every_frame=False, capture_on_movement=False, always_persist_rendering_state=True, fov_angle=14.5)
    pp = k.get_editor_property('post_process_settings')
    for n, v in dict(auto_exposure_method=u.AutoExposureMethod.AEM_MANUAL, auto_exposure_bias=0., auto_exposure_apply_physical_camera_exposure=False, vignette_intensity=0., bloom_intensity=0.).items():
        put(pp, **{'override_' + n: True, n: v})
    put(k, post_process_settings=pp, post_process_blend_weight=1.)
    put(k, show_flag_settings=[put(u.EngineShowFlagsSetting(), show_flag_name=n, enabled=True) for n in ('TemporalAA', 'AntiAliasing')])
    cams.append((k, rt))
OUT.mkdir(parents=True, exist_ok=True)
for level in (1, 2):   # forced levels count from 1: the near mesh, then the one seen in play
    hair.set_forced_lod_model(level)
    for _ in range(28):
        for k, _rt in cams:
            k.capture_scene()
    for i, (_k, rt) in enumerate(cams):
        u.RenderingLibrary.export_render_target(world, rt, str(OUT), f'{NAME}-{level}-{i}.png')
u.log('LOCKS_IMPORTED done')
