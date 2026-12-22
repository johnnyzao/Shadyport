"""Import decoration pieces into Unreal. Set SHADYPORT_PROP to the piece folder, or to several separated by ";",
and run through the test queue:

python Tools/RunTest.py -n 1 -- <UnrealEditor-Cmd.exe> <Shadyport.uproject> "-ExecutePythonScript=<this file>"
    -RenderOffscreen -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics -abslog=<log>

-run=pythonscript does not work: the static mesh subsystem would not exist. Each piece ends with PROP_IMPORT PASS and the run
with PROP_IMPORT DONE.
"""
from pathlib import Path
import json
import os
import unreal as u

tools, lib, edit = u.AssetToolsHelpers.get_asset_tools(), u.EditorAssetLibrary, u.MaterialEditingLibrary
sm = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
assert sm, 'Use -ExecutePythonScript, so the static mesh subsystem exists'
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')


def put(obj, **values):
    for key, value in values.items(): obj.set_editor_property(key, value)
    return obj


def load(DEST, file, name, options=None):
    task = put(u.AssetImportTask(), filename=str(file), destination_path=DEST, destination_name=name, automated=True,
               save=False, replace_existing=True, replace_existing_settings=True)
    if options: put(task, options=options)
    tools.import_asset_tasks([task])
    asset = lib.load_asset(f'{DEST}/{name}')
    assert asset, file
    return asset


def material(DEST, FAMILY, sheet):
    """The sheet is imported once, from the folder that owns it. Other pieces already depend on it, so it is never redone here."""
    name = 'M_' + FAMILY
    path = f'{DEST}/{name}'
    if lib.does_asset_exist(path): return lib.load_asset(path)
    m = tools.create_asset(name, DEST, u.Material, u.MaterialFactoryNew())
    C, T, P = u.TextureCompressionSettings, u.MaterialSamplerType, u.MaterialProperty
    for i, (tag, comp, kind, pins) in enumerate([
            ('BaseColor', C.TC_DEFAULT, T.SAMPLERTYPE_COLOR, [('RGB', P.MP_BASE_COLOR)]),
            ('Normal', C.TC_NORMALMAP, T.SAMPLERTYPE_NORMAL, [('RGB', P.MP_NORMAL)]),
            ('ORM', C.TC_MASKS, T.SAMPLERTYPE_MASKS, [('R', P.MP_AMBIENT_OCCLUSION), ('G', P.MP_ROUGHNESS), ('B', P.MP_METALLIC)])]):
        tex = load(DEST, sheet / f'T_{FAMILY}_{tag}.png', f'T_{FAMILY}_{tag}')
        # OpenGL source: green is inverted here, once.
        put(tex, srgb=tag == 'BaseColor', compression_settings=comp, flip_green_channel=tag == 'Normal')
        assert lib.save_loaded_asset(tex, False)
        node = put(edit.create_material_expression(m, u.MaterialExpressionTextureSample, -600, i*300), texture=tex, sampler_type=kind)
        for out, prop in pins: assert edit.connect_material_property(node, out, prop)
    # Street and yard pieces are drawn in batches; without this mark the game shows them grey.
    edit.set_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    edit.recompile_material(m)
    assert lib.save_loaded_asset(m, False)
    return m


def pane(DEST, name):
    """Clear glass without maps, for a mesh whose rule names it in "glass"."""
    path = f'{DEST}/{name}'
    if lib.does_asset_exist(path): return lib.load_asset(path)
    m = put(tools.create_asset(name, DEST, u.Material, u.MaterialFactoryNew()), blend_mode=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True)
    P = u.MaterialProperty
    tint = put(edit.create_material_expression(m, u.MaterialExpressionConstant3Vector, -400, 0), constant=u.LinearColor(.55, .68, .7, 1))
    assert edit.connect_material_property(tint, '', P.MP_BASE_COLOR)
    for i, (value, prop) in enumerate([(.12, P.MP_OPACITY), (.08, P.MP_ROUGHNESS)]):
        node = put(edit.create_material_expression(m, u.MaterialExpressionConstant, -400, 200 + i*120), r=value)
        assert edit.connect_material_property(node, '', prop)
    edit.recompile_material(m)
    assert lib.save_loaded_asset(m, False)
    return m


def piece(HERE):
    S = json.loads((HERE / 'prop.json').read_text(encoding='utf-8'))
    DEST, ID = '/Game/Shadyport/Environments/' + S.get('content', 'Interiors'), S['id']
    tris = json.loads((HERE / 'fbx/triangles.json').read_text())
    shared = material(DEST, S['family'], HERE / S.get('sheet', '.'))
    for suffix, rule in S['meshes'].items():
        name = f'SM_{ID}{suffix}'
        opt = put(u.FbxImportUI(), automated_import_should_detect_type=False, import_mesh=True, import_as_skeletal=False,
                  mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_materials=False, import_textures=False, import_animations=False)
        put(opt.static_mesh_import_data, combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False,
            build_nanite=False, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        mesh = load(DEST, HERE / f'fbx/{name}_L0.fbx', name, opt)
        for i in (1, 2): assert sm.import_lod(mesh, i, str(HERE / f'fbx/{name}_L{i}.fbx')) == i
        assert len(mesh.get_editor_property('static_materials')) == 1
        mesh.set_material(0, pane(DEST, rule['glass']) if 'glass' in rule else shared)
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


folders = [Path(f) for f in os.environ['SHADYPORT_PROP'].split(';') if f]
for folder in folders: piece(folder)
u.log(f'PROP_IMPORT DONE {len(folders)}')
