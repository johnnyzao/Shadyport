"""Imports the opening of the game: pieces, pictures, materials and its two sounds.

    UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<this file> -AllowCommandletRendering -unattended -nosplash -NoSound

Sources: Assets/Interface/Menu/Entry (build_entry_pieces.py, build_entry_room.py) and the Audio folder of the basement.
"""
from pathlib import Path
import unreal as u

ROOT = Path(__file__).resolve().parents[2] / 'Assets/Interface/Menu'
ART, AUDIO = '/Game/Shadyport/Art/Menu/Entry', '/Game/Shadyport/Audio/Menu'
CONCRETE = '/Game/Shadyport/Environments/Studies/KnollPolyHaven/Textures/brushed_concrete_'
lib, assets, tools = u.MaterialEditingLibrary, u.EditorAssetLibrary, u.AssetToolsHelpers.get_asset_tools()
P = u.MaterialProperty


def store(asset):
    if not assets.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f'Did not save {asset.get_path_name()}')


def bring(file, name, target=ART, options=None):
    task = u.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path=target, destination_name=name, automated=True,
                     replace_existing=True, replace_existing_settings=True, save=False).items():
        task.set_editor_property(k, v)
    if options:
        task.set_editor_property('options', options)
    tools.import_asset_tasks([task])
    asset = assets.load_asset(f'{target}/{name}')
    if not asset:
        raise RuntimeError(f'Did not import {file}')
    return asset


def picture(file, kind='TC_DEFAULT', srgb=False, **props):
    t = bring(ROOT / 'Entry' / file, Path(file).stem)
    for k, v in dict(compression_settings=getattr(u.TextureCompressionSettings, kind), srgb=srgb, never_stream=True, **props).items():
        t.set_editor_property(k, v)
    store(t)
    return t


class Material:
    def __init__(self, name, **props):
        path = f'{ART}/{name}'
        self.m = assets.load_asset(path) if assets.does_asset_exist(path) else \
            tools.create_asset(name, ART, u.Material, u.MaterialFactoryNew())
        lib.delete_all_material_expressions(self.m)
        for k, v in props.items():
            self.m.set_editor_property(k, v)

    def node(self, kind, **props):
        e = lib.create_material_expression(self.m, getattr(u, 'MaterialExpression' + kind))
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def join(self, kind, a, b, out_a='', out_b=''):
        e = self.node(kind)
        if not lib.connect_material_expressions(a, out_a, e, 'A') or not lib.connect_material_expressions(b, out_b, e, 'B'):
            raise RuntimeError('Did not connect ' + kind)
        return e

    def goal(self, e, prop, out=''):
        if not lib.connect_material_property(e, out, prop):
            raise RuntimeError(f'Did not connect {prop}')

    def done(self):
        lib.recompile_material(self.m)
        cost = lib.get_statistics(self.m).get_editor_property('num_pixel_shader_instructions')
        if cost < 1:
            raise RuntimeError(f'Did not compile {self.m.get_name()}')
        print('ENTRY_MATERIAL', self.m.get_name(), cost)
        store(self.m)
        return self.m


# The project has no global reflections, so the metal reads its dark room from a picture. The camera only pitches: Tilt undoes it.
ROOM = '''float3 v=mul(R,(float3x3)ResolvedView.TranslatedWorldToView);
float s,c; sincos(Tilt,s,c);
float up=v.y*c-v.z*s, away=v.y*s+v.z*c;
float2 uv=float2(atan2(v.x,-away)/6.2831853+.5,acos(clamp(up,-1,1))/3.14159265);
float3 q=Texture2DSampleLevel(Room,RoomSampler,uv,0).rgb;
return q*q*4;'''


