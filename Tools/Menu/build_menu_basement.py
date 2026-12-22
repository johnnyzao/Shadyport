"""Builds /Game/Shadyport/Maps/MenuBasement: the set of the main menu, with its lights and camera.

Approved on 2026-12-22. The menu streams this level and puts the player's own character in it (UI/ShadyportMenuScene.cpp).
Pieces that belong to one scene carry the scene's name as an actor tag; the menu hides the others.
Tags that start with Map belong to the world map on the wall bench: one round for each destination and its two lamps.

    python Tools/RunTest.py -n 1 -- UnrealEditor-Cmd.exe <Shadyport.uproject> /Engine/Maps/Entry "-ExecCmds=py <this file>" -RenderOffscreen -unattended -nosplash -NoSound
"""
import math
import os
import struct
import tempfile
import traceback
import zlib
import unreal as u

GAME, MAP = '/Game/Shadyport/', '/Game/Shadyport/Maps/MenuBasement'
ART = GAME + 'Art/Menu/Basement'
SOURCE = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()), 'Assets/Interface/Menu/Basement')
STEEL = GAME + 'Environments/Farm/Farm_Iron'
V = u.Vector
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
tag = ''
sharp = False  # the camera comes close: full textures from the first picture


def spawn(cls, at, turn, _transient=False):
    a = actors.spawn_actor_from_class(cls, at, turn, False)
    if tag:
        a.tags = [tag]
    return a


def rot(pitch=0, yaw=0, roll=0):
    return u.Rotator(roll=roll, pitch=pitch, yaw=yaw)


def load(path):
    asset = u.load_asset(path)
    assert asset, path
    return asset


def prop(path, x, y, z, yaw=0, pitch=0, roll=0, size=None, material=None, scale=None):
    """Seat the mesh's bounds on z. size = longest side in cm."""
    mesh = load(path)
    if not mesh:
        return 0
    box = mesh.get_bounding_box()
    d = box.max - box.min
    k = size / max(d.x, d.y, d.z) if size else 1
    s = scale or V(k, k, k)
    a = spawn(u.StaticMeshActor, V(x, y, z), rot(pitch, yaw, roll), True)
    c = a.static_mesh_component
    c.set_mobility(u.ComponentMobility.STATIC)
    c.set_static_mesh(mesh)
    a.set_actor_scale3d(s)
    if material:
        m = load(material)
        for i in range(c.get_num_materials()):
            m and c.set_material(i, m)
    centre, half = a.get_actor_bounds(False)
    a.add_actor_world_offset(V(x - centre.x, y - centre.y, z - (centre.z - half.z)), False, True)
    if sharp:
        c.set_editor_property('force_mip_streaming', True)
    return z + half.z * 2


def box(x, y, z, sx, sy, sz, material):
    prop('/Engine/BasicShapes/Cube', x, y, z, scale=V(sx / 100, sy / 100, sz / 100), material=material)


def slab(x, y, z, sx, sy, sz, material, yaw):
    prop('/Engine/BasicShapes/Cube', x, y, z, yaw=yaw, scale=V(sx / 100, sy / 100, sz / 100), material=material)


def light(cls, x, y, z, target, colour, power, **props):
    aim = u.MathLibrary.find_look_at_rotation(V(x, y, z), V(*target))
    a = spawn(cls, V(x, y, z), aim, True)
    c = a.light_component
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_intensity(power)
    c.set_light_color(u.LinearColor(*colour, 1))
    for k, v in props.items():
        c.set_editor_property(k, v)


