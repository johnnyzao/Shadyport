"""Importa os sons dos pneus furados com o commandlet Python do Unreal."""
from pathlib import Path

import re

import unreal as ue

ORIGIN = Path(__file__).resolve().parents[2] / "Assets/Vehicles/Audio/Rim"
TARGET = "/Game/Shadyport/Audio/Rim"

ONLY_NEW = "-shadyportsonovos" in ue.SystemLibrary.get_command_line().lower()
ONLY = re.search(r"-only=(\w+)", ue.SystemLibrary.get_command_line())

for name in ("RimRoll", "TyreBurst1", "TyreBurst2", "TyreBurst3", "TyreBurst4",
             "TyreHit1", "TyreHit2", "TyreHit3", "TyreHit4"):
    # -only=TyreHit touches the names that start like that.
    if ONLY and not name.startswith(ONLY[1]):
        continue
    # The open game blocks the packages it has already loaded.
    if ONLY_NEW and ue.EditorAssetLibrary.does_asset_exist(f"{TARGET}/{name}"):
        continue
    task = ue.AssetImportTask()
    for k, v in dict(filename=str(ORIGIN / f"{name}.wav"), destination_path=TARGET, destination_name=name, automated=True,
                     replace_existing=True, replace_existing_settings=True, save=False).items():
        task.set_editor_property(k, v)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    sound = ue.EditorAssetLibrary.load_asset(f"{TARGET}/{name}")
    if not isinstance(sound, ue.SoundWave):
        raise RuntimeError(f"Did not import {name}")
    sound.set_editor_property("looping", name == "RimRoll")
    sound.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
    sound.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
    if not ue.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False):
        raise RuntimeError(f"Did not save {name}")
    ue.log(f"RIM_SOM {name} {sound.get_editor_property('duration'):.2f}")
