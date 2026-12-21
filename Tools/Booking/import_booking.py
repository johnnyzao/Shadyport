"""Imports the sounds of the Booking cinematic (Assets/Interface/Booking/Audio) with the Unreal Python commandlet.

The film stays outside the .uasset files, in Content/Movies/Booking.mp4, and is read by Electra (UI/ShadyportBooking.cpp)."""
from pathlib import Path

import unreal as ue

ORIGIN = Path(__file__).resolve().parents[1] / "Assets/Interface/Booking/Audio"
TARGET = "/Game/Shadyport/Audio/Booking"
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
LOOPING = {"Booking_Hum", "Booking_Music"}

for wav in sorted(ORIGIN.glob("Booking_*.wav")):
    task = ue.AssetImportTask()
    for k, v in dict(filename=str(wav), destination_path=TARGET, destination_name=wav.stem, automated=True,
                     replace_existing=True, replace_existing_settings=True, save=False).items():
        task.set_editor_property(k, v)
    TOOLS.import_asset_tasks([task])
    sound = ASSETS.load_asset(f"{TARGET}/{wav.stem}")
    if not sound:
        raise RuntimeError(f"Did not import {wav}")
    sound.set_editor_property("looping", wav.stem in LOOPING)
    if not ASSETS.save_loaded_asset(sound, only_if_is_dirty=False):
        raise RuntimeError(f"Did not save {wav.stem}")
    ue.log(f"FICHA_IMPORT {wav.stem} {sound.get_editor_property('duration'):.2f}s")
