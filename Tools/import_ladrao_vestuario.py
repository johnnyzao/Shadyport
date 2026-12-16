"""Import the dye regions and morphs exported by export_ladrao_vestuario.py."""

import os
from pathlib import Path

import unreal as u


ROOT = '/Game/Shadyport/Pessoas/Ladrao1024'
DEST = ROOT + '/Alfaiataria'
LIB = u.EditorAssetLibrary
TOOLS = u.AssetToolsHelpers.get_asset_tools()
EDIT = u.MaterialEditingLibrary

REGIONS = ('Cabeca', 'Corpo')
TINTS = ('Brow', 'Eyes', 'Hair', 'Scarf', 'Skin', 'Coat', 'Gloves', 'Shoes', 'Trousers')


def load_or_create(name, type_, factory):
    path = DEST + '/' + name
    return LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(name, DEST, type_, factory())


def build_material(part):
    material = load_or_create('M_Vestuario_' + part, u.Material, u.MaterialFactoryNew)
    EDIT.delete_all_material_expressions(material)
    material.set_editor_property('two_sided', part == 'Corpo')
    EDIT.set_material_usage(material, u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    EDIT.set_material_usage(material, u.MaterialUsage.MATUSAGE_MORPH_TARGETS)

    def node(type_, x, y, **properties):
        created = EDIT.create_material_expression(material, type_, x, y)
        for key, value in properties.items():
            created.set_editor_property(key, value)
        return created

    def texture(suffix, sampler, y):
        name = f'T_Ladrao_{part}_{suffix}'
        if suffix == 'D':
            # Use the source atlas directly. Avoid a second lossy conversion of the painted face.
            path = DEST + '/' + name
            if not LIB.does_asset_exist(path):
                task = u.AssetImportTask()
                task.filename = str(Path(__file__).resolve().parents[1] / 'Assets/Personagens/Modelos/Ladrao1024' / (name+'.png'))
                task.destination_path = DEST
                task.automated = True
                TOOLS.import_asset_tasks([task])
            tex = LIB.load_asset(path)
            tex.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_BC7)
            tex.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_SHARPEN2)
            tex.set_editor_property('srgb', True)
            assert LIB.save_loaded_asset(tex, False)
        else:
            tex = LIB.load_asset(ROOT + '/' + name)
        assert tex
        return node(u.MaterialExpressionTextureSample, -810, y, texture=tex, sampler_type=sampler)

    def connect(source, channel, target, pin):
        assert EDIT.connect_material_expressions(source, channel, target, pin)

    base = texture('D', u.MaterialSamplerType.SAMPLERTYPE_COLOR, 0)
    rm = texture('RM', u.MaterialSamplerType.SAMPLERTYPE_MASKS, 470)
    rough = node(u.MaterialExpressionClamp, -290, 500, min_default=.37 if part=='Cabeca' else .48, max_default=.89)
    connect(rm, 'G', rough, '')
    assert EDIT.connect_material_property(rough, '', u.MaterialProperty.MP_ROUGHNESS)
    assert EDIT.connect_material_property(rm, 'B', u.MaterialProperty.MP_METALLIC)
    if part == 'Corpo':
        normal = texture('N', u.MaterialSamplerType.SAMPLERTYPE_NORMAL, 740)


    position = node(u.MaterialExpressionPreSkinnedPosition, -810, -220)
    bind = node(u.MaterialExpressionVertexInterpolator, -550, -220)
    connect(position, '', bind, '')
    if part == 'Corpo':
        pins = []
        for label in ('ScanNormal', 'Bind'):
            pin = u.CustomInput()
            pin.set_editor_property('input_name', label)
            pins.append(pin)
        cleaned = node(u.MaterialExpressionCustom, -220, 840, inputs=pins,
            description='Remover relevo da antiga alça',
            code='''float x = abs(Bind.x);
float mask = (1-smoothstep(18,21,x))*smoothstep(87,92,Bind.z);
float sash = 1-smoothstep(3.9,6.6,abs(Bind.x-.57*(Bind.z-121)));
float amount = max(max(sash,smoothstep(133,138,Bind.z)),1-smoothstep(-7,-3,Bind.y));
return normalize(lerp(ScanNormal,float3(0,0,1),mask*amount));''',
            output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        connect(normal, 'RGB', cleaned, 'ScanNormal')
        connect(bind, '', cleaned, 'Bind')
        assert EDIT.connect_material_property(cleaned, '', u.MaterialProperty.MP_NORMAL)
    shader = Path(__file__).with_name('ladrao_vestuario.hlsl').read_text(encoding='utf-8')
    inputs = []
    for name in ('Source', 'Bind') + tuple(prefix + zone for zone in TINTS for prefix in ('Tint', 'Strength')):
        slot = u.CustomInput()
        slot.set_editor_property('input_name', name)
        inputs.append(slot)
    color = node(u.MaterialExpressionCustom, 260, 0, inputs=inputs, description='Pigmento por zona',
                 code=f'#define SHADYPORT_CABECA {1 if part == "Cabeca" else 0}\n' + shader,
                 output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    connect(base, 'RGB', color, 'Source')
    connect(bind, '', color, 'Bind')
    for index, zone in enumerate(TINTS):
        y = 1120 + index * 205
        tint = node(u.MaterialExpressionVectorParameter, -810, y, parameter_name='Tint' + zone,
                    default_value=u.LinearColor(1, 1, 1, 1))
        strength = node(u.MaterialExpressionScalarParameter, -480, y, parameter_name='Strength' + zone,
                        default_value=0)
        connect(tint, 'RGB', color, 'Tint' + zone)
        connect(strength, '', color, 'Strength' + zone)
    assert EDIT.connect_material_property(color, '', u.MaterialProperty.MP_BASE_COLOR)
    EDIT.recompile_material(material)
    assert LIB.save_loaded_asset(material, False)
    return material


def import_mesh(filename):
    assert filename.is_file()
    u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
    skeleton = LIB.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
    physics = LIB.load_asset('/Game/Characters/Mannequins/Rigs/PA_Mannequin')
    assert skeleton and physics
    options = u.FbxImportUI()
    settings = dict(automated_import_should_detect_type=False, mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,
                    import_as_skeletal=True, import_mesh=True, import_materials=False, import_textures=False,
                    import_animations=False, create_physics_asset=False, skeleton=skeleton)
    for key, value in settings.items():
        options.set_editor_property(key, value)
    mesh_options = options.get_editor_property('skeletal_mesh_import_data')
    mesh_options.set_editor_property('normal_import_method', u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    mesh_options.set_editor_property('update_skeleton_reference_pose', False)
    mesh_options.set_editor_property('use_t0_as_ref_pose', False)
    mesh_options.set_editor_property('import_morph_targets', True)
    task = u.AssetImportTask()
    task.filename = str(filename)
    task.destination_path = DEST
    task.automated = True
    task.replace_existing = True
    task.options = options
    TOOLS.import_asset_tasks([task])
    assert task.imported_object_paths
    mesh = LIB.load_asset(task.imported_object_paths[0])
    assert mesh.get_path_name() == DEST + '/SK_Ladrao.SK_Ladrao'
    assert mesh.get_editor_property('skeleton') == skeleton
    slots = list(mesh.get_editor_property('materials'))
    assert {str(slot.material_slot_name) for slot in slots} == set(REGIONS)
    parents = {part: build_material(part) for part in ('Cabeca', 'Corpo')}
    for index, slot in enumerate(slots):
        region = str(slot.material_slot_name)
        slot.set_editor_property('material_interface', parents[region])
        slots[index] = slot
    mesh.set_editor_property('materials', slots)
    mesh.set_editor_property('physics_asset', physics)
    assert 89 < mesh.get_bounds().box_extent.z < 93
    morph_targets = [m.get_name() for m in mesh.get_editor_property('morph_targets')]
    expected = {f'Rosto{i:02}' for i in (1, 2, 3, 4, 5, 7, 8)} | {f'Cabelo{i:02}' for i in (1, 2, 3)}
    assert set(morph_targets) == expected, morph_targets
    assert LIB.save_loaded_asset(mesh, False)
    u.log('LADRAO_VESTUARIO_OK ' + mesh.get_path_name())


if __name__ == '__main__':
    filename = os.environ.get('SHADYPORT_LADRAO_VESTUARIO_FBX')
    if filename:
        import_mesh(Path(filename))
    else:
        for part in REGIONS:
            build_material(part)
