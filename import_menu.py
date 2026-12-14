"""Reimport the approved background without rebuilding the level or sound bank."""
from pathlib import Path

import unreal as ue


def import_menu():
    source = Path(__file__).resolve().parents[1] / "Assets/Interface/Menu" / "T_Baia.png"
    if not source.is_file():
        raise FileNotFoundError(source)
    directory = "/Game/Fuga/Art/Menu"
    task = ue.AssetImportTask()
    for key, value in dict(filename=str(source), destination_path=directory,
                           automated=True, replace_existing=True, save=False).items():
        task.set_editor_property(key, value)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset = ue.EditorAssetLibrary.load_asset(f"{directory}/{source.stem}")
    if not isinstance(asset, ue.Texture2D):
        raise RuntimeError(f"Unable to import {source}")
    asset.set_editor_property("lod_group", ue.TextureGroup.TEXTUREGROUP_UI)
    asset.set_editor_property("srgb", True)
    asset.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    if not ue.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("Unable to save the menu background")
    ue.log(f"FUGA_MENU_IMPORT OK {asset.get_path_name()}")


if __name__ == "__main__":
    import_menu()
