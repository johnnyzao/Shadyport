"""Builds /Game/Shadyport/Maps/MenuBasement: the set of the main menu, with its lights and camera.

Approved on 2026-12-22. The menu streams this level and puts the player's own character in it (UI/ShadyportMenuScene.cpp).
Pieces that belong to one scene carry the scene's name as an actor tag; the menu hides the others.
Tags that start with Map belong to the world map on the wall bench: one round for each destination and its two lamps.
Tags that start with Phone are the pieces of the phone that the menu moves, and the points where it writes.
Tags that start with Guild are the pieces of the key cabinet. One of each key stays hidden: the menu hangs copies of it.
Tags that start with Store are the pieces of the hard case of the STORE page. The weapon in it is made by the menu.
Tags that start with Settings are the pieces of the electrical panel of the SETTINGS page.
Tags that start with File are the pieces of the folder of the POLICE FILE page, with its bench.

    python Tools/RunTest.py -n 1 -- UnrealEditor-Cmd.exe <Shadyport.uproject> /Engine/Maps/Entry "-ExecCmds=py <this file>" -RenderOffscreen -unattended -nosplash -NoSound

With MENU_ONLY=police_file in the environment only that page is built again, in the level as it is.
"""
import json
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
    bench = 78
    prop(GAME + 'Equipment/MedicKit/SM_MedicKit_Closed', 362, 262, 137, yaw=100)
    prop(GAME + 'Equipment/Duffel/SM_Duffel_Drop', 300, 62, 0, yaw=64)
    # Left of the phone, which needs the right half of the bench for its notepad.
    for i, (x, y) in enumerate(((338, -84), (338, -66), (340, -48), (362, -32))):
        for k in range((3, 5, 2, 1)[i]):
            prop(GAME + 'Equipment/Cash/SM_CashBrick', x, y, bench + k * 8.6, yaw=84 + (i * 5 + k * 7) % 13)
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
    """The map of PLAY, on the wall bench under the electrical panel. Approved on 2026-12-22."""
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


