"""Importa os sons da cinemática Ficha (Assets/Interface/Booking/Audio) com o commandlet Python do Unreal.

O filme fica fora dos .uasset, em Content/Movies/Ficha.mp4, e é lido pelo Electra (UI/ShadyportBooking.cpp)."""
from pathlib import Path

import unreal as ue

ORIGIN = Path(__file__).resolve().parents[1] / "Assets/Interface/Booking/Audio"
TARGET = "/Game/Shadyport/Audio/Ficha"
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
LOOPING = {"Ficha_Zumbido", "Ficha_Musica"}

for wav in sorted(ORIGIN.glob("Ficha_*.wav")):
    task = ue.AssetImportTask()
    for k, v in dict(filename=str(wav), destination_path=TARGET, destination_name=wav.stem, automated=True,
                     replace_existing=True, replace_existing_settings=True, save=False).items():
        task.set_editor_property(k, v)
    TOOLS.import_asset_tasks([task])
    sound = ASSETS.load_asset(f"{TARGET}/{wav.stem}")
    if not sound:
        raise RuntimeError(f"Não importou {wav}")
    sound.set_editor_property("looping", wav.stem in LOOPING)
    if not ASSETS.save_loaded_asset(sound, only_if_is_dirty=False):
        raise RuntimeError(f"Não guardou {wav.stem}")
    ue.log(f"FICHA_IMPORT {wav.stem} {sound.get_editor_property('duration'):.2f}s")
