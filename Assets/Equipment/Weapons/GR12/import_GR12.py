"""GR12 · imports the original HD mesh, the PBR material and the approved sounds into Unreal 5.9 (Python commandlet).

From the Shadyport root, after running finish_GR12_hd.py in Blender:
    UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=<this file> -NullRHI -unattended
        -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics '-ini:Editor:[AudioImporter]:EnableUEWavComp=False'
Add -GR12Verify to only verify and -GR12Material to only redo the material.

- /Game/Shadyport/Equipment/Weapons/GR12/: SM_GR12 (whole weapon), SM_GR12_Fixed, SM_GR12_Piece
  and SM_GR12_Handle (reload), with Nanite, M_GR12 (colour, normal and rm: G = roughness, B = metallic) and the three Tripo textures.
- Shipyard_GR12_Shot, _Empty, _Reload and _ReloadEmpty: the Direto proposal, approved by the player on 18-12-2026.
  The Shipyard_ prefix puts them on the weapon volume channel.
- Verifies the samples of each SoundWave against the source WAV (±1 step).
"""
import io, struct, tempfile, wave
from pathlib import Path
import unreal as ue

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SRC = HERE / 'Unreal_HD'  # original Tripo mesh, no retopology
FOLDER = '/Game/Shadyport/Equipment/Weapons/GR12'
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
LIB = ue.EditorAssetLibrary
EDIT = ue.MaterialEditingLibrary
VERIFY = '-gr12verify' in ue.SystemLibrary.get_command_line().lower()
SOUNDS = {
    (FOLDER, f'Shipyard_GR12_{name}'): HERE / f'Audio/Proposals/Direct/GR12_{wav}.wav'
    for name, wav in (('Reload', 'reload'), ('ReloadEmpty', 'reload_empty'))
}
SOUNDS |= {(FOLDER, f'Shipyard_GR12_{name}'): HERE / f'Audio/Chosen/GR12_{name}.wav' for name in ('Shot', 'Empty')}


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
    tex = ingest(SRC / f'T_GR12_HD_{stem}.png', FOLDER, name)  # Tripo textures, as they come
    tex.set_editor_property('srgb', srgb)
    tex.set_editor_property('compression_settings', compression)
    if flip: tex.set_editor_property('flip_green_channel', True)  # glTF (OpenGL) -> Unreal (DirectX)
    save(tex)
    return tex


def material(color, normal, rm):
    key, path = 'M_GR12', f'{FOLDER}/M_GR12'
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
    # Tripo gave 0.84 metal to the whole weapon, polymer included: it drops to the average of the other weapons, with less shine.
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
    remap('G', ('RoughnessMin', .14), ('RoughnessMax', 1.), ue.MaterialProperty.MP_ROUGHNESS, 300)
    remap('B', ('MetallicMin', 0.), ('MetallicMax', .65), ue.MaterialProperty.MP_METALLIC, 520)
    # Saved without compiling: the commandlet has no renderer, the shaders compile when the game loads it.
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
    for i in range(len(sm.get_editor_property('static_materials'))):
        sm.set_material(i, mat)
    save(sm)
    b = sm.get_bounding_box()
    ue.log(f'GR12_MESH {stem} nanite={sm.get_editor_property("nanite_settings").enabled} tris={sm.get_num_triangles(0)} min=({b.min.x:.2f},{b.min.y:.2f},{b.min.z:.2f}) '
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
    ue.log(f'GR12_PCM {asset.get_path_name()} frames={len(expected)//2} max_delta={delta}')


def sounds():
    out = ROOT / 'output'
    out.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='GR12-audio-', dir=out) as temp:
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


ONLY_MATERIAL = '-gr12material' in ue.SystemLibrary.get_command_line().lower()
if ONLY_MATERIAL:
    material(*(LIB.load_asset(f'{FOLDER}/{n}') for n in ('T_GR12_BaseColor', 'T_GR12_Normal', 'T_GR12_RM')))
elif not VERIFY:
    mat = material(texture('BaseColor', 'T_GR12_BaseColor', True, ue.TextureCompressionSettings.TC_DEFAULT),
                   texture('Normal', 'T_GR12_Normal', False, ue.TextureCompressionSettings.TC_NORMALMAP, flip=True),
                   texture('RM', 'T_GR12_RM', False, ue.TextureCompressionSettings.TC_MASKS))
    for stem in ('SM_GR12', 'SM_GR12_Fixed', 'SM_GR12_Piece', 'SM_GR12_Handle'):
        mesh(stem, mat)
if not ONLY_MATERIAL: sounds()
ue.log(f'GR12_IMPORT PASS verify_only={VERIFY}')
