"""Imports the opening loop and the theme of the menu from Assets/Interface/Menu/Music into /Game/Shadyport/Audio/Music.

UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=<this file> -NullRHI -unattended -nosplash -nop4 -NoSound
"""
from pathlib import Path
import unreal as u

FOLDER = Path(__file__).resolve().parents[2] / "Assets/Interface/Menu/Music"
TARGET = "/Game/Shadyport/Audio/Music"
# The opening is there on the first frame. The theme streams.
SOUNDS = {"Music_MenuOpening": u.SoundWaveLoadingBehavior.FORCE_INLINE, "Music_MenuTheme": u.SoundWaveLoadingBehavior.RETAIN_ON_LOAD}

for name, loading in SOUNDS.items():
    task = u.AssetImportTask()
    task.automated = True; task.replace_existing = True; task.save = False
    task.filename = str(FOLDER / f"{name}.wav"); task.destination_path = TARGET
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave = u.EditorAssetLibrary.load_asset(f"{TARGET}/{name}")
    if not isinstance(wave, u.SoundWave):
        raise RuntimeError(f"Did not import {name}")
    wave.set_editor_property("looping", True)
    wave.set_editor_property("loading_behavior", loading)
    if not u.EditorAssetLibrary.save_loaded_asset(wave, only_if_is_dirty=False):
        raise RuntimeError(f"Did not save {name}")
    print("MENU_MUSIC", name, round(wave.get_editor_property("duration"), 3), wave.get_editor_property("looping"))
