"""Breaker · importa a malha, o material PBR e os sons aprovados para o Unreal 5.9 (commandlet Python).

Na raiz do Shadyport, depois de correr o exportar_unreal_hd.py no Blender:
    UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=<este ficheiro> -NullRHI -unattended
        -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics '-ini:Editor:[AudioImporter]:EnableUEWavComp=False'
Acrescenta -BreakerVerify para só verificar.

- /Game/Shadyport/Equipamento/Armas/Breaker/: SM_Breaker (arma inteira), SM_Breaker_Fixed e SM_Breaker_Piece (recarga),
  M_Breaker (cor, normal e rm: G = roughness, B = metálico) e as três texturas.
- Estaleiro_Breaker_Disparo (EL04 aprovado) e Estaleiro_Breaker_Vazio (EL01 aprovado, o jogo ainda não tem disparo a
  vazio), na mesma pasta. O prefixo Estaleiro_ põe-nos no canal de volume das armas. O Estalo (Lambda0_shot0_*) fica
  intacto para as galerias. A recarga continua no Polpa_reload0 (Direto 06).
- Verifica as amostras de cada SoundWave contra o WAV de origem (±1 passo, como o import_polpa.py).
"""
import io, struct, tempfile, wave
from pathlib import Path
import unreal as ue

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SRC = HERE / 'Unreal_HD'  # M4 HD original do Tripo, sem retopologia (exportar_unreal_hd.py), com Nanite
FOLDER = '/Game/Shadyport/Equipamento/Armas/Breaker'
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
LIB = ue.EditorAssetLibrary
EDIT = ue.MaterialEditingLibrary
VERIFY = '-breakerverify' in ue.SystemLibrary.get_command_line().lower()
SOUNDS = {
    (FOLDER, 'Estaleiro_Breaker_Disparo'): HERE / 'Audio/Breaker_Disparo_EL04.wav',
    (FOLDER, 'Estaleiro_Breaker_Vazio'): HERE / 'Audio/Breaker_Vazio_EL01.wav',
}


def ingest(file, destination, name, options=None):
    task = ue.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path=destination, destination_name=name, automated=True,
                     save=False, replace_existing=True, replace_existing_settings=True).items():
        task.set_editor_property(k, v)
    if options: task.set_editor_property('options', options)
    TOOLS.import_asset_tasks([task])
    obj = LIB.load_asset(f'{destination}/{name}')
    if not obj: raise RuntimeError(f'Import failed: {file} -> {destination}/{name}')
    return obj


def save(asset):
    if not LIB.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError('Save failed: ' + asset.get_path_name())


def texture(stem, name, srgb, compression, flip=False):
    tex = ingest(SRC / f'T_Breaker_HD_{stem}.png', FOLDER, name)  # texturas do Tripo, tal como vêm
    tex.set_editor_property('srgb', srgb)
    tex.set_editor_property('compression_settings', compression)
    if flip: tex.set_editor_property('flip_green_channel', True)  # glTF (OpenGL) -> Unreal (DirectX)
    save(tex)
    return tex


def material(color, normal, rm):
    key, path = 'M_Breaker', f'{FOLDER}/M_Breaker'
    mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(
        key, FOLDER, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)

    def sample(tex, kind, y):
        n = EDIT.create_material_expression(mat, ue.MaterialExpressionTextureSample, -600, y)
        n.set_editor_property('texture', tex)
        n.set_editor_property('sampler_type', kind)
        return n
    c = sample(color, ue.MaterialSamplerType.SAMPLERTYPE_COLOR, -300)
    n = sample(normal, ue.MaterialSamplerType.SAMPLERTYPE_NORMAL, 0)
    m = sample(rm, ue.MaterialSamplerType.SAMPLERTYPE_MASKS, 300)
    assert EDIT.connect_material_property(c, 'RGB', ue.MaterialProperty.MP_BASE_COLOR)
    assert EDIT.connect_material_property(n, 'RGB', ue.MaterialProperty.MP_NORMAL)
    # Valores do Tripo tal como vêm (remapeamento neutro), para comparar com o viewer. Os parâmetros ficam para
    # afinar numa instância; a versão leve usava roughness 0,55–0,85 e metálico 0–0,45.
    def param(name, value, x, y):
        q = EDIT.create_material_expression(mat, ue.MaterialExpressionScalarParameter, x, y)
        q.set_editor_property('parameter_name', name)
        q.set_editor_property('default_value', value)
        return q

    def remap(channel, low, high, prop, y):
        lerp = EDIT.create_material_expression(mat, ue.MaterialExpressionLinearInterpolate, -200, y)
        assert EDIT.connect_material_expressions(param(low[0], low[1], -400, y - 60), '', lerp, 'A')
        assert EDIT.connect_material_expressions(param(high[0], high[1], -400, y + 60), '', lerp, 'B')
        assert EDIT.connect_material_expressions(m, channel, lerp, 'Alpha')
        assert EDIT.connect_material_property(lerp, '', prop)
    remap('G', ('RoughnessMin', 0.), ('RoughnessMax', 1.), ue.MaterialProperty.MP_ROUGHNESS, 300)
    remap('B', ('MetallicMin', 0.), ('MetallicMax', 1.), ue.MaterialProperty.MP_METALLIC, 520)
    # Saved without compiling: the commandlet has no renderer, the shaders compile when the game loads it.
    save(mat)
    return mat


