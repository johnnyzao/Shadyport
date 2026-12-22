"""Import the engine layers of the drawn cars, seven per car. Existing cars keep theirs. Run through the pythonscript commandlet."""
from pathlib import Path
import wave
import unreal as ue

source = Path(__file__).resolve().parents[2] / "Assets/Vehicles/Audio/Engines"
destination = "/Game/Shadyport/Audio/Engines"
MODELS = """Tartan_Mulligan Stern_Kanzler Nightline_Kaiju Kouki_Touge Sopra_Kaido
Rennard_Blitz Proxity_Hauler Ironhorn_Goliath Auroch_Matador""".split()
LAYERS = "Idle KeyStart Torque Bass Exhaust Intake Shift".split()

done = 0
for name in (f"{model}_{layer}" for model in MODELS for layer in LAYERS):
    path = source / (name + ".wav")
    with wave.open(str(path)) as wav:
        if wav.getparams()[:3] != (1, 2, 48000):
            raise RuntimeError(f"Expected mono PCM16/48 kHz: {name}")
        duration = wav.getnframes() / wav.getframerate()
    task = ue.AssetImportTask()
    for key, value in dict(filename=str(path), destination_path=destination, destination_name=name,
                           automated=True, replace_existing=True, save=False).items():
        task.set_editor_property(key, value)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    sound = ue.EditorAssetLibrary.load_asset(f"{destination}/{name}")
    if not isinstance(sound, ue.SoundWave) or abs(sound.get_editor_property("duration") - duration) > .001:
        raise RuntimeError(f"Invalid import {name}")
    sound.set_editor_property("looping", not name.endswith("_KeyStart"))
    sound.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
    sound.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
    if not ue.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False):
        raise RuntimeError(f"Cannot save {name}")
    done += 1
ue.log(f"CAR_MOTORS PASS {done}")
