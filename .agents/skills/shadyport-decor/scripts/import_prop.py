"""Import a decoration piece into Unreal. Set SHADYPORT_PROP to the piece folder and run through the test queue:

python Tools/RunTest.py -n 1 -- <UnrealEditor-Cmd.exe> <Shadyport.uproject> "-ExecutePythonScript=<this file>"
    -RenderOffscreen -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics -abslog=<log>

-run=pythonscript does not work: the static mesh subsystem would not exist. Ends with PROP_IMPORT PASS.
"""
from pathlib import Path
import json
import os
import unreal as u

HERE = Path(os.environ['SHADYPORT_PROP'])
S = json.loads((HERE / 'prop.json').read_text(encoding='utf-8'))
DEST = '/Game/Shadyport/Environments/' + S.get('content', 'Interiors')
ID, FAMILY = S['id'], S['family']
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
    name = 'M_' + FAMILY
    path = f'{DEST}/{name}'
    # A piece that borrows a sheet never touches it: other pieces already depend on it.
    if S.get('sheet', '.') != '.':
        found = lib.load_asset(path)
        assert found, f'{path} is missing: import the piece that owns the sheet first'
        return found
    m = lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name, DEST, u.Material, u.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    C, T, P = u.TextureCompressionSettings, u.MaterialSamplerType, u.MaterialProperty
    for i, (tag, comp, kind, pins) in enumerate([
            ('BaseColor', C.TC_DEFAULT, T.SAMPLERTYPE_COLOR, [('RGB', P.MP_BASE_COLOR)]),
            ('Normal', C.TC_NORMALMAP, T.SAMPLERTYPE_NORMAL, [('RGB', P.MP_NORMAL)]),
            ('ORM', C.TC_MASKS, T.SAMPLERTYPE_MASKS, [('R', P.MP_AMBIENT_OCCLUSION), ('G', P.MP_ROUGHNESS), ('B', P.MP_METALLIC)])]):
        tex = load(HERE / f'T_{FAMILY}_{tag}.png', f'T_{FAMILY}_{tag}')
        # OpenGL source: green is inverted here, once.
        put(tex, srgb=tag == 'BaseColor', compression_settings=comp, flip_green_channel=tag == 'Normal')
        assert lib.save_loaded_asset(tex, False)
        node = put(edit.create_material_expression(m, u.MaterialExpressionTextureSample, -600, i*300), texture=tex, sampler_type=kind)
        for out, prop in pins: assert edit.connect_material_property(node, out, prop)
    edit.recompile_material(m)
    assert lib.save_loaded_asset(m, False)
    return m


shared = material()
for suffix, rule in S['meshes'].items():
    name = f'SM_{ID}{suffix}'
    opt = put(u.FbxImportUI(), automated_import_should_detect_type=False, import_mesh=True, import_as_skeletal=False,
              mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_materials=False, import_textures=False, import_animations=False)
    put(opt.static_mesh_import_data, combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False,
        build_nanite=False, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    mesh = load(HERE / f'fbx/{name}_L0.fbx', name, opt)
    for i in (1, 2): assert sm.import_lod(mesh, i, str(HERE / f'fbx/{name}_L{i}.fbx')) == i
    assert len(mesh.get_editor_property('static_materials')) == 1
    mesh.set_material(0, shared)
    assert sm.set_lod_screen_sizes(mesh, S.get('lod_screen', [1., .3, .12])) and sm.get_lod_count(mesh) == 3
    boxes = [put(u.KBoxElem(), center=u.Vector(*b['centre_cm']), x=b['size_cm'][0], y=b['size_cm'][1], z=b['size_cm'][2])
             for b in rule['collision']]
    body = mesh.get_editor_property('body_setup')
    agg = body.get_editor_property('agg_geom')
    put(agg, box_elems=boxes, convex_elems=[])
    put(body, agg_geom=agg)
    assert lib.save_loaded_asset(mesh, False)
    box = mesh.get_bounding_box()
    got, want = [mesh.get_num_triangles(i) for i in range(3)], [tris[f'{name}_L{i}'] for i in range(3)]
    u.log(f'PROP {name} tris={got} box={box.min.to_tuple()} {box.max.to_tuple()}')
    assert got == want, (got, want)
    if not suffix:
        size = [b - a for a, b in zip(box.min.to_tuple(), box.max.to_tuple())]
        width, depth, height = S['size_cm']
        assert all(abs(a - b) < .1 for a, b in zip(size, (depth, width, height))), size
u.log(f'PROP_IMPORT PASS {ID}')
