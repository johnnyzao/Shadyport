"""UnrealEditor-Cmd -run=pythonscript: the vial, its drink and its cap in /Game/Shadyport/Equipment/Drinks.

DRINK_STEP=shot photographs both vials in an empty level instead. Nothing is saved then.
"""
import os
from pathlib import Path
import unreal as ue

SRC = Path(__file__).resolve().parent
FOLDER = '/Game/Shadyport/Equipment/Drinks'
TOOLS, LIB, EDIT, MP = ue.AssetToolsHelpers.get_asset_tools(), ue.EditorAssetLibrary, ue.MaterialEditingLibrary, ue.MaterialProperty
ITEMS = dict(ADREX=(.52, .008, .012), ORVEX=(.095, .46, .006))


def save(a): assert LIB.save_loaded_asset(a, only_if_is_dirty=False), a.get_path_name()


def run(task, **v):
    for k, x in dict(automated=True, save=False, replace_existing=True, destination_path=FOLDER, **v).items(): task.set_editor_property(k, x)
    TOOLS.import_asset_tasks([task])


class Mat:
    def __init__(s, name, **v):
        p = f'{FOLDER}/{name}'
        s.m = LIB.load_asset(p) if LIB.does_asset_exist(p) else TOOLS.create_asset(name, FOLDER, ue.Material, ue.MaterialFactoryNew())
        EDIT.delete_all_material_expressions(s.m)
        for k, x in v.items(): s.m.set_editor_property(k, x)
    def node(s, c, **v):
        n = EDIT.create_material_expression(s.m, c)
        for k, x in v.items(): n.set_editor_property(k, x)
        return n
    def num(s, x): return s.node(ue.MaterialExpressionConstant, r=x)
    def rgb(s, *x): return s.node(ue.MaterialExpressionConstant3Vector, constant=ue.LinearColor(*x, 1))
    def out(s, n, p, pin=''): assert EDIT.connect_material_property(n, pin, p), p
    def code(s, text, kind, **pins):
        n = s.node(ue.MaterialExpressionCustom, code=text, output_type=kind)
        names = []
        for k in pins: names.append(ue.CustomInput()); names[-1].set_editor_property('input_name', k)
        n.set_editor_property('inputs', names)
        for k, (a, pin) in pins.items(): assert EDIT.connect_material_expressions(a, pin, n, k), k
        return n
    def done(s):
        EDIT.recompile_material(s.m); save(s.m); return s.m


