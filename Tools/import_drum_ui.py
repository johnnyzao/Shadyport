"""Importa o tambor, a moeda e a bala dos menus com o commandlet Python do Unreal."""
from pathlib import Path

import unreal as ue

ORIGIN = Path(__file__).resolve().parents[1] / "Assets/Interface/Menu/Drum"
TARGET = "/Game/Shadyport/Art/Menu/Tambor"

for name in ("T_UiTambor", "T_UiMoeda", "T_UiBala"):
    task = ue.AssetImportTask()
    for k, v in dict(filename=str(ORIGIN / f"{name}.png"), destination_path=TARGET, destination_name=name, automated=True,
                     replace_existing=True, replace_existing_settings=True, save=False).items():
        task.set_editor_property(k, v)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    t = ue.EditorAssetLibrary.load_asset(f"{TARGET}/{name}")
    if not isinstance(t, ue.Texture2D):
        raise RuntimeError(f"Não importou {name}")
    for k, v in dict(srgb=True, never_stream=True, filter=ue.TextureFilter.TF_TRILINEAR, lod_group=ue.TextureGroup.TEXTUREGROUP_UI,
                     mip_gen_settings=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE, address_x=ue.TextureAddress.TA_CLAMP,
                     address_y=ue.TextureAddress.TA_CLAMP, compression_settings=ue.TextureCompressionSettings.TC_BC7).items():
        t.set_editor_property(k, v)
    if not ue.EditorAssetLibrary.save_loaded_asset(t, only_if_is_dirty=False):
        raise RuntimeError(f"Não guardou {name}")
    ue.log(f"DRUM_UI {name}")
