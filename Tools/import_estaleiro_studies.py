"""Import Estaleiro FPS study WAV files into the game's existing Audio folder.

Run with the Unreal Editor Python environment after generating the WAVs with
Tools/estaleiro_audio_studies.py. The source folder may be overridden with
SHADYPORT_ESTALEIRO_STUDIES_SRC.
"""

import os
import re
from pathlib import Path

import unreal as ue


PROJECT_ROOT = Path(__file__).resolve().parents[1]
SOURCE = Path(os.environ.get(
    "SHADYPORT_ESTALEIRO_STUDIES_SRC",
    PROJECT_ROOT / "Assets/Armas/Estaleiro/Audio" / "EstudosFPS" / "Exports",
))
DESTINATION = "/Game/Shadyport/Audio"
NAME_PATTERN = re.compile(
    r"Estaleiro_[AB]_(?:Vaga|Salina)_(?:In|Out)_"
    r"(?:Shot[123]|Reload|Equip)\.wav$"
)


def import_studies():
    files = sorted(SOURCE.glob("Estaleiro_*.wav"))
    invalid = [file.name for file in files if not NAME_PATTERN.fullmatch(file.name)]
    if invalid:
        raise RuntimeError("Invalid Estaleiro study WAV names: " + ", ".join(invalid))
    if len(files) != 40:
        raise RuntimeError(f"Expected 40 study WAVs in {SOURCE}, found {len(files)}")

    tools = ue.AssetToolsHelpers.get_asset_tools()
    imported = []
    for file in files:
        task = ue.AssetImportTask()
        for key, value in {
            "filename": str(file),
            "destination_path": DESTINATION,
            "automated": True,
            "save": True,
            "replace_existing": True,
            "replace_existing_settings": True,
        }.items():
            task.set_editor_property(key, value)
        tools.import_asset_tasks([task])
        name = file.stem
        asset = ue.EditorAssetLibrary.load_asset(DESTINATION + "/" + name)
        if not isinstance(asset, ue.SoundWave):
            raise RuntimeError("Unreal did not import a SoundWave for " + name)
        # These short cues must be ready on the first frame of the animation.
        asset.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
        # Preserve the measured short transients and avoid codec-dependent
        # changes to the loudness gate on the quiet end of a take.
        asset.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
        if asset.get_sound_asset_compression_type() != ue.SoundAssetCompressionType.PCM:
            raise RuntimeError("PCM conversion failed for " + name)
        if not ue.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError("Unable to save loading policy for " + name)
        imported.append(name)
        ue.log("ESTALEIRO_STUDY_IMPORTED " + name)
    ue.log("ESTALEIRO_STUDIES_OK count=" + str(len(imported)))
    return imported


import_studies()
