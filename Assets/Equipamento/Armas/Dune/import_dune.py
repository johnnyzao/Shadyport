"""Dune · importa a malha, os materiais e os sons aprovados para o Unreal 5.9 (commandlet Python).

Na raiz do Shadyport, depois de correr o exportar_unreal.py no Blender:
    UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=<este ficheiro> -NullRHI -unattended
        -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics '-ini:Editor:[AudioImporter]:EnableUEWavComp=False'
Acrescenta -DuneVerify para só verificar.

- /Game/Shadyport/Equipamento/Armas/Dune/: SM_Dune (arma inteira), SM_Dune_Fixed (corpo e alavanca) e SM_Dune_Piece
  (carregador) para a recarga; M_Dune (cor, normal e rm: G = roughness, B = metálico) e M_Dune_SteelDark (tampa do poço e
  alavanca), com as três texturas.
- Estaleiro_Dune_Disparo (tomada A com Fundição, aprovada a 18/12/2026) e Estaleiro_Dune_Vazio (Fundição, que o campo Dry
  do FDesign toca), na mesma pasta. O prefixo Estaleiro_ põe-nos no canal de volume das armas.
- A recarga continua no Polpa_reload4 (Direto 06, 06-duna.wav). O script confirma-o amostra a amostra contra o banco
  aprovado em Docs/Identidade/SomArmas.
- Verifica cada SoundWave contra o WAV de origem (±1 passo, como o import_polpa.py e o import_breaker.py).
"""
import io, struct, tempfile, wave, zipfile
from pathlib import Path
import unreal as ue

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SRC = HERE / 'Unreal'
FOLDER = '/Game/Shadyport/Equipamento/Armas/Dune'
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
LIB = ue.EditorAssetLibrary
EDIT = ue.MaterialEditingLibrary
VERIFY = '-duneverify' in ue.SystemLibrary.get_command_line().lower()
SOUNDS = {
    (FOLDER, 'Estaleiro_Dune_Disparo'): HERE / 'Audio/Dune_Disparo.wav',
    (FOLDER, 'Estaleiro_Dune_Vazio'): HERE / 'Audio/Dune_Vazio.wav',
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


def texture(file, name, srgb, compression, flip=False):
    tex = ingest(SRC / file, FOLDER, name)
    tex.set_editor_property('srgb', srgb)
    tex.set_editor_property('compression_settings', compression)
    if flip: tex.set_editor_property('flip_green_channel', True)  # glTF/Blender (OpenGL) -> Unreal (DirectX)
    save(tex)
    return tex


def new_material(name):
    path = f'{FOLDER}/{name}'
    mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(
        name, FOLDER, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)
    return mat


def material(color, normal, rm):
    mat = new_material('M_Dune')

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
    assert EDIT.connect_material_property(m, 'G', ue.MaterialProperty.MP_ROUGHNESS)
    assert EDIT.connect_material_property(m, 'B', ue.MaterialProperty.MP_METALLIC)
    # Saved without compiling: the commandlet has no renderer, the shaders compile when the game loads it.
    save(mat)
    return mat


def steel():
    """Aço escuro liso da tampa do poço e da alavanca (no Blender: M_Dune_SteelDark)."""
    mat = new_material('M_Dune_SteelDark')
    for prop, value, y in ((ue.MaterialProperty.MP_BASE_COLOR, (.055, .057, .06), -200),
                           (ue.MaterialProperty.MP_METALLIC, .9, 0), (ue.MaterialProperty.MP_ROUGHNESS, .45, 150)):
        if isinstance(value, tuple):
            n = EDIT.create_material_expression(mat, ue.MaterialExpressionConstant3Vector, -400, y)
            n.set_editor_property('constant', ue.LinearColor(*value, 1.))
        else:
            n = EDIT.create_material_expression(mat, ue.MaterialExpressionConstant, -400, y)
            n.set_editor_property('r', value)
        assert EDIT.connect_material_property(n, '', prop)
    save(mat)
    return mat


def mesh(stem, mats):
    s = ue.FbxImportUI()
    s.set_editor_property('automated_import_should_detect_type', False)
    s.set_editor_property('mesh_type_to_import', ue.FBXImportType.FBXIT_STATIC_MESH)
    for k in ('import_materials', 'import_textures', 'import_as_skeletal', 'import_animations'):
        s.set_editor_property(k, False)
    d = s.get_editor_property('static_mesh_import_data')
    d.set_editor_property('combine_meshes', True)
    d.set_editor_property('auto_generate_collision', False)
    d.set_editor_property('normal_import_method', ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    sm = ingest(SRC / f'{stem}.fbx', FOLDER, stem, s)
    # Os slots seguem a ordem do exportar_unreal.py (M_Dune, M_Dune_SteelDark), igual nas três malhas.
    slots = sm.get_editor_property('static_materials')
    for i, slot in enumerate(slots):
        name = str(slot.get_editor_property('material_slot_name'))
        sm.set_material(i, mats['M_Dune_SteelDark'] if 'SteelDark' in name else mats['M_Dune'])
    save(sm)
    b = sm.get_bounding_box()
    ue.log(f'DUNE_MESH {stem} tris={sm.get_num_triangles(0)} slots={[str(x.get_editor_property("material_slot_name")) for x in slots]} '
           f'min=({b.min.x:.2f},{b.min.y:.2f},{b.min.z:.2f}) max=({b.max.x:.2f},{b.max.y:.2f},{b.max.z:.2f})')
    return sm


def pcm_bytes(data, label):
    with wave.open(io.BytesIO(data), 'rb') as w:
        if w.getparams()[:3] != (1, 2, 48000): raise ValueError(f'Expected mono 16-bit 48 kHz: {label}')
        return w.readframes(w.getnframes())


def verify(asset, expected, scratch):
    name = asset.get_name()
    out = scratch / f'{name}.wav'
    task = ue.AssetExportTask()
    task.object, task.exporter, task.filename = asset, ue.SoundExporterWAV(), str(out)
    task.automated, task.prompt, task.replace_identical = True, False, True
    if not ue.Exporter.run_asset_export_task(task): raise RuntimeError(f'Export failed: {name}')
    actual = pcm_bytes(out.read_bytes(), name)
    delta = max((abs(a - b) for (a,), (b,) in zip(struct.iter_unpack('<h', actual), struct.iter_unpack('<h', expected))),
                default=0)
    if len(actual) != len(expected) or delta > 1:
        raise RuntimeError(f'PCM differs for {name}: frames {len(actual)//2}/{len(expected)//2}, max delta {delta}')
    ue.log(f'DUNE_PCM {asset.get_path_name()} frames={len(expected)//2} max_delta={delta}')


def sounds():
    out = ROOT / 'output'
    out.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='dune-audio-', dir=out) as temp:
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
            verify(asset, pcm_bytes(wav.read_bytes(), wav.name), scratch)
            if asset.get_sound_asset_compression_type() != ue.SoundAssetCompressionType.PCM: raise RuntimeError(f'{name} not PCM')
        # A recarga da Dune é o Direto 06 já importado: confirma-o sem o reimportar.
        with zipfile.ZipFile(ROOT / 'Docs/Identidade/SomArmas/FUGA-Recargas-Direto.zip') as bank:
            entry = next(n for n in bank.namelist() if n.endswith('06-duna.wav'))
            direto = pcm_bytes(bank.read(entry), entry)
        reload = LIB.load_asset('/Game/Shadyport/Audio/Polpa_reload4')
        if not isinstance(reload, ue.SoundWave): raise RuntimeError('Missing /Game/Shadyport/Audio/Polpa_reload4')
        verify(reload, direto, scratch)


if not VERIFY:
    mats = {
        'M_Dune': material(
            texture('T_Dune_BaseColor.png', 'T_Dune_BaseColor', True, ue.TextureCompressionSettings.TC_DEFAULT),
            texture('T_Dune_Normal.png', 'T_Dune_Normal', False, ue.TextureCompressionSettings.TC_NORMALMAP, flip=True),
            texture('T_Dune_RM.png', 'T_Dune_RM', False, ue.TextureCompressionSettings.TC_MASKS)),
        'M_Dune_SteelDark': steel(),
    }
    for stem in ('SM_Dune', 'SM_Dune_Fixed', 'SM_Dune_Piece'):
        mesh(stem, mats)
sounds()
ue.log(f'DUNE_IMPORT PASS verify_only={VERIFY}')
