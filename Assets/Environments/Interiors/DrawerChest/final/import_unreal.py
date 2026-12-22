"""UnrealEditor-Cmd -ExecutePythonScript=<this file> -RenderOffscreen -unattended, through python Tools/RunTest.py -n 1. Ends with DRAWER_CHEST_IMPORT PASS."""
from pathlib import Path
import json
import unreal as u

HERE = Path(__file__).resolve().parent
DEST = '/Game/Shadyport/Environments/Interiors'
tools, lib, edit = u.AssetToolsHelpers.get_asset_tools(), u.EditorAssetLibrary, u.MaterialEditingLibrary
sm = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
assert sm, 'Use -ExecutePythonScript, so the static mesh subsystem exists'
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
tris = json.loads((HERE / 'fbx/triangles.json').read_text())


def put(obj, **values):
    for key, value in values.items(): obj.set_editor_property(key, value)
    return obj


def load(file, name, options=None):
    task = put(u.AssetImportTask(), filename=str(file), destination_path=DEST, destination_name=name, automated=True,
               save=False, replace_existing=True, replace_existing_settings=True)
    if options: put(task, options=options)
    tools.import_asset_tasks([task])
    asset = lib.load_asset(f'{DEST}/{name}')
    assert asset, file
    return asset


def material():
    name, path = 'M_HouseFurniture', f'{DEST}/M_HouseFurniture'
    m = lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name, DEST, u.Material, u.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    C, T, P = u.TextureCompressionSettings, u.MaterialSamplerType, u.MaterialProperty
    for i, (tag, comp, kind, pins) in enumerate([
            ('BaseColor', C.TC_DEFAULT, T.SAMPLERTYPE_COLOR, [('RGB', P.MP_BASE_COLOR)]),
            ('Normal', C.TC_NORMALMAP, T.SAMPLERTYPE_NORMAL, [('RGB', P.MP_NORMAL)]),
            ('ORM', C.TC_MASKS, T.SAMPLERTYPE_MASKS, [('R', P.MP_AMBIENT_OCCLUSION), ('G', P.MP_ROUGHNESS), ('B', P.MP_METALLIC)])]):
        tex = load(HERE / f'T_HouseFurniture_{tag}.png', f'T_HouseFurniture_{tag}')
        # OpenGL source: green is inverted here, once.
        put(tex, srgb=tag == 'BaseColor', compression_settings=comp, flip_green_channel=tag == 'Normal')
        assert lib.save_loaded_asset(tex, False)
        node = put(edit.create_material_expression(m, u.MaterialExpressionTextureSample, -600, i*300), texture=tex, sampler_type=kind)
        for out, prop in pins: assert edit.connect_material_property(node, out, prop)
    edit.recompile_material(m)
    assert lib.save_loaded_asset(m, False)
    return m


wood = material()
SHELL = ((-1.4, 0, 45), (45.2, 80, 90))
DRAWERS = ((.5, 0, 48.4), (40, 73, 76))
# Bottom to top. With these three in place the game opens the chest one drawer at a time.
TRAYS = {f'SM_DrawerChest_Drawer{i}': ((.5, 0, 17 + 28*i), (40, 73, 22)) for i in range(3)}
for name, (centre, size) in {'SM_DrawerChest': SHELL, 'SM_DrawerChest_Body': SHELL, 'SM_DrawerChest_Drawers': DRAWERS, **TRAYS}.items():
    opt = put(u.FbxImportUI(), automated_import_should_detect_type=False, import_mesh=True, import_as_skeletal=False,
              mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_materials=False, import_textures=False, import_animations=False)
    put(opt.static_mesh_import_data, combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False,
        build_nanite=False, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    mesh = load(HERE / f'fbx/{name}_L0.fbx', name, opt)
    for i in (1, 2): assert sm.import_lod(mesh, i, str(HERE / f'fbx/{name}_L{i}.fbx')) == i
    assert len(mesh.get_editor_property('static_materials')) == 1
    mesh.set_material(0, wood)
    assert sm.set_lod_screen_sizes(mesh, [1., .3, .12]) and sm.get_lod_count(mesh) == 3
    body = mesh.get_editor_property('body_setup')
    agg = body.get_editor_property('agg_geom')
    put(agg, box_elems=[put(u.KBoxElem(), center=u.Vector(*centre), x=size[0], y=size[1], z=size[2])], convex_elems=[])
    put(body, agg_geom=agg)
    assert lib.save_loaded_asset(mesh, False)
    box = mesh.get_bounding_box()
    got = [mesh.get_num_triangles(i) for i in range(3)]
    want = [tris[f'{name}_L{i}'] for i in range(3)]
    u.log(f'DRAWER_CHEST {name} tris={got} box={box.min.to_tuple()} {box.max.to_tuple()}')
    assert got == want, (got, want)
    if name == 'SM_DrawerChest':
        for a, b in zip(box.min.to_tuple() + box.max.to_tuple(), (-24, -40, 0, 24, 40, 90)): assert abs(a - b) < .1, box
u.log('DRAWER_CHEST_IMPORT PASS')
