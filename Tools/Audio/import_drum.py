"""Importa os sons da entrada Tambor com o commandlet Python do Unreal."""
from pathlib import Path

import unreal as ue

ORIGIN = Path(__file__).resolve().parents[2] / "Assets/Interface/Menu/Drum/Audio"
TARGET = "/Game/Shadyport/Audio"

for file in sorted(ORIGIN.glob("Tambor_*.wav")):
    task = ue.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path=TARGET, destination_name=file.stem, automated=True,
                     replace_existing=True, replace_existing_settings=True, save=False).items():
        task.set_editor_property(k, v)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    sound = ue.EditorAssetLibrary.load_asset(f"{TARGET}/{file.stem}")
    if not isinstance(sound, ue.SoundWave):
        raise RuntimeError(f"Não importou {file}")
    sound.set_editor_property("looping", False)
    sound.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
    sound.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
    if not ue.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False):
        raise RuntimeError(f"Não guardou {file.stem}")
    ue.log(f"DRUM_SOUND {file.stem}")
