"""Import the in-play hotbar art with UnrealEditor-Cmd -run=pythonscript.

Assets/Interface/HUD/Hotbar holds the transparent weapon cutouts (T_Hotbar_<Weapon>.png, cut from
Assets/Equipment/Weapons/Icons2D/cutouts) and the white silhouettes of the empty dedicated slots
(T_Hotbar_Ghost_Rifle/Pistol/Frag/Medkit) and of the backpack (T_Hotbar_Ghost_Bag), built by
Tools/build_hotbar_ghosts.py. They land in /Game/Shadyport/Art/HUD/Hotbar.
SHADYPORT_HOTBAR=Ghost_Rifle,Ghost_Bag imports only those names.
"""

import os
from pathlib import Path

import unreal as ue

source = Path(__file__).resolve().parents[1] / 'Assets/Interface/HUD/Hotbar'
destination = '/Game/Shadyport/Art/HUD/Hotbar'
names = [name for name in os.environ.get('SHADYPORT_HOTBAR', '').split(',') if name]
icons = [source / f'T_Hotbar_{name}.png' for name in names] or sorted(source.glob('T_Hotbar_*.png'))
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
    # The square pictures are drawn at a third of their size: mipmaps keep their seams from shimmering.
    square = texture.blueprint_get_size_x() == texture.blueprint_get_size_y() == 128
    texture.set_editor_property('mip_gen_settings', ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE if square
                                else ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('never_stream', True)
    texture.set_editor_property('srgb', True)
    assert ue.EditorAssetLibrary.save_loaded_asset(texture, False), path
    ue.log(f'SHADYPORT_HOTBAR_ICON imported {path}')
