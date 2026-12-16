"""Importa os sons dos pneus furados com o commandlet Python do Unreal."""
from pathlib import Path

import unreal as ue

ORIGEM = Path(__file__).resolve().parents[2] / "Assets/Veiculos/Audio/Rim"
DESTINO = "/Game/Shadyport/Audio/Rim"

SO_NOVOS = "-shadyportsonovos" in ue.SystemLibrary.get_command_line().lower()

for nome in ("RimRoll", "TyreBurst1", "TyreBurst2", "TyreBurst3", "TyreBurst4",
             "TyreHit1", "TyreHit2", "TyreHit3", "TyreHit4"):
    # O jogo aberto bloqueia os pacotes que já carregou.
    if SO_NOVOS and ue.EditorAssetLibrary.does_asset_exist(f"{DESTINO}/{nome}"):
        continue
    tarefa = ue.AssetImportTask()
    for k, v in dict(filename=str(ORIGEM / f"{nome}.wav"), destination_path=DESTINO, destination_name=nome, automated=True,
                     replace_existing=True, replace_existing_settings=True, save=False).items():
        tarefa.set_editor_property(k, v)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([tarefa])
    som = ue.EditorAssetLibrary.load_asset(f"{DESTINO}/{nome}")
    if not isinstance(som, ue.SoundWave):
        raise RuntimeError(f"Não importou {nome}")
    som.set_editor_property("looping", nome == "RimRoll")
    som.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
    som.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
    if not ue.EditorAssetLibrary.save_loaded_asset(som, only_if_is_dirty=False):
        raise RuntimeError(f"Não guardou {nome}")
    ue.log(f"RIM_SOM {nome} {som.get_editor_property('duration'):.2f}")
