"""Importa a mesa do dinheiro e a pilha leve. Correr com UnrealEditor-Cmd -run=pythonscript."""
from pathlib import Path
import unreal as ue

HERE = Path(__file__).resolve().parent
FOLDER = '/Game/Shadyport/Equipamento/Dinheiro'
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
LIB = ue.EditorAssetLibrary
EDIT = ue.MaterialEditingLibrary
C = ue.TextureCompressionSettings


def ingest(file, name, options=None):
    task = ue.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path=FOLDER, destination_name=name, automated=True,
                     save=False, replace_existing=True, replace_existing_settings=True).items():
        task.set_editor_property(k, v)
    if options: task.set_editor_property('options', options)
    TOOLS.import_asset_tasks([task])
    obj = LIB.load_asset(f'{FOLDER}/{name}')
    if not obj: raise RuntimeError(f'Import failed: {file}')
    return obj


def save(asset):
    if not LIB.save_loaded_asset(asset, only_if_is_dirty=False): raise RuntimeError('Save failed: ' + asset.get_path_name())


def texture(name, compression):
    tex = ingest(HERE / f'{name}.png', name)
    tex.set_editor_property('srgb', compression == C.TC_DEFAULT)
    tex.set_editor_property('compression_settings', compression)
    if compression == C.TC_NORMALMAP: tex.set_editor_property('flip_green_channel', True)  # OpenGL -> DirectX, uma vez
    save(tex)
    return tex


def material(name, stem, orm):
    path = f'{FOLDER}/{name}'
    mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(name, FOLDER, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)
    T, P = ue.MaterialSamplerType, ue.MaterialProperty
    maps = [('BaseColor', C.TC_DEFAULT, T.SAMPLERTYPE_COLOR, [('RGB', P.MP_BASE_COLOR)]),
            ('Normal', C.TC_NORMALMAP, T.SAMPLERTYPE_NORMAL, [('RGB', P.MP_NORMAL)]),
            ('ORM', C.TC_MASKS, T.SAMPLERTYPE_MASKS, [('R', P.MP_AMBIENT_OCCLUSION), ('G', P.MP_ROUGHNESS), ('B', P.MP_METALLIC)]) if orm
            else ('Roughness', C.TC_MASKS, T.SAMPLERTYPE_MASKS, [('G', P.MP_ROUGHNESS)])]
    for i, (suffix, comp, kind, pins) in enumerate(maps):
        n = EDIT.create_material_expression(mat, ue.MaterialExpressionTextureSample, -600, i*300)
        n.set_editor_property('texture', texture(f'{stem}_{suffix}', comp))
        n.set_editor_property('sampler_type', kind)
        for out, prop in pins: assert EDIT.connect_material_property(n, out, prop), (name, out)
    if not orm: mat.set_editor_property('used_with_instanced_static_meshes', True)
    save(mat)
    return mat


def mesh(stem, slots, box, nanite, solid=()):
    s = ue.FbxImportUI()
    s.set_editor_property('automated_import_should_detect_type', False)
    s.set_editor_property('mesh_type_to_import', ue.FBXImportType.FBXIT_STATIC_MESH)
    for k in ('import_materials', 'import_textures', 'import_as_skeletal', 'import_animations'): s.set_editor_property(k, False)
    d = s.get_editor_property('static_mesh_import_data')
    d.set_editor_property('combine_meshes', True)
    d.set_editor_property('auto_generate_collision', False)
    d.set_editor_property('normal_import_method', ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    d.set_editor_property('build_nanite', nanite)
    sm = ingest(HERE / f'{stem}.fbx', stem, s)
    n = sm.get_editor_property('nanite_settings'); n.set_editor_property('enabled', nanite); sm.set_editor_property('nanite_settings', n)
    names = [str(m.material_slot_name) for m in sm.get_editor_property('static_materials')]
    for i, slot in enumerate(names): sm.set_material(i, next(m for k, m in slots.items() if k in slot))
    elems = []
    for centre, size in solid:
        e = ue.KBoxElem()
        for k, v in dict(center=ue.Vector(*centre), x=size[0], y=size[1], z=size[2]).items(): e.set_editor_property(k, v)
        elems.append(e)
    body = sm.get_editor_property('body_setup')
    agg = body.get_editor_property('agg_geom'); agg.set_editor_property('box_elems', elems); body.set_editor_property('agg_geom', agg)
    save(sm)
    b = sm.get_bounding_box()
    got = (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)
    hulls = len(LIB.load_asset(f'{FOLDER}/{stem}').get_editor_property('body_setup').get_editor_property('agg_geom').get_editor_property('box_elems'))
    ue.log(f'CASH_MESH {stem} slots={names} tris={sm.get_num_triangles(0)} hulls={hulls} box={[round(v, 2) for v in got]}')
    assert all(abs(a - t) < .3 for a, t in zip(got, box)), (got, box)
    return hulls


mesa = {'Madeira': material('M_MesaDinheiro_Madeira', 'T_MesaDinheiro_Madeira', True),
        'Metal': material('M_MesaDinheiro_Metal', 'T_MesaDinheiro_Metal', True)}
# Tampo e quatro pernas, medidas na malha. Os vãos ficam livres.
solido = [((0, 0, 74.5), (154, 58, 7))] + [((x, y, 35.5), (7.9, 7.9, 71)) for x in (-69.75, 69.75) for y in (-21.75, 21.75)]
assert mesh('SM_MesaDinheiro', mesa, (-77, -29, 0, 77, 29, 78), True, solido) == 5
mesh('SM_CashBrick', {'CashBrick': material('M_CashBrick', 'T_CashBrick', False)}, (-7.56, -3.6, 0, 7.56, 3.6, 8.95), False)
ue.log('CASH_TABLE_IMPORT PASS')
