"""Import the in-play hotbar art with UnrealEditor-Cmd -run=pythonscript.

Assets/Interface/HUD/Hotbar holds the transparent weapon cutouts (T_Hotbar_<Weapon>.png, cut from
Assets/Equipamento/Armas/Icones2D/recortes) and the white silhouettes of the empty dedicated slots
(T_Hotbar_Ghost_Rifle/Pistol/Grenade/Heal). They land in /Game/Shadyport/Art/HUD/Hotbar.
"""

from pathlib import Path

import unreal as ue

source = Path(__file__).resolve().parents[1] / 'Assets/Interface/HUD/Hotbar'
destination = '/Game/Shadyport/Art/HUD/Hotbar'
icons = sorted(source.glob('T_Hotbar_*.png'))
assert icons, f'No hotbar icons in {source}'

tasks = []
for icon in icons:
    task = ue.AssetImportTask()
    for key, value in {
        'filename': str(icon),
        'destination_path': destination,
        'automated': True,
        'save': False,
        'replace_existing': True,
        'replace_existing_settings': True,
    }.items():
        task.set_editor_property(key, value)
    tasks.append(task)

ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for icon in icons:
    path = f'{destination}/{icon.stem}'
    texture = ue.EditorAssetLibrary.load_asset(path)
    assert isinstance(texture, ue.Texture2D), path
    texture.set_editor_property('compression_settings', ue.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', ue.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('mip_gen_settings', ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('never_stream', True)
    texture.set_editor_property('srgb', True)
    assert ue.EditorAssetLibrary.save_loaded_asset(texture, False), path
    ue.log(f'SHADYPORT_HOTBAR_ICON imported {path}')