def lens():
    """Vidro das lentes da ótica: opaco, escuro e esverdeado, com reflexo nítido (sem custo de translucidez)."""
    key = 'M_Breaker_Lens'
    mat = LIB.load_asset(f'{FOLDER}/{key}') or ue.AssetToolsHelpers.get_asset_tools().create_asset(
        key, FOLDER, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)
    def const(value, prop, y):
        if isinstance(value, tuple):
            e = EDIT.create_material_expression(mat, ue.MaterialExpressionConstant3Vector, -300, y)
            e.set_editor_property('constant', ue.LinearColor(*value, 1.))
        else:
            e = EDIT.create_material_expression(mat, ue.MaterialExpressionConstant, -300, y)
            e.set_editor_property('r', value)
        assert EDIT.connect_material_property(e, '', prop)
    const((.006, .02, .024), ue.MaterialProperty.MP_BASE_COLOR, 0)
    const(0., ue.MaterialProperty.MP_METALLIC, 120)
    const(1., ue.MaterialProperty.MP_SPECULAR, 240)
    const(.04, ue.MaterialProperty.MP_ROUGHNESS, 360)
    save(mat)
    return mat


def mesh(stem, mat):
    s = ue.FbxImportUI()
    s.set_editor_property('automated_import_should_detect_type', False)
    s.set_editor_property('mesh_type_to_import', ue.FBXImportType.FBXIT_STATIC_MESH)
    for k in ('import_materials', 'import_textures', 'import_as_skeletal', 'import_animations'):
        s.set_editor_property(k, False)
    d = s.get_editor_property('static_mesh_import_data')
    d.set_editor_property('combine_meshes', True)
    d.set_editor_property('auto_generate_collision', False)
    d.set_editor_property('normal_import_method', ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    d.set_editor_property('build_nanite', True)
    sm = ingest(SRC / f'{stem}.fbx', FOLDER, stem, s)
    nanite = sm.get_editor_property('nanite_settings')
    nanite.set_editor_property('enabled', True)
    sm.set_editor_property('nanite_settings', nanite)
    for i, slot in enumerate(sm.get_editor_property('static_materials')):
        sm.set_material(i, LENS if 'Lens' in str(slot.get_editor_property('material_slot_name')) else mat)
    save(sm)
    b = sm.get_bounding_box()
    ue.log(f'BREAKER_MESH {stem} nanite={sm.get_editor_property("nanite_settings").enabled} tris={sm.get_num_triangles(0)} min=({b.min.x:.2f},{b.min.y:.2f},{b.min.z:.2f}) '
           f'max=({b.max.x:.2f},{b.max.y:.2f},{b.max.z:.2f})')
    return sm


def pcm(path):
    with wave.open(str(path), 'rb') as w:
        if w.getparams()[:3] != (1, 2, 48000): raise ValueError(f'Expected mono 16-bit 48 kHz: {path}')
        return w.readframes(w.getnframes())


def verify(asset, expected, scratch):
    name = asset.get_name()
    out = scratch / f'{name}.wav'
    task = ue.AssetExportTask()
    task.object, task.exporter, task.filename = asset, ue.SoundExporterWAV(), str(out)
    task.automated, task.prompt, task.replace_identical = True, False, True
    if not ue.Exporter.run_asset_export_task(task): raise RuntimeError(f'Export failed: {name}')
    actual = pcm(out)
    delta = max((abs(a - b) for (a,), (b,) in zip(struct.iter_unpack('<h', actual), struct.iter_unpack('<h', expected))),
                default=0)
    if len(actual) != len(expected) or delta > 1:
        raise RuntimeError(f'PCM differs for {name}: frames {len(actual)//2}/{len(expected)//2}, max delta {delta}')
    if asset.get_sound_asset_compression_type() != ue.SoundAssetCompressionType.PCM: raise RuntimeError(f'{name} not PCM')
    if asset.get_editor_property('loading_behavior') != ue.SoundWaveLoadingBehavior.FORCE_INLINE:
        raise RuntimeError(f'{name} not inline')
    ue.log(f'BREAKER_PCM {asset.get_path_name()} frames={len(expected)//2} max_delta={delta}')


def sounds():
    out = ROOT / 'output'
    out.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='breaker-audio-', dir=out) as temp:
        scratch = Path(temp)
        for (folder, name), wav in SOUNDS.items():
            if VERIFY:
                asset = LIB.load_asset(f'{folder}/{name}')
            else:
                asset = ingest(wav, folder, name)
                asset.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
                asset.set_editor_property('loading_behavior', ue.SoundWaveLoadingBehavior.FORCE_INLINE)
                asset.set_editor_property('pitch', 1.0)
                asset.set_editor_property('volume', 1.0)
                save(asset)
            if not isinstance(asset, ue.SoundWave): raise RuntimeError(f'Missing SoundWave {folder}/{name}')
            verify(asset, pcm(wav), scratch)


ONLY_MATERIAL = '-breakermaterial' in ue.SystemLibrary.get_command_line().lower()
if ONLY_MATERIAL:
    material(*(LIB.load_asset(f'{FOLDER}/{n}') for n in ('T_Breaker_BaseColor', 'T_Breaker_Normal', 'T_Breaker_RM')))
elif not VERIFY:
    mat = material(texture('basecolor', 'T_Breaker_BaseColor', True, ue.TextureCompressionSettings.TC_DEFAULT),
                   texture('Normal', 'T_Breaker_Normal', False, ue.TextureCompressionSettings.TC_NORMALMAP, flip=True),
                   texture('RM', 'T_Breaker_RM', False, ue.TextureCompressionSettings.TC_MASKS))
    LENS = lens()
    for stem in ('SM_Breaker', 'SM_Breaker_Fixed', 'SM_Breaker_Piece'):
        mesh(stem, mat)
if not ONLY_MATERIAL: sounds()
ue.log(f'BREAKER_IMPORT PASS verify_only={VERIFY}')
