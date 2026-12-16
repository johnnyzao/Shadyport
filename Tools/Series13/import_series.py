"""UnrealEditor-Cmd Shadyport.uproject -run=pythonscript -script=.../Tools/Series13/import_series.py"""
from pathlib import Path
import struct
import wave

import unreal as ue


SOURCE = Path(__file__).resolve().parents[2] / "Assets/Interface/HUD/Series13"
HUD = "/Game/Shadyport/Art/Barro/HUD"
AUDIO = "/Game/Shadyport/Audio"


def import_asset(source, destination, kind):
    task = ue.AssetImportTask()
    for key, value in {
        "filename": str(source),
        "destination_path": destination,
        "automated": True,
        "save": False,
        "replace_existing": True,
        "replace_existing_settings": True,
    }.items():
        task.set_editor_property(key, value)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    path = f"{destination}/{source.stem}"
    asset = ue.EditorAssetLibrary.load_asset(path)
    if not isinstance(asset, kind):
        raise RuntimeError(f"Unable to import {source} as {path}")
    return asset


def save(asset):
    if not ue.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Save failed: {asset.get_path_name()}")
    ue.log(f"SERIES13_IMPORTED {asset.get_path_name()}")


def import_series():
    audio_only = ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), "SeriesVoicesOnly")
    textures = [] if audio_only else [SOURCE / f"Series13_{rank}.png" for rank in range(1, 7)]
    voices = {}
    for source in textures:
        with source.open("rb") as stream:
            header = stream.read(26)
        if (header[:8] != b"\x89PNG\r\n\x1a\n" or
                struct.unpack(">IIBB", header[16:26]) != (2048, 2048, 8, 6)):
            raise ValueError(f"Expected RGBA8 atlas, 2048 by 2048: {source}")
    keys = range(1, 7) if audio_only else (*range(1, 7), "First")
    for key in keys:
        source = SOURCE / f"Series13_{key}.wav"
        with wave.open(str(source), "rb") as wav:
            if (wav.getnchannels(), wav.getframerate(), wav.getsampwidth()) != (1, 48000, 2):
                raise ValueError(f"Expected 48 kHz mono PCM16: {source}")
            voices[source] = wav.getnframes() / wav.getframerate()

    for source in textures:
        texture = import_asset(source, HUD, ue.Texture2D)
        texture.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_EDITOR_ICON)
        texture.set_editor_property("lod_group", ue.TextureGroup.TEXTUREGROUP_UI)
        texture.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        texture.set_editor_property("never_stream", True)
        texture.set_editor_property("srgb", True)
        save(texture)
    for source, seconds in voices.items():
        destination = AUDIO if source.stem == "Series13_First" else AUDIO + "/Laura1"
        voice = import_asset(source, destination, ue.SoundWave)
        voice.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
        voice.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
        if (voice.get_sound_asset_compression_type() != ue.SoundAssetCompressionType.PCM or
                abs(voice.get_editor_property("duration") - seconds) > .001):
            raise RuntimeError(f"Unexpected audio settings for {source}")
        save(voice)
    ue.log(f"SERIES13_OK textures={len(textures)} voices={len(voices)}")


import_series()
