"""Import the seven extended car starters, keeping original cues intact."""
from pathlib import Path
import wave
import unreal as ue

source = Path(__file__).resolve().parents[2] / "Assets/Vehicles/Audio/Engines"
destination = "/Game/Shadyport/Audio/Motores"
for model in ("Apex", "Bica", "Lambo", "Regent", "Thunder", "Tidal_GT", "Wharf"):
    name = model + "_KeyStart"
    path = source / (name + ".wav")
    with wave.open(str(path)) as wav:
        duration = wav.getnframes() / wav.getframerate()
    task = ue.AssetImportTask()
    for key, value in dict(filename=str(path), destination_path=destination, destination_name=name,
                           automated=True, replace_existing=True, save=False).items():
        task.set_editor_property(key, value)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    sound = ue.EditorAssetLibrary.load_asset(f"{destination}/{name}")
    if not isinstance(sound, ue.SoundWave) or abs(sound.get_editor_property("duration") - duration) > .001:
        raise RuntimeError(f"Invalid import {name}")
    sound.set_editor_property("looping", False)
    sound.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
    sound.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
    if not ue.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False):
        raise RuntimeError(f"Cannot save {name}")
    ue.log(f"KEY_START {name} {duration:.4f}")
