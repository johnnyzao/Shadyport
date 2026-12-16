"""Importa os sons da entrada Tambor com o commandlet Python do Unreal."""
from pathlib import Path

import unreal as ue

ORIGEM = Path(__file__).resolve().parents[2] / "Assets/Interface/Menu/Tambor/Audio"
DESTINO = "/Game/Shadyport/Audio"

for ficheiro in sorted(ORIGEM.glob("Tambor_*.wav")):
    tarefa = ue.AssetImportTask()
    for k, v in dict(filename=str(ficheiro), destination_path=DESTINO, destination_name=ficheiro.stem, automated=True,
                     replace_existing=True, replace_existing_settings=True, save=False).items():
        tarefa.set_editor_property(k, v)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([tarefa])
    som = ue.EditorAssetLibrary.load_asset(f"{DESTINO}/{ficheiro.stem}")
    if not isinstance(som, ue.SoundWave):
        raise RuntimeError(f"Não importou {ficheiro}")
    som.set_editor_property("looping", False)
    som.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
    som.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
    if not ue.EditorAssetLibrary.save_loaded_asset(som, only_if_is_dirty=False):
        raise RuntimeError(f"Não guardou {ficheiro.stem}")
    ue.log(f"TAMBOR_SOM {ficheiro.stem}")
