"""Importa os sons da cinemática Ficha (Assets/Interface/Ficha/Audio) com o commandlet Python do Unreal.

O filme fica fora dos .uasset, em Content/Movies/Ficha.mp4, e é lido pelo Electra (UI/ShadyportFicha.cpp)."""
from pathlib import Path

import unreal as ue

ORIGEM = Path(__file__).resolve().parents[1] / "Assets/Interface/Ficha/Audio"
DESTINO = "/Game/Shadyport/Audio/Ficha"
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
EM_CICLO = {"Ficha_Zumbido", "Ficha_Musica"}

for wav in sorted(ORIGEM.glob("Ficha_*.wav")):
    tarefa = ue.AssetImportTask()
    for k, v in dict(filename=str(wav), destination_path=DESTINO, destination_name=wav.stem, automated=True,
                     replace_existing=True, replace_existing_settings=True, save=False).items():
        tarefa.set_editor_property(k, v)
    TOOLS.import_asset_tasks([tarefa])
    som = ASSETS.load_asset(f"{DESTINO}/{wav.stem}")
    if not som:
        raise RuntimeError(f"Não importou {wav}")
    som.set_editor_property("looping", wav.stem in EM_CICLO)
    if not ASSETS.save_loaded_asset(som, only_if_is_dirty=False):
        raise RuntimeError(f"Não guardou {wav.stem}")
    ue.log(f"FICHA_IMPORT {wav.stem} {som.get_editor_property('duration'):.2f}s")