def surface(name, rough, picture=None, tone=(1, 1, 1), page=False, glow=False, lift=False, metal=False):
    """Plain material of the phone: one picture, one colour. page = the picture is written by the game.
    metal = the alpha of the picture says where it is metal.
    lift = the cord: each point travels by the way kept in its second and third UV (metres, Blender axes)."""
    lib, path = u.MaterialEditingLibrary, f'{ART}/{name}'
    m = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else \
        u.AssetToolsHelpers.get_asset_tools().create_asset(name, ART, u.Material, u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    def node(cls, **props):
        e = lib.create_material_expression(m, cls)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e
    def join(cls, a, b, out_a='', out_b=''):
        e = node(cls)
        lib.connect_material_expressions(a, out_a, e, 'A')
        lib.connect_material_expressions(b, out_b, e, 'B')
        return e
    colour = node(u.MaterialExpressionConstant3Vector, constant=u.LinearColor(*tone, 1))
    if picture:
        ink = node(u.MaterialExpressionTextureSampleParameter2D, texture=picture, parameter_name='Page') if page else node(u.MaterialExpressionTextureSample, texture=picture)
        colour = join(u.MaterialExpressionMultiply, ink, colour, 'RGB')
        if metal:
            lib.connect_material_property(ink, 'A', u.MaterialProperty.MP_METALLIC)
    lib.connect_material_property(colour, '', u.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(node(u.MaterialExpressionConstant, r=rough), '', u.MaterialProperty.MP_ROUGHNESS)
    if glow:
        lit = join(u.MaterialExpressionMultiply, colour, node(u.MaterialExpressionScalarParameter, parameter_name='Glow', default_value=0))
        lib.connect_material_property(lit, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    if lift:
        def part(index, green):
            uv = node(u.MaterialExpressionTextureCoordinate, coordinate_index=index)
            mask = node(u.MaterialExpressionComponentMask, r=not green, g=green, b=False, a=False)
            lib.connect_material_expressions(uv, '', mask, '')
            return mask
        # The import turns V round and Y with it: Unreal Y = -Blender Y = V - 1.
        side = node(u.MaterialExpressionAdd, const_b=-1)
        lib.connect_material_expressions(part(1, True), '', side, 'A')
        way = join(u.MaterialExpressionAppendVector, join(u.MaterialExpressionAppendVector, part(1, False), side), part(2, False))
        world = node(u.MaterialExpressionTransform, transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
                     transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
        lib.connect_material_expressions(way, '', world, '')
        lifted = node(u.MaterialExpressionScalarParameter, parameter_name='Lift', default_value=0)
        size = node(u.MaterialExpressionMultiply, const_b=100)
        lib.connect_material_expressions(lifted, '', size, 'A')
        lib.connect_material_property(join(u.MaterialExpressionMultiply, world, size), '', u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    lib.recompile_material(m)
    assert u.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


PHONE = V(336, 3, 78)  # middle of the phone, on the middle bench


def phone():
    """The phone of the PHONE page, light version of the still approved on 2026-12-22. Assets/Interface/Menu/Basement/Phone."""
    global tag
    pose = json.load(open(os.path.join(SOURCE, 'Phone/pose.json')))
    looks = {}
    for name in ('T_Phone', 'T_PhoneHandset', 'T_PhoneDesk', 'T_PhoneInk'):
        looks[name] = bring(f'Phone/{name}.png', name)
    ink = looks['T_PhoneInk']
    # The page is written from this picture alone: ink in the alpha, no smaller copies.
    for k, v in dict(srgb=False, compression_settings=u.TextureCompressionSettings.TC_DEFAULT, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS).items():
        ink.set_editor_property(k, v)
    for picture in looks.values():
        assert u.EditorAssetLibrary.save_loaded_asset(picture, False)
    skin, hold = surface('M_Phone', .42, looks['T_Phone']), surface('M_PhoneHandset', .42, looks['T_PhoneHandset'])
    dress = {
        'Body': skin, 'Key': skin, 'Handset': hold, 'Desk': surface('M_PhoneDesk', .85, looks['T_PhoneDesk']),
        'Lamp': surface('M_PhoneLamp', .2, tone=(1, .40, .012), glow=True),
        'Cord': surface('M_PhoneCord', .42, looks['T_PhoneHandset'], lift=True),
        'Page': surface('M_PhonePage', .9, load('/Engine/EngineResources/WhiteSquareTexture'), tone=(.50, .46, .37), page=True)}
    tool = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for name, material in dress.items():
        mesh = bring(f'Phone/fbx/SM_Phone{name}.fbx', f'SM_Phone{name}')
        build = tool.get_lod_build_settings(mesh, 0)
        for k, v in dict(generate_lightmap_u_vs=False, use_full_precision_u_vs=name == 'Cord', recompute_normals=False).items():
            build.set_editor_property(k, v)
        tool.set_lod_build_settings(mesh, 0, build)
        mesh.set_material(0, material)
        assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
        tag = 'Phone' + name
        # Blender X is right and Y is away; here X is away and Y is right.
        a = spawn(u.StaticMeshActor, PHONE + (V(*pose['handset']) if name == 'Handset' else V()), rot(0, 90, 0))
        c = a.static_mesh_component
        c.set_mobility(u.ComponentMobility.MOVABLE if name not in ('Body', 'Desk') else u.ComponentMobility.STATIC)
        c.set_static_mesh(mesh)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_editor_property('force_mip_streaming', True)
        if name == 'Cord':
            c.set_editor_property('bounds_scale', 4)
        if name in ('Lamp', 'Page'):
            c.set_cast_shadow(False)
        size = mesh.get_bounding_box()
        u.log(f'MENU_PHONE {name} uv={tool.get_num_uv_channels(mesh, 0)} low={size.min} high={size.max}')
    for name in ('first_line', 'last_line', 'page', 'caption'):
        tag = 'PhoneAt_' + name
        spawn(u.TargetPoint, PHONE + V(*pose[name]), rot())
    tag = ''


CABINET, HINGE = V(410, -400, 120), V(-9.65, 0, 0)  # on the wall, left of the bench


def ink_surface(name, skin, grain, paint):
    """Material of what the game prints on the cabinet. Black is not printed: a paper leaves it out, and the paint shows the door there."""
    lib, path = u.MaterialEditingLibrary, f'{ART}/{name}'
    m = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else \
        u.AssetToolsHelpers.get_asset_tools().create_asset(name, ART, u.Material, u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    def node(cls, **props):
        e = lib.create_material_expression(m, cls)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e
    def join(cls, a, b, out_a='', out_b='', **props):
        e = node(cls, **props)
        lib.connect_material_expressions(a, out_a, e, 'A')
        lib.connect_material_expressions(b, out_b, e, 'B')
        return e
    def picture(texture, uv, linear=False):
        e = node(u.MaterialExpressionTextureSample, texture=texture,
                 sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR if linear else u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        lib.connect_material_expressions(node(u.MaterialExpressionTextureCoordinate, coordinate_index=uv), '', e, 'UVs')
        return e
    ink = node(u.MaterialExpressionTextureSampleParameter2D, texture=load('/Engine/EngineResources/Black'), parameter_name='Page')
    wear = picture(grain, 1, True)
    top = join(u.MaterialExpressionMax, join(u.MaterialExpressionMax, ink, ink, 'R', 'G'), ink, '', 'B')
    if paint:
        there = node(u.MaterialExpressionMultiply, const_b=1.6)
        lib.connect_material_expressions(top, '', there, 'A')
        clamp = node(u.MaterialExpressionSaturate)
        lib.connect_material_expressions(there, '', clamp, '')
        colour = join(u.MaterialExpressionLinearInterpolate, picture(skin, 2), ink, 'RGB', 'RGB')
        lib.connect_material_expressions(join(u.MaterialExpressionMultiply, clamp, wear, '', 'G'), '', colour, 'Alpha')
    else:
        shade = node(u.MaterialExpressionLinearInterpolate, const_a=.72, const_b=1.12)
        lib.connect_material_expressions(wear, 'R', shade, 'Alpha')
        colour = join(u.MaterialExpressionMultiply, ink, shade, 'RGB')
        cut = node(u.MaterialExpressionMultiply, const_b=250)
        lib.connect_material_expressions(top, '', cut, 'A')
        m.set_editor_property('blend_mode', u.BlendMode.BLEND_MASKED)
        lib.connect_material_property(cut, '', u.MaterialProperty.MP_OPACITY_MASK)
    lib.connect_material_property(colour, '', u.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(node(u.MaterialExpressionConstant, r=.5 if paint else .62), '', u.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(m)
    assert u.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


def guild():
    """The key cabinet of the GUILD page, light version of the still approved on 2026-12-23. Assets/Interface/Menu/Basement/Guild."""
    global tag
    pose = json.load(open(os.path.join(SOURCE, 'Guild/pose.json')))
    skin, grain = bring('Guild/T_GuildSkin.png', 'T_GuildSkin'), bring('Guild/T_GuildGrain.png', 'T_GuildGrain')
    grain.set_editor_property('srgb', False)
    for picture in (skin, grain):
        assert u.EditorAssetLibrary.save_loaded_asset(picture, False)
    metal = surface('M_GuildSkin', .5, skin, metal=True)
    prints, paint = ink_surface('M_GuildPrint', skin, grain, False), ink_surface('M_GuildPaint', skin, grain, True)
    tool = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for name in pose['triangles']:
        short = name[len('SM_Guild'):]
        printed = short.startswith('Print')
        mesh = bring(f'Guild/fbx/{name}.fbx', name)
        build = tool.get_lod_build_settings(mesh, 0)
        for k, v in dict(generate_lightmap_u_vs=False, use_full_precision_u_vs=printed, recompute_normals=False).items():
            build.set_editor_property(k, v)
        tool.set_lod_build_settings(mesh, 0, build)
        mesh.set_material(0, paint if short == 'PrintPaint' else prints if printed else metal)
        assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
        tag = 'Guild' + short
        door = short.startswith(('Door', 'Card')) or short in ('PrintPaint', 'PrintCard', 'PrintHub', 'PrintNone', 'PrintEdit')
        # The door waits shut: half a turn from the way it was modelled.
        a = spawn(u.StaticMeshActor, CABINET + (HINGE if door else V()), rot(0, -90 if door else 90, 0))
        c = a.static_mesh_component
        c.set_mobility(u.ComponentMobility.STATIC if short == 'Body' else u.ComponentMobility.MOVABLE)
        c.set_static_mesh(mesh)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_editor_property('force_mip_streaming', True)
        if printed:
            c.set_cast_shadow(False)
        if short not in ('Body', 'Door'):
            c.set_visibility(False)
        size = mesh.get_bounding_box()
        u.log(f'MENU_GUILD {short} uv={tool.get_num_uv_channels(mesh, 0)} low={size.min} high={size.max}')
    tag = ''


BENCH, SKEW = V(215, 427, 78.3), 2.2  # middle of the hinge line of the case, on its own bench by the right wall


def store():
    """The hard case of the STORE page, light version of the stills approved on 2026-12-23. Assets/Interface/Menu/Basement/Store."""
    global tag
    prop(GAME + 'Equipment/Cash/SM_CashTable', 215, 414, 0)
    pose = json.load(open(os.path.join(SOURCE, 'Store/pose.json')))
    skin, art = bring('Store/T_StoreSkin.png', 'T_StoreSkin'), bring('Store/T_StoreArt.png', 'T_StoreArt')
    # Only the written picture reads the art: no smaller copies.
    for k, v in dict(compression_settings=u.TextureCompressionSettings.TC_BC7, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
                     lod_group=u.TextureGroup.TEXTUREGROUP_UI, never_stream=True).items():
        art.set_editor_property(k, v)
    for picture in (skin, art):
        assert u.EditorAssetLibrary.save_loaded_asset(picture, False)
    shell = surface('M_StoreSkin', .55, skin, metal=True)
    prints = surface('M_StorePrint', .7, load('/Engine/EngineResources/Black'), page=True)
    tool = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for name in pose['triangles']:
        short = name[len('SM_Store'):]
        printed = short.startswith('Print')
        mesh = bring(f'Store/fbx/{name}.fbx', name)
        build = tool.get_lod_build_settings(mesh, 0)
        for k, v in dict(generate_lightmap_u_vs=False, use_full_precision_u_vs=printed, recompute_normals=False).items():
            build.set_editor_property(k, v)
        tool.set_lod_build_settings(mesh, 0, build)
        mesh.set_material(0, prints if printed else shell)
        assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
        tag = 'Store' + short
        # The menu puts every piece in its place on the first picture. Shut, only the case and its lid are there.
        a = spawn(u.StaticMeshActor, BENCH + (V(0, 0, pose['lid'][2]) if short == 'Lid' else V()), rot(0, 180 + SKEW, 0))
        c = a.static_mesh_component
        c.set_mobility(u.ComponentMobility.STATIC if short == 'Case' else u.ComponentMobility.MOVABLE)
        c.set_static_mesh(mesh)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_editor_property('force_mip_streaming', True)
        if short not in ('Case', 'Lid'):
            c.set_visibility(False)
        size = mesh.get_bounding_box()
        u.log(f'MENU_STORE {short} uv={tool.get_num_uv_channels(mesh, 0)} low={size.min} high={size.max}')
    tag = ''


PLATE = V(400.5, -121, 163)  # middle of the plate of the electrical panel, on the wall over the map
# What the picture has to be before the exposure, the tone curve and the colour table of the basement (grade() and camera()),
# so that the panel reaches the screen with its approved colours. Fitted to the same table and to the curve of the engine.
UNTONE = """
static const float Steps[16] = {0,0,0,2,6,16,28,43,60,80,103,128,155,186,219,255};
static const float C[8] = {-1.11996e-07,-4.172896e-06,-4.792177e-05,-9.303445e-05,.0015873393,.0090475964,.2494735214,-.2112621722};
float3 V = 0;
for (int K = 0; K < 3; K++)
{
    float X = saturate(d[K]) * 255;
    for (int I = 2; I < 15; I++)
        if (X > Steps[I]) V[K] = (I + saturate((X - Steps[I]) / (Steps[I + 1] - Steps[I]))) / 15;
}
float3 Y = lerp(V / 12.92, pow((V + .055) / 1.055, 2.4), step(.04045, V));
float3 A = float3(dot(Y, float3(.77018858,.07547981,.15387853)), dot(Y, float3(.02601219,.81691678,.15142608)), dot(Y, float3(.00724624,-.02860866,1.00417444)));
A = clamp(A, .0004, .99);
float3 U = log2(A / (1.0377306 - A));
float3 P = C[0];
for (int J = 1; J < 8; J++) P = P * U + C[J];
P = pow(float3(10, 10, 10), P);
float3 X3 = float3(dot(P, float3(1.49155356,-.23471229,-.26349811)), dot(P, float3(-.10619506,1.34456252,-.24053766)), dot(P, float3(-.07079051,-.18348827,1.26714448)));
return max(X3, 0) * saturate(max(d.r, max(d.g, d.b)) * 128);
"""


def settings():
    """The electrical panel of the SETTINGS page, light version of the preview approved on 2026-12-23. Assets/Interface/Menu/Basement/Settings."""
    global tag
    source, folder = os.path.join(SOURCE, 'Settings'), GAME + 'Art/Menu/Settings'
    # Pictures of the page: the menu and the match draw them, nothing in the level uses them.
    for name in ('Plate', 'Match', 'Lid', 'Parts', 'Keys', 'Notes', 'Sheets', 'Paper'):
        task = u.AssetImportTask()
        for k, v in dict(filename=f'{source}/T_Panel{name}.png', destination_path=folder, destination_name=f'T_Panel{name}', automated=True,
                         replace_existing=True, save=False).items():
            task.set_editor_property(k, v)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        picture = load(f'{folder}/T_Panel{name}')
        packing = u.TextureCompressionSettings.TC_EDITOR_ICON if name == 'Paper' else u.TextureCompressionSettings.TC_BC7
        for k, v in dict(compression_settings=packing, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS, lod_group=u.TextureGroup.TEXTUREGROUP_UI,
                         never_stream=True, srgb=True).items():
            picture.set_editor_property(k, v)
        assert u.EditorAssetLibrary.save_loaded_asset(picture, False)
    lib, path = u.MaterialEditingLibrary, ART + '/M_SettingsPage'
    m = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else \
        u.AssetToolsHelpers.get_asset_tools().create_asset('M_SettingsPage', ART, u.Material, u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    def node(cls, **props):
        e = lib.create_material_expression(m, cls)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e
    face = node(u.MaterialExpressionTextureSampleParameter2D, texture=load('/Engine/EngineResources/Black'), parameter_name='Page')
    entry = u.CustomInput()
    entry.set_editor_property('input_name', 'd')
    bare = node(u.MaterialExpressionCustom, code=UNTONE, output_type=u.CustomMaterialOutputType.CMOT_FLOAT3, inputs=[entry], description='Untone')
    lit, exposed = node(u.MaterialExpressionMultiply), node(u.MaterialExpressionEyeAdaptationInverse)
    lamp = node(u.MaterialExpressionScalarParameter, parameter_name='Light', default_value=.04)
    for a, out, b, into in ((face, 'RGB', bare, 'd'), (bare, '', lit, 'A'), (lamp, '', lit, 'B'), (lit, '', exposed, '')):
        assert lib.connect_material_expressions(a, out, b, into), into
    assert lib.connect_material_property(exposed, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(m)
    assert u.EditorAssetLibrary.save_loaded_asset(m, False)
    cost = lib.get_statistics(m)
    u.log(f'MENU_SETTINGS page pixel={cost.num_pixel_shader_instructions}')
    assert cost.num_pixel_shader_instructions, 'M_SettingsPage does not compile'

    pose = json.load(open(source + '/pose.json'))
    hinge, latch = V(*pose['hinge']), V(*pose['latch'])
    # The door waits shut: half a turn from the way it was modelled.
    places = dict(Body=PLATE, Page=PLATE, Lid=PLATE + hinge, Latch=PLATE + hinge - latch)
    tool = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for name in pose['triangles']:
        short = name[len('SM_Panel'):]
        mesh = bring(f'Settings/fbx/{name}.fbx', name)
        build = tool.get_lod_build_settings(mesh, 0)
        for k, v in dict(generate_lightmap_u_vs=False, use_full_precision_u_vs=short == 'Page', recompute_normals=False).items():
            build.set_editor_property(k, v)
        tool.set_lod_build_settings(mesh, 0, build)
        if short in ('Body', 'Lid'):
            # The slats and the bolt lie half a millimetre over the door: keep them exact at any distance.
            nanite = mesh.get_editor_property('nanite_settings')
            nanite.set_editor_property('enabled', False)
            tool.set_nanite_settings(mesh, nanite, True)
        # The paint of the key cabinet.
        mesh.set_material(0, m if short == 'Page' else load(ART + '/M_GuildSkin'))
        assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
        tag = 'Settings' + short
        a = spawn(u.StaticMeshActor, places[short], rot(0, 90 if short in ('Body', 'Page') else -90, 0))
        c = a.static_mesh_component
        c.set_mobility(u.ComponentMobility.STATIC if short == 'Body' else u.ComponentMobility.MOVABLE)
        c.set_static_mesh(mesh)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_editor_property('force_mip_streaming', True)
        if short == 'Page':
            c.set_cast_shadow(False)
        size = mesh.get_bounding_box()
        u.log(f'MENU_SETTINGS {short} low={size.min} high={size.max}')
    tag = ''


FOLDER, LEAN = V(-60, 410, 78.05), 2.5  # middle of the fold of the police file, on its own bench by the right wall


def ink_only(name):
    """Print of the game straight on the card: the dark part of the picture stays, the white part is not there."""
    lib, path = u.MaterialEditingLibrary, f'{ART}/{name}'
    m = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else \
        u.AssetToolsHelpers.get_asset_tools().create_asset(name, ART, u.Material, u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    page, bare = (lib.create_material_expression(m, c) for c in (u.MaterialExpressionTextureSampleParameter2D, u.MaterialExpressionOneMinus))
    page.set_editor_property('texture', load('/Engine/EngineResources/WhiteSquareTexture'))
    page.set_editor_property('parameter_name', 'Page')
    tone, rough = (lib.create_material_expression(m, c) for c in (u.MaterialExpressionConstant3Vector, u.MaterialExpressionConstant))
    tone.set_editor_property('constant', u.LinearColor(.022, .020, .020, 1))
    rough.set_editor_property('r', .85)
    m.set_editor_property('blend_mode', u.BlendMode.BLEND_MASKED)
    lib.connect_material_expressions(page, 'R', bare, '')
    for part, where in ((bare, 'OPACITY_MASK'), (tone, 'BASE_COLOR'), (rough, 'ROUGHNESS')):
        assert lib.connect_material_property(part, '', getattr(u.MaterialProperty, 'MP_' + where))
    lib.recompile_material(m)
    assert u.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


def police_file():
    """The folder of the POLICE FILE page, light version of the still approved on 2026-12-22. Assets/Interface/Menu/Basement/File."""
    global tag
    tag = 'FileBench'
    prop(GAME + 'Equipment/Cash/SM_CashTable', -60, 414, 0)
    tag = ''
    pose = json.load(open(os.path.join(SOURCE, 'File/pose.json')))
    skin, blank = bring('File/T_File.png', 'T_File'), load('/Engine/EngineResources/WhiteSquareTexture')
    assert u.EditorAssetLibrary.save_loaded_asset(skin, False)
    card, steel = surface('M_File', .85, skin), surface('M_FileSteel', .32, skin, metal=True)
    paper_tone = (.50, .46, .37)
    dress = dict(Back=card, Cover=card, Clips=steel, Lighter=steel, Left=surface('M_FilePage', .9, blank, tone=paper_tone, page=True),
                 Right=surface('M_FileSheet', .9, blank, tone=paper_tone, page=True, lift=True),
                 Photo=surface('M_FilePhoto', .36, blank, tone=(.62, .60, .56), page=True), Stamp=ink_only('M_FileStamp'))
    assert set(dress) == {name[len('SM_File'):] for name in pose['triangles']}
    tool = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for short, material in dress.items():
        mesh = bring(f'File/fbx/SM_File{short}.fbx', f'SM_File{short}')
        build = tool.get_lod_build_settings(mesh, 0)
        for k, v in dict(generate_lightmap_u_vs=False, use_full_precision_u_vs=short in ('Left', 'Right'), recompute_normals=False).items():
            build.set_editor_property(k, v)
        tool.set_lod_build_settings(mesh, 0, build)
        mesh.set_material(0, material)
        assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
        # The menu puts every piece that moves in its place on the first picture. The sheet below is the same mesh.
        for name in (short, 'Under') if short == 'Right' else (short,):
            tag = 'File' + name
            a = spawn(u.StaticMeshActor, FOLDER, rot(0, 180 + LEAN, 0))
            c = a.static_mesh_component
            c.set_mobility(u.ComponentMobility.STATIC if name in ('Back', 'Lighter') else u.ComponentMobility.MOVABLE)
            c.set_static_mesh(mesh)
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            c.set_editor_property('force_mip_streaming', True)
            if name in ('Stamp', 'Under'):
                c.set_cast_shadow(False)
            if name == 'Under':
                c.set_visibility(False)
            if short == 'Right':
                c.set_editor_property('bounds_scale', 2)
        size = mesh.get_bounding_box()
        u.log(f'MENU_FILE {short} uv={tool.get_num_uv_channels(mesh, 0)} low={size.min} high={size.max}')
    tag = ''


SHELF = V(-250, 448, 0)  # middle of the shelf on the right wall, at the floor


def relief_surface(name, picture, relief):
    """Colour with metal in its alpha, and a second picture with the normal in red and green and the roughness in blue."""
    lib, path = u.MaterialEditingLibrary, f'{ART}/{name}'
    m = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else \
        u.AssetToolsHelpers.get_asset_tools().create_asset(name, ART, u.Material, u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    def node(cls, *inputs, **props):
        e = lib.create_material_expression(m, cls)
        for k, v in props.items():
            e.set_editor_property(k, v)
        for (source, out), into in inputs:
            assert lib.connect_material_expressions(source, out, e, into), (name, into)
        return e
    ink = node(u.MaterialExpressionTextureSample, texture=picture)
    shape = node(u.MaterialExpressionTextureSample, texture=relief, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    # Blender's green goes up and Unreal's goes down.
    x = node(u.MaterialExpressionLinearInterpolate, ((shape, 'R'), 'Alpha'), const_a=-1, const_b=1)
    y = node(u.MaterialExpressionLinearInterpolate, ((shape, 'G'), 'Alpha'), const_a=1, const_b=-1)
    slope = node(u.MaterialExpressionAppendVector, ((x, ''), 'A'), ((y, ''), 'B'))
    normal = node(u.MaterialExpressionDeriveNormalZ, ((slope, ''), ''))
    for source, out, where in ((ink, 'RGB', 'BASE_COLOR'), (ink, 'A', 'METALLIC'), (shape, 'B', 'ROUGHNESS'), (normal, '', 'NORMAL')):
        assert lib.connect_material_property(source, out, getattr(u.MaterialProperty, 'MP_' + where)), (name, where)
    lib.recompile_material(m)
    assert u.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


def stain(name, picture):
    """Dirt around the clean patch of the wall: the alpha of the picture says how much."""
    lib, path = u.MaterialEditingLibrary, f'{ART}/{name}'
    m = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else \
        u.AssetToolsHelpers.get_asset_tools().create_asset(name, ART, u.Material, u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    m.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    ink = lib.create_material_expression(m, u.MaterialExpressionTextureSample)
    ink.set_editor_property('texture', picture)
    rough = lib.create_material_expression(m, u.MaterialExpressionConstant)
    rough.set_editor_property('r', .95)
    for source, out, where in ((ink, 'RGB', 'BASE_COLOR'), (ink, 'A', 'OPACITY'), (rough, '', 'ROUGHNESS')):
        assert lib.connect_material_property(source, out, getattr(u.MaterialProperty, 'MP_' + where)), (name, where)
    lib.recompile_material(m)
    assert u.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


def shelf():
    """The SHELF page, light version of the picture approved on 2026-12-22. Assets/Interface/Menu/Basement/Shelf."""
    global tag
    pose = json.load(open(os.path.join(SOURCE, 'Shelf/pose.json')))
    # The slabs of the other walls: this one is a single stretched cube.
    tag = 'ShelfWall'
    concrete = GAME + 'Environments/Studies/KnollPolyHaven/M_Knoll_Concrete_PH'
    for i in range(3):
        for k in range(3):
            slab(SHELF.x + 120 * (i - 1), SHELF.y + 1.5, k * 120, 119, 3, 119, concrete, (i + k) % 2 * 180)
    skins = {}
    for name in ('T_ShelfThings', 'T_ShelfBoards'):
        colour, relief = bring(f'Shelf/{name}.png', name), bring(f'Shelf/{name}Relief.png', name + 'Relief')
        relief.set_editor_property('srgb', False)
        relief.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_MASKS)
        for picture in (colour, relief):
            assert u.EditorAssetLibrary.save_loaded_asset(picture, False)
        skins[name] = relief_surface(name.replace('T_', 'M_'), colour, relief)
    dirt = bring('Shelf/source/wall-mark.png', 'T_ShelfMark')
    assert u.EditorAssetLibrary.save_loaded_asset(dirt, False)
    dress = dict(Boards=skins['T_ShelfBoards'], Labels=ink_surface('M_ShelfLabels', None, load(f'{ART}/T_GuildGrain'), False), Mark=stain('M_ShelfMark', dirt))
    tool = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for full in pose['triangles']:
        short = full[len('SM_Shelf'):]
        mesh = bring(f'Shelf/fbx/{full}.fbx', full)
        build = tool.get_lod_build_settings(mesh, 0)
        for k, v in dict(generate_lightmap_u_vs=False, recompute_normals=False).items():
            build.set_editor_property(k, v)
        tool.set_lod_build_settings(mesh, 0, build)
        mesh.set_material(0, dress.get(short, skins['T_ShelfThings']))
        assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
        tag = 'Shelf' + short
        x, y, z = pose['at'][full]
        a = spawn(u.StaticMeshActor, V(SHELF.x - x, SHELF.y - y, z), rot(0, 180, 0))
        c = a.static_mesh_component
        c.set_mobility(u.ComponentMobility.STATIC if short in dress else u.ComponentMobility.MOVABLE)
        c.set_static_mesh(mesh)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_editor_property('force_mip_streaming', True)
        if short in ('Labels', 'Mark'):
            c.set_cast_shadow(False)
        size = mesh.get_bounding_box()
        u.log(f'MENU_SHELF {short} uv={tool.get_num_uv_channels(mesh, 0)} low={size.min} high={size.max}')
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


PAGES = {'police_file': ('File', police_file), 'shelf': ('Shelf', shelf)}


def one_page(first, build):
    assert u.EditorLoadingAndSavingUtils.load_map(MAP)
    for a in actors.get_all_level_actors():
        if a.tags and str(a.tags[0]).startswith(first):
            actors.destroy_actor(a)
    build()
    assert u.EditorLoadingAndSavingUtils.save_map(u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(), MAP)
    u.log(f'MENU_BASEMENT saved actors={len(actors.get_all_level_actors())}')


def main():
    global tag
    if only := os.environ.get('MENU_ONLY'):
        return one_page(*PAGES[only])
    u.EditorLoadingAndSavingUtils.new_blank_map(False)
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    assert '/Game/' not in world.get_path_name(), world.get_path_name()  # never build inside a game map
    room()
    world_map()
    phone()
    guild()
    store()
    settings()
    police_file()
    shelf()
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
