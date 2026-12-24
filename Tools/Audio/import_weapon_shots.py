"""Import only the shot and dry fire of every weapon, chosen by the player on 24 December 2026.

UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=<this file> -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding
Add -only=KA47 for one weapon and -ShotsVerify to only compare the packages with the source WAVs (±1 step).
"""
from array import array
from pathlib import Path
import re
import tempfile
import wave

import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
WEAPONS = "MK4A PX9S R880 AWX KA47 MX7 GR12 VX9 DesertHawk".split()
VERIFY = "-shotsverify" in ue.SystemLibrary.get_command_line().lower()
ONLY = re.search(r"-only=(\w+)", ue.SystemLibrary.get_command_line())
if ONLY:
    WEAPONS = [ONLY[1]] if ONLY[1] in WEAPONS else []
if not WEAPONS:
    raise ValueError("Unknown weapon in -only")
LIB = ue.EditorAssetLibrary


def pcm(path):
    with wave.open(str(path), "rb") as clip:
        if clip.getparams()[:3] != (1, 2, 48000):
            raise ValueError(f"Expected mono PCM16/48 kHz: {path}")
        return array("h", clip.readframes(clip.getnframes()))


with tempfile.TemporaryDirectory(prefix="weapon-shots-", dir=ROOT / "output") as temp:
    for weapon in WEAPONS:
        for cue in ("Shot", "Empty"):
            source = ROOT / f"Assets/Equipment/Weapons/{weapon}/Audio/Chosen/{weapon}_{cue}.wav"
            folder, name = f"/Game/Shadyport/Equipment/Weapons/{weapon}", f"Shipyard_{weapon}_{cue}"
            expected = pcm(source)
            if not VERIFY:
                task = ue.AssetImportTask()
                for key, value in dict(filename=str(source), destination_path=folder, destination_name=name, automated=True,
                                       save=False, replace_existing=True, replace_existing_settings=True).items():
                    task.set_editor_property(key, value)
                ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            sound = LIB.load_asset(f"{folder}/{name}")
            if not isinstance(sound, ue.SoundWave):
                raise RuntimeError(f"Missing {name}")
            if not VERIFY:
                sound.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
                sound.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
                sound.set_editor_property("pitch", 1.0)
                sound.set_editor_property("volume", 1.0)
            out = Path(temp) / f"{name}.wav"
            export = ue.AssetExportTask()
            export.object, export.exporter, export.filename = sound, ue.SoundExporterWAV(), str(out)
            export.automated, export.prompt, export.replace_identical = True, False, True
            if not ue.Exporter.run_asset_export_task(export):
                raise RuntimeError(f"Export failed: {name}")
            actual = pcm(out)
            if len(actual) != len(expected) or any(abs(a - b) > 1 for a, b in zip(actual, expected)):
                raise RuntimeError(f"PCM mismatch: {name}")
            if not VERIFY and not LIB.save_loaded_asset(sound, only_if_is_dirty=False):
                raise RuntimeError(f"Cannot save {name}")
ue.log(f"WEAPON_SHOTS PASS count={len(WEAPONS) * 2} verify_only={VERIFY}")