def instance(name, parent):
    p = f'{FOLDER}/{name}'
    i = LIB.load_asset(p) if LIB.does_asset_exist(p) else TOOLS.create_asset(name, FOLDER, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    EDIT.set_material_instance_parent(i, parent); return i


def build():
    ue.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
    for n in ITEMS:
        run(ue.AssetImportTask(), filename=str(SRC / f'T_Drink_{n}.png'), destination_name=f'T_Drink_{n}')
        t = LIB.load_asset(f'{FOLDER}/T_Drink_{n}'); assert t; save(t)
    a = Mat('M_Drink_Label'); t = a.node(ue.MaterialExpressionTextureSampleParameter2D, parameter_name='Label', texture=LIB.load_asset(f'{FOLDER}/T_Drink_ADREX'))
    a.out(t, MP.MP_BASE_COLOR, 'RGB'); a.out(a.num(.75), MP.MP_ROUGHNESS); a.out(a.num(.3), MP.MP_SPECULAR); label = a.done()
    a = Mat('M_Drink_Cap'); a.out(a.rgb(.40, .37, .33), MP.MP_BASE_COLOR); a.out(a.num(.5), MP.MP_ROUGHNESS); cap = a.done()
    # The level of the drink is a plane in the vial's own space, written by ShadyportDrink.cpp as custom primitive data 0-3.
    a = Mat('M_Drink_Liquid', blend_mode=ue.BlendMode.BLEND_MASKED, two_sided=True)
    c = a.node(ue.MaterialExpressionVectorParameter, parameter_name='Colour', default_value=ue.LinearColor(.5, .01, .01, 1))
    plane = a.node(ue.MaterialExpressionVectorParameter, parameter_name='Plane', default_value=ue.LinearColor(0, 0, 1, -6.9), use_custom_primitive_data=True, primitive_data_index=0)
    here = a.node(ue.MaterialExpressionLocalPosition)
    F1 = ue.CustomMaterialOutputType.CMOT_FLOAT1; F3 = ue.CustomMaterialOutputType.CMOT_FLOAT3
    a.out(a.code('return dot(P.xyz,N.xyz)+W<0?1:0;', F1, P=(here, ''), N=(plane, ''), W=(plane, 'A')), MP.MP_OPACITY_MASK)
    a.out(c, MP.MP_BASE_COLOR); a.out(a.num(.2), MP.MP_ROUGHNESS)
    a.out(a.code('return C*.18;', F3, C=(c, '')), MP.MP_EMISSIVE_COLOR); liquid = a.done()
    glass = LIB.load_asset('/Game/Shadyport/Equipment/Syringe/M_Syringe_Glass'); assert glass
    for n, rgb in ITEMS.items():
        i = instance(f'MI_Drink_{n}_Label', label); EDIT.set_material_instance_texture_parameter_value(i, 'Label', LIB.load_asset(f'{FOLDER}/T_Drink_{n}')); save(i)
        i = instance(f'MI_Drink_{n}', liquid); EDIT.set_material_instance_vector_parameter_value(i, 'Colour', ue.LinearColor(*rgb, 1)); save(i)
    slots = dict(Glass=glass, Label=LIB.load_asset(f'{FOLDER}/MI_Drink_ADREX_Label'), Liquid=LIB.load_asset(f'{FOLDER}/MI_Drink_ADREX'), Cap=cap)
    for n, low, high in (('SM_Drink_Vial', 0, 8.6), ('SM_Drink_Liquid', .3, 8.4), ('SM_Drink_Cap', 7.62, 9)):
        o = ue.FbxImportUI()
        for k in ('automated_import_should_detect_type', 'import_materials', 'import_textures', 'import_as_skeletal', 'import_animations'): o.set_editor_property(k, False)
        o.set_editor_property('mesh_type_to_import', ue.FBXImportType.FBXIT_STATIC_MESH); d = o.get_editor_property('static_mesh_import_data')
        for k, x in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, build_nanite=False, normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items(): d.set_editor_property(k, x)
        run(ue.AssetImportTask(), filename=str(SRC / (n + '.fbx')), destination_name=n, options=o)
        m = LIB.load_asset(f'{FOLDER}/{n}'); assert m, n
        for i, s in enumerate(m.get_editor_property('static_materials')): m.set_material(i, slots[str(s.get_editor_property('material_slot_name'))])
        save(m); b = m.get_bounding_box(); assert abs(b.min.z - low) < .02 and abs(b.max.z - high) < .02 and b.max.x < 1.3, (n, b)
        ue.log(f'DRINKS {n} {b.min.z:.2f}..{b.max.z:.2f} slots {[str(s.material_slot_name) for s in m.get_editor_property("static_materials")]}')


def shot():
    # Without a window the capture only draws dynamic meshes, so the vials are copied into some.
    act = ue.get_editor_subsystem(ue.EditorActorSubsystem); world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world(); Z = 50000
    K = 10  # Shown ten times larger, where lights and lens behave as they do for a person.
    at = lambda x, y, z: ue.Vector(x * K, y * K, Z + z * K); look = ue.MathLibrary.find_look_at_rotation
    for m in ('M_Drink_Label', 'M_Drink_Cap', 'M_Drink_Liquid'): EDIT.recompile_material(LIB.load_asset(f'{FOLDER}/{m}'))
    EDIT.recompile_material(LIB.load_asset('/Game/Shadyport/Equipment/Syringe/M_Syringe_Glass'))
    for i, (n, turn, plane) in enumerate((('ADREX', 0, (0, 0, 1, -6.9)), ('ORVEX', 0, (0, 0, 1, -6.9)), ('ORVEX', 35, None))):
        for part in ('Vial', 'Liquid', 'Cap'):
            if part == 'Cap' and i == 2: continue
            rot = ue.Rotator(roll=0, pitch=turn, yaw=0); a = act.spawn_actor_from_class(ue.DynamicMeshActor, at(-4.5 + 4.5 * i, 0, 0), rot); c = a.dynamic_mesh_component
            c.set_mobility(ue.ComponentMobility.MOVABLE); a.set_actor_scale3d(ue.Vector(K, K, K)); m = LIB.load_asset(f'{FOLDER}/SM_Drink_{part}')
            ue.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(m, c.get_dynamic_mesh(), ue.GeometryScriptCopyMeshFromAssetOptions(), ue.GeometryScriptMeshReadLOD())
            for j, x in enumerate(m.get_editor_property('static_materials')): c.set_material(j, x.get_editor_property('material_interface'))
            if part == 'Vial': c.set_material(1, LIB.load_asset(f'{FOLDER}/MI_Drink_{n}_Label'))
            if part == 'Liquid':
                c.set_material(0, LIB.load_asset(f'{FOLDER}/MI_Drink_{n}'))
                if plane is None: v = a.get_actor_transform().inverse_transform_direction(ue.Vector(0, 0, 1)); plane = (v.x, v.y, v.z, -3.6)
                for k, x in enumerate(plane): c.set_custom_primitive_data_float(k, x)
    for x, y, z, p in ((-30, -50, 40, 3), (40, -30, 25, 1.6), (0, 50, 40, 3)):
        a = act.spawn_actor_from_class(ue.RectLight, at(x, y, z), look(at(x, y, z), at(0, 0, 4))); k = a.light_component; k.set_mobility(ue.ComponentMobility.MOVABLE)
        k.set_editor_property('intensity_units', ue.LightUnits.CANDELAS); k.set_intensity(p * 8); k.set_source_width(200); k.set_source_height(200); k.set_attenuation_radius(2500)
    s = act.spawn_actor_from_class(ue.SkyLight, at(0, 0, 100)); s.light_component.set_mobility(ue.ComponentMobility.MOVABLE); s.light_component.set_intensity(.4)
    rt = ue.RenderingLibrary.create_render_target2d(world, 1100, 900, ue.TextureRenderTargetFormat.RTF_RGBA8_SRGB, ue.LinearColor(.2, .2, .22, 1))
    cam = act.spawn_actor_from_class(ue.SceneCapture2D, at(0, -46, 12), look(at(0, -46, 12), at(0, 0, 4.4))); k = cam.capture_component2d
    for a, v in dict(texture_target=rt, capture_source=ue.SceneCaptureSource.SCS_FINAL_COLOR_LDR, capture_every_frame=False, capture_on_movement=False, always_persist_rendering_state=True, fov_angle=19).items(): k.set_editor_property(a, v)
    pp = k.get_editor_property('post_process_settings')
    for a, v in dict(auto_exposure_method=ue.AutoExposureMethod.AEM_MANUAL, auto_exposure_bias=0., auto_exposure_apply_physical_camera_exposure=False, bloom_intensity=0.).items(): pp.set_editor_property('override_' + a, True); pp.set_editor_property(a, v)
    k.set_editor_property('post_process_settings', pp); k.set_editor_property('post_process_blend_weight', 1.)
    ue.SystemLibrary.execute_console_command(None, 'r.ShaderCompiler.FlushAll')
    for n in ITEMS:
        t = EDIT.get_material_instance_texture_parameter_value(LIB.load_asset(f'{FOLDER}/MI_Drink_{n}_Label'), 'Label')
        ue.log(f'DRINKS {n} label {t.get_name()} {t.blueprint_get_size_x()}x{t.blueprint_get_size_y()}')
    for _ in range(30): k.capture_scene()
    ue.RenderingLibrary.export_render_target(world, rt, str(SRC.parents[3] / 'output/drinkable-adrex-orvex'), 'unreal.png')
    ue.log('DRINKS shot')


shot() if os.environ.get('DRINK_STEP') == 'shot' else build()
ue.log('DRINKS PASS')
