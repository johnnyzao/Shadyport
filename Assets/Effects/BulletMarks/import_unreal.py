"""Import the bullet marks and their rounds into /Game/Shadyport/Effects/BulletMarks. Run through the test queue:

python Tools/RunTest.py -n 1 -- <UnrealEditor-Cmd.exe> <Shadyport.uproject> "-ExecutePythonScript=<this file>"
    -RenderOffscreen -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics -abslog=<log>
"""
from pathlib import Path
import json
import unreal as u

HERE, DEST = Path(__file__).resolve().parent, '/Game/Shadyport/Effects/BulletMarks'
tools, lib, edit = u.AssetToolsHelpers.get_asset_tools(), u.EditorAssetLibrary, u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')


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


C, T, P = u.TextureCompressionSettings, u.MaterialSamplerType, u.MaterialProperty
path = f'{DEST}/M_BulletMarks'
fresh = not lib.does_asset_exist(path)
m = tools.create_asset('M_BulletMarks', DEST, u.Material, u.MaterialFactoryNew()) if fresh else lib.load_asset(path)
if fresh: put(m, blend_mode=u.BlendMode.BLEND_MASKED, opacity_mask_clip_value=.4)
for i, (tag, comp, kind, pins) in enumerate([
        ('BaseColor', C.TC_DEFAULT, T.SAMPLERTYPE_COLOR, [('RGB', P.MP_BASE_COLOR), ('A', P.MP_OPACITY_MASK)]),
        ('Normal', C.TC_NORMALMAP, T.SAMPLERTYPE_NORMAL, [('RGB', P.MP_NORMAL)]),
        ('ORM', C.TC_MASKS, T.SAMPLERTYPE_MASKS, [('R', P.MP_AMBIENT_OCCLUSION), ('G', P.MP_ROUGHNESS), ('B', P.MP_METALLIC)])]):
    tex = load(HERE / f'T_BulletMarks_{tag}.png', f'T_BulletMarks_{tag}')
    # OpenGL source: green is inverted here, once.
    put(tex, srgb=tag == 'BaseColor', compression_settings=comp, flip_green_channel=tag == 'Normal')
    assert lib.save_loaded_asset(tex, False)
    if not fresh: continue
    node = put(edit.create_material_expression(m, u.MaterialExpressionTextureSample, -600, i * 300), texture=tex, sampler_type=kind)
    for out, prop in pins: assert edit.connect_material_property(node, out, prop)
edit.set_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
edit.recompile_material(m)
assert lib.save_loaded_asset(m, False)

triangles = json.loads((HERE / 'fbx/triangles.json').read_text())
for name, count in triangles.items():
    opt = put(u.FbxImportUI(), automated_import_should_detect_type=False, import_mesh=True, import_as_skeletal=False,
              mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_materials=False, import_textures=False, import_animations=False)
    put(opt.static_mesh_import_data, combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False,
        build_nanite=False, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    mesh = load(HERE / f'fbx/{name}.fbx', name, opt)
    mesh.set_material(0, m)
    assert lib.save_loaded_asset(mesh, False)
    box = mesh.get_bounding_box()
    low, high = box.min.to_tuple(), box.max.to_tuple()
    u.log(f'BULLET_MARK {name} tris={mesh.get_num_triangles(0)} box={low} {high}')
    assert mesh.get_num_triangles(0) == count, name
    # +Z leaves the wall: a mark is flat, a round shows more than it buries only on that side.
    assert high[2] - low[2] < .1 if '_Mark_' in name else high[2] > .7 and low[2] < -.6, (name, low, high)
    assert 5 < high[0] - low[0] < 20 if '_Mark_' in name else 1.3 < high[0] - low[0] < 3, (name, low, high)
u.log(f'BULLET_MARKS DONE {len(triangles)}')