def metal(name, room, power, metallic, rough, gain=1., tone=None, colour=None, normal=None):
    m = Material(name)
    if colour:
        base, out = m.node('TextureSample', texture=colour), 'RGB'
    else:
        base, out = m.node('Constant3Vector', constant=u.LinearColor(*tone, 1)), ''
    m.goal(base, P.MP_BASE_COLOR, out)
    m.goal(m.node('Constant', r=metallic), P.MP_METALLIC)
    worn = m.node('TextureSample', texture=rough, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    m.goal(m.join('Multiply', worn, m.node('Constant', r=gain), 'G'), P.MP_ROUGHNESS)
    if normal:
        m.goal(m.node('TextureSample', texture=normal, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL), P.MP_NORMAL, 'RGB')
    look = m.node('Custom', code=ROOM, output_type=u.CustomMaterialOutputType.CMOT_FLOAT3, description='Room')
    inputs = []
    for label in ('R', 'Tilt', 'Room'):
        i = u.CustomInput()
        i.set_editor_property('input_name', label)
        inputs.append(i)
    look.set_editor_property('inputs', inputs)
    for e, label in ((m.node('ReflectionVectorWS'), 'R'), (m.node('ScalarParameter', parameter_name='Tilt', default_value=0), 'Tilt'),
                     (m.node('TextureObject', texture=room, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR), 'Room')):
        if not lib.connect_material_expressions(e, '', look, label):
            raise RuntimeError('Did not connect ' + label)
    # Colour of the reflection: the base where it is metal, 4 % where it is not.
    seen = m.join('Add', m.join('Multiply', base, m.node('Constant', r=metallic), out), m.node('Constant', r=.04 * (1 - metallic)))
    m.goal(m.join('Multiply', m.join('Multiply', look, seen), m.node('ScalarParameter', parameter_name='Room', default_value=power)), P.MP_EMISSIVE_COLOR)
    return m.done()


def wall():
    m = Material('M_EntryWall')
    uv = m.node('TextureCoordinate', u_tiling=.74, v_tiling=.74)
    ink, bump = m.node('TextureSample', texture=u.load_asset(CONCRETE + 'diff_1k')), u.load_asset(CONCRETE + 'nor_gl_1k')
    normal = m.node('TextureSample', texture=bump, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    for e in (ink, normal):
        lib.connect_material_expressions(uv, '', e, 'UVs')
    m.goal(m.join('Multiply', ink, m.node('Constant3Vector', constant=u.LinearColor(.40, .39, .38, 1)), 'RGB'), P.MP_BASE_COLOR)
    flip = bump.get_editor_property('flip_green_channel')
    print('ENTRY wall normal flipped on import:', flip)
    m.goal(normal if flip else m.join('Multiply', normal, m.node('Constant3Vector', constant=u.LinearColor(1, -1, 1, 1)), 'RGB'),
           P.MP_NORMAL, 'RGB' if flip else '')
    m.goal(m.node('Constant', r=.9), P.MP_ROUGHNESS)
    return m.done()


def black():
    m = Material('M_EntryBlack', blend_mode=u.BlendMode.BLEND_TRANSLUCENT, shading_model=u.MaterialShadingModel.MSM_UNLIT,
                 two_sided=True, use_translucency_vertex_fog=False)
    m.goal(m.node('Constant3Vector', constant=u.LinearColor(0, 0, 0, 1)), P.MP_EMISSIVE_COLOR)
    m.goal(m.node('ScalarParameter', parameter_name='Black', default_value=1), P.MP_OPACITY)
    return m.done()


def main():
    linear = 'TC_VECTOR_DISPLACEMENTMAP'
    room = picture('T_EntryRoom.png', linear, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    steel = picture('T_EntrySteelORM.jpg', 'TC_MASKS')
    worn = picture('T_EntryCoinORM.jpg', 'TC_MASKS')
    face = picture('T_EntryCoin.jpg', srgb=True)
    relief = picture('T_EntryCoinNormal.png', 'TC_NORMALMAP', flip_green_channel=True)
    picture('T_EntryName.png', 'TC_EDITOR_ICON', srgb=True, filter=u.TextureFilter.TF_TRILINEAR,
            mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    looks = {'Steel': metal('M_EntrySteel', room, 3.6, .55, steel, tone=(.66, .65, .64)),
             'Gold': metal('M_EntryGold', room, 45, 1, steel, .8, tone=(.95, .60, .13)),
             'Face': metal('M_EntryFace', room, 45, 1, worn, colour=face, normal=relief)}
    wall()
    black()
    options = u.FbxImportUI()
    for k, v in dict(automated_import_should_detect_type=False, mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
                     import_materials=False, import_textures=False, import_as_skeletal=False, import_animations=False).items():
        options.set_editor_property(k, v)
    data = options.get_editor_property('static_mesh_import_data')
    for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False,
                     normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        data.set_editor_property(k, v)
    for f in sorted((ROOT / 'Entry').glob('SM_*.fbx')):
        mesh = bring(f, f.stem, options=options)
        slots = [str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]
        for i, s in enumerate(slots):
            mesh.set_material(i, looks[s.split('_')[0].split('.')[0]])
        store(mesh)
        b = mesh.get_bounding_box()
        print(f'ENTRY {f.stem} tris={mesh.get_num_triangles(0)} slots={slots} low={b.min.to_tuple()} high={b.max.to_tuple()}')
    for name in ('Equipment/Cash/SM_CashTable', 'Equipment/Cash/SM_CashBrick'):
        b = u.load_asset('/Game/Shadyport/' + name).get_bounding_box()
        print(f'ENTRY {name} low={b.min.to_tuple()} high={b.max.to_tuple()}')
    for name in ('Cave_Roll', 'Cave_Coin'):
        wave = bring(ROOT / f'Basement/Audio/{name}.wav', name, AUDIO)
        wave.set_editor_property('looping', name == 'Cave_Roll')
        wave.set_editor_property('loading_behavior', u.SoundWaveLoadingBehavior.FORCE_INLINE)
        wave.set_sound_asset_compression_type(u.SoundAssetCompressionType.PCM)
        store(wave)
        print('ENTRY_SOUND', name, round(wave.get_editor_property('duration'), 2), wave.get_editor_property('looping'))
    print('ENTRY OK')


main()