def room():
    concrete = GAME + 'Environments/Studies/KnollPolyHaven/M_Knoll_Concrete_PH'
    iron = GAME + 'Environments/Farm/Farm_Iron'
    # Camera looks along +X. Y grows to the right of the frame.
    # Slabs of 1.2 m keep the concrete at its real scale; one big cube stretched it into wood grain.
    size = 119
    for i in range(9):
        for j in range(9):
            slab(-400 + i * 120, -480 + j * 120, -10, size, size, 10, concrete, (i * 3 + j) % 4 * 90)
    for j in range(9):
        for k in range(3):
            slab(420, -480 + j * 120, k * 120, 20, size, size, concrete, (j + k) % 2 * 180)
    box(432, 0, 0, 8, 1100, 340, GAME + 'Art/Arrival/MI_black')
    box(150, 0, -22, 1100, 1100, 8, GAME + 'Art/Arrival/MI_black')
    box(150, 460, 0, 1100, 20, 340, concrete)
    box(150, 0, 330, 1100, 1100, 10, GAME + 'Art/Arrival/MI_wall_dark')
    for y in (-300, 84, 380):
        [slab(400, y, k * 40, 26, 38, 39.4, concrete, 0) for k in range(9)]
    for z in (262, 284):
        box(396, 0, z, 9, 1050, 9, iron)

    tx, ty = 135, 168
    top = prop(GAME + 'Equipment/Cash/SM_CashTable', tx, ty, 0, yaw=90)
    prop(GAME + 'Equipment/Cash/SM_CashTable', 345, -14, 0, yaw=90)
    prop(GAME + 'Environments/Farm/SM_ShelfPlus', 365, 230, 0, yaw=-90, material=iron)
    bricks = [(-10, -22, 3), (-9, -5, 2), (8, -26, 5), (9, -8, 4), (10, 10, 2)]
    for i, (dx, dy, n) in enumerate(bricks):
        for k in range(n):
            prop(GAME + 'Equipment/Cash/SM_CashBrick', tx + dx, ty + dy, top + k * 8.6, yaw=88 + (i * 7 + k * 5) % 13 - 6)
    for dx, dy, yaw in [(-20, 12, 40), (-17, 26, -15), (-5, 22, 80)]:
        prop(GAME + 'Equipment/Cash/SM_CashStack', tx + dx, ty + dy, top, yaw=yaw)
    # Rifles hang on the wall above the bench.
    prop(GAME + 'Equipment/Weapons/KA47/SM_KA47', 404, -130, 168, yaw=90)
    prop(GAME + 'Equipment/Weapons/R880/SM_R880', 404, -125, 128, yaw=90)
    prop(GAME + 'Equipment/Weapons/GR12/SM_GR12', 404, -20, 150, yaw=90)
    bench = 78
    prop(GAME + 'Equipment/MedicKit/SM_MedicKit_Closed', 362, 262, 137, yaw=100)
    prop(GAME + 'Equipment/Duffel/SM_Duffel_Drop', 300, 62, 0, yaw=64)
    for i, y in enumerate((-60, -42, -20, 2)):
        for k in range((3, 5, 2, 1)[i]):
            prop(GAME + 'Equipment/Cash/SM_CashBrick', 338, y, bench + k * 8.6, yaw=84 + (i * 5 + k * 7) % 13)
    for i, y in enumerate((150, 172, 194, 240, 262)):
        for k in range(1 + i * 2 % 3):
            prop(GAME + 'Equipment/Cash/SM_CashBrick', 360, y, 95 + k * 8.6, yaw=86 + i * 3)
    prop(GAME + 'Equipment/Duffel/SM_Duffel_Drop', 362, 180, 137, yaw=95)
    prop(GAME + 'Equipment/Duffel/SM_Duffel_Drop', 362, 245, 53, yaw=82)


def bring(file, name):
    task = u.AssetImportTask()
    for k, v in dict(filename=os.path.join(SOURCE, file), destination_path=ART, destination_name=name, automated=True, replace_existing=True, save=False).items():
        task.set_editor_property(k, v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return load(f'{ART}/{name}')


def paper():
    """Chart and sheet of the world map. The chart is lit by the lamps, so its colour is lower than the picture."""
    chart, sheet = bring('T_MapPaper.png', 'T_MapPaper'), bring('SM_MapSheet.fbx', 'SM_MapSheet')
    lib, path = u.MaterialEditingLibrary, ART + '/M_MapPaper'
    m = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else \
        u.AssetToolsHelpers.get_asset_tools().create_asset('M_MapPaper', ART, u.Material, u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    ink, tone, mul, rough = (lib.create_material_expression(m, c) for c in (
        u.MaterialExpressionTextureSample, u.MaterialExpressionConstant3Vector, u.MaterialExpressionMultiply, u.MaterialExpressionConstant))
    ink.set_editor_property('texture', chart)
    tone.set_editor_property('constant', u.LinearColor(.50, .47, .40, 1))
    rough.set_editor_property('r', .84)
    lib.connect_material_expressions(ink, 'RGB', mul, 'A')
    lib.connect_material_expressions(tone, '', mul, 'B')
    lib.connect_material_property(mul, '', u.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(rough, '', u.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(m)
    sheet.set_material(0, m)
    for asset in (chart, m, sheet):
        assert u.EditorAssetLibrary.save_loaded_asset(asset, False)


def world_map():
    """The map of PLAY, on the wall bench under the rifles. Approved on 2026-12-22."""
    global tag, sharp
    bx, by, width, turn = 345, -170, .82, math.radians(2.2)
    at = lambda x, y, z=78: (bx + y * 100, by + x * 100, z)  # x to the right of the picture, y away from the camera, in metres
    middle = .215, -.005
    paper()
    sharp = True
    prop(GAME + 'Equipment/Cash/SM_CashTable', bx, by, 0, yaw=90)
    prop(ART + '/SM_MapSheet', *at(*middle, 78.1), yaw=90 + math.degrees(turn))
    # Position of each destination on the chart (T_MapPaper shows .15 to .71 by .13 to .87 of the world).
    for name, a, b in (('Twin', .545, .52), ('Marina', .585, .405), ('Home', .255, .33), ('TestZone', .40, .70)):
        x, y = ((a - .15) / .56 - .5) * width, (.5 - (b - .13) / .74) * width * 2365 / 3580
        tag = 'Map' + name
        prop(GAME + 'Art/Menu/Drum/SM_Bullet', *at(middle[0] + x * math.cos(turn) + y * math.sin(turn),
             middle[1] - x * math.sin(turn) + y * math.cos(turn), 78.2), pitch=90, size=3.3)
    tag = ''
    for x, y, n, yaw in ((-.29, .205, 2, 104), (-.385, .13, 1, 20)):
        for i in range(n):
            prop(GAME + 'Equipment/Cash/SM_CashBrick', *at(x, y, 78 + i * 8.6), yaw=yaw + i * 5)
    prop(GAME + 'Equipment/Weapons/DesertHawk/SM_DesertHawk', *at(-.262, -.125), yaw=62, roll=90)
    prop(GAME + 'Caldera/Tremor_HD', *at(-.285, .06), yaw=30, roll=90)
    for x, y, yaw in ((-.42, -.02, 20), (-.395, -.055, 75), (-.45, -.075, -35)):
        prop(GAME + 'Art/Menu/Drum/SM_Bullet', *at(x, y), yaw=yaw, size=3.3)
    sharp = False
    # Both stay off until the camera leaves for the bench. The menu moves the second one to the chosen destination.
    shade = dict(attenuation_radius=420, source_radius=.5, shadow_bias=.3, shadow_slope_bias=.4, volumetric_scattering_intensity=1.5)
    tag = 'MapKey'
    light(u.SpotLight, *at(.98, .36, 205), at(.12, 0), (1, .80, .58), 520, outer_cone_angle=40, inner_cone_angle=22, **shade)
    tag = 'MapSpot'
    light(u.SpotLight, *at(.52, -.34, 146), at(0, 0), (1, .78, .52), 850, outer_cone_angle=8, inner_cone_angle=5.6, **shade)
    tag = ''


def tube(a, b, thick=2.4):
    a, b = V(*a), V(*b)
    t = spawn(u.StaticMeshActor, (a + b) * .5, u.MathLibrary.make_rot_from_z(b - a), True)
    t.static_mesh_component.set_mobility(u.ComponentMobility.STATIC)
    t.static_mesh_component.set_static_mesh(load('/Engine/BasicShapes/Cylinder'))
    t.static_mesh_component.set_material(0, load(STEEL))
    t.set_actor_scale3d(V(thick / 100, thick / 100, a.distance(b) / 100))


def chair(x, y, turn):
    """Steel chair, seat at 46 cm."""
    c, n = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    at = lambda f, s, z: (x - f * c - s * n, y - f * n + s * c, z)
    for s in (-20, 20):
        tube(at(19, s, 0), at(17, s, 43)); tube(at(-23, s, 0), at(-19, s, 43)); tube(at(-19, s, 43), at(-25, s, 88))
        tube(at(17, s, 42), at(-19, s, 42)); tube(at(18, s, 14), at(-21, s, 14), 1.6)
    tube(at(17, -20, 42), at(17, 20, 42)); tube(at(-19, -20, 42), at(-19, 20, 42)); tube(at(-25, -20, 88), at(-25, 20, 88))
    black = load(GAME + 'Art/Arrival/MI_black')
    for (f, s, z), size, pitch in (((0, 0, 44), (.41, .42, .04), 0), ((-23, 0, 76), (.03, .40, .20), 7)):
        b = spawn(u.StaticMeshActor, V(*at(f, s, z)), rot(pitch, turn, 0), True)
        b.static_mesh_component.set_mobility(u.ComponentMobility.STATIC)
        b.static_mesh_component.set_static_mesh(load('/Engine/BasicShapes/Cube'))
        b.static_mesh_component.set_material(0, black)
        b.set_actor_scale3d(V(*size))


def lights():
    head = (100, 100, 128)
    warm, cold = (1, .86, .72), (.55, .74, 1)
    # Approved by the user on 2026-12-21: one hard side key, half the face in shadow. Do not soften.
    light(u.RectLight, -70, -120, 205, (100, 100, 135), (1, .93, .86), 3200, source_width=110, source_height=110,
          attenuation_radius=560, barn_door_angle=45, barn_door_length=50)
    light(u.RectLight, 275, 215, 235, head, cold, 5200, source_width=50, source_height=140, attenuation_radius=700)
    light(u.SpotLight, 135, 185, 315, (135, 180, 0), (1, .74, .46), 6500, outer_cone_angle=50, inner_cone_angle=8,
          attenuation_radius=700, volumetric_scattering_intensity=4)
    light(u.SpotLight, 215, -115, 320, (404, -115, 130), (.38, .62, 1), 3000, outer_cone_angle=56, inner_cone_angle=4,
          attenuation_radius=700, volumetric_scattering_intensity=3)
    for x, y, z, colour, power in [(-60, 60, 12, (.60, .74, .95), 90), (60, 190, 60, (1, .72, .48), 130),
                                   (250, -100, 60, (.45, .66, 1), 120), (300, 210, 110, (1, .62, .34), 130)]:
        light(u.PointLight, x, y, z, head, colour, power, attenuation_radius=520, cast_shadows=False,
              source_radius=60, soft_source_radius=90, specular_scale=0)
    fog = spawn(u.ExponentialHeightFog, V(), rot(), True).component
    fog.set_editor_property('fog_density', .035)
    fog.set_volumetric_fog(True)
    fog.set_fog_inscattering_color(u.LinearColor(.01, .016, .03, 1))


def grade():
    """Colour table with the contrast of the approved pictures: they were filmed with a display gamma of 1, which raises the film colour to 2.2."""
    def curve(x):
        linear = (x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4) ** 2.2
        return round(255 * (linear * 12.92 if linear <= .0031308 else 1.055 * linear ** (1 / 2.4) - .055))
    step = [curve(i / 15) for i in range(16)]
    rows = b''.join(b'\0' + bytes(v for x in range(256) for v in (step[x % 16], step[y], step[x // 16])) for y in range(16))
    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    file = os.path.join(tempfile.mkdtemp(), 'T_MenuGrade.png')
    with open(file, 'wb') as out:
        out.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>2I5B', 256, 16, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(rows)) + chunk(b'IEND', b''))
    task = u.AssetImportTask()
    for k, v in dict(filename=file, destination_path=GAME + 'Art/Menu/Basement', automated=True, replace_existing=True, save=False).items():
        task.set_editor_property(k, v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    table = load(GAME + 'Art/Menu/Basement/T_MenuGrade')
    for k, v in dict(srgb=False, compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
                     lod_group=u.TextureGroup.TEXTUREGROUP_COLOR_LOOKUP_TABLE, never_stream=True).items():
        table.set_editor_property(k, v)
    assert u.EditorAssetLibrary.save_loaded_asset(table, False)
    return table


def camera():
    a = spawn(u.CameraActor, V(-480, 20, 116), rot())
    c = a.camera_component
    c.set_editor_property('constrain_aspect_ratio', False)
    c.set_editor_property('field_of_view', 36)
    p = c.get_editor_property('post_process_settings')
    for k, v in dict(dynamic_global_illumination_method=u.DynamicGlobalIlluminationMethod.NONE,
                     reflection_method=u.ReflectionMethod.SCREEN_SPACE,
                     color_grading_lut=grade(), color_grading_intensity=1,
                     auto_exposure_method=u.AutoExposureMethod.AEM_MANUAL, auto_exposure_bias=-4.8,
                     auto_exposure_apply_physical_camera_exposure=False, vignette_intensity=.40,
                     bloom_intensity=.35, film_grain_intensity=.22, motion_blur_amount=0,
                     depth_of_field_fstop=1.6, depth_of_field_focal_distance=535,
                     depth_of_field_sensor_width=36, film_slope=.80, film_toe=.45, film_shoulder=.30,
                     color_saturation=u.Vector4(.86, .86, .86, 1), ambient_occlusion_intensity=.8, ambient_occlusion_radius=80).items():
        p.set_editor_property('override_' + k, True)
        p.set_editor_property(k, v)
    c.set_editor_property('post_process_settings', p)


OPEN, SHUT = GAME + 'Equipment/Duffel/SM_Duffel_Open', GAME + 'Equipment/Duffel/SM_Duffel_Drop'
SCENES = {
    'Pistol': [lambda: prop(OPEN, 139, 216, 78, yaw=80), lambda: chair(74, 80, -14)],
    'Grenade': [lambda: prop(OPEN, 139, 216, 78, yaw=80)],
    'Rifle': [lambda: prop(OPEN, 139, 216, 78, yaw=80), lambda: chair(62, 124, 96)],
    'Cash': [lambda: prop(OPEN, 139, 232, 78, yaw=82)],
    'Shoulder': [lambda: prop(OPEN, 139, 216, 78, yaw=80), lambda: prop(SHUT, 42, 112, 0, yaw=-82)],
}


def main():
    global tag
    u.EditorLoadingAndSavingUtils.new_blank_map(False)
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    assert '/Game/' not in world.get_path_name(), world.get_path_name()  # never build inside a game map
    room()
    world_map()
    lights()
    camera()
    for tag, pieces in SCENES.items():
        for piece in pieces:
            piece()
    assert u.EditorLoadingAndSavingUtils.save_map(world, MAP)
    u.log(f'MENU_BASEMENT saved actors={len(actors.get_all_level_actors())}')


ticks = 0


def once(_):
    global ticks
    ticks += 1
    if ticks < 4:
        return
    u.unregister_slate_post_tick_callback(handle)
    try:
        main()
    except Exception:
        u.log_error('MENU_BASEMENT ' + traceback.format_exc())
    u.SystemLibrary.quit_editor()


handle = u.register_slate_post_tick_callback(once)
