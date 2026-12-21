"""Import the approved field inventory icons with UnrealEditor-Cmd -run=pythonscript.

Also imports the weapon loot cards (Assets/Interface/Inventory/Weapons/T_Weapon_<Name>_<Rarity>.png, made by
Assets/Equipment/Weapons/Icons2D/build_weapon_cards.py) into /Game/Shadyport/Art/Clay/HUD/Inventory/Weapons.
Set only_icon = 'T_Weapon_MK4A_5' (or any stem) to import a single texture, or the environment
variable SHADYPORT_FIELD_ICONS=Weapons to import only the weapon cards.
"""

import os
from pathlib import Path

import unreal as ue

source = Path(__file__).resolve().parents[1] / 'Assets/Interface/Inventory'
destination = '/Game/Shadyport/Art/Clay/HUD/Inventory'
icons = [(icon, destination) for icon in
         sorted(source.glob('T_Field_*.png'), key=lambda icon: int(icon.stem.rsplit('_', 1)[1]))]
icons += [(icon, destination + '/Weapons') for icon in sorted((source / 'Weapons').glob('T_Weapon_*.png'))]
if 'only_icon' in globals():
    icons = [(icon, folder) for icon, folder in icons if icon.stem == only_icon]
if os.environ.get('SHADYPORT_FIELD_ICONS') == 'Weapons':
    icons = [(icon, folder) for icon, folder in icons if folder.endswith('/Weapons')]
assert icons, f'No field inventory icons in {source}'

tasks = []
for icon, folder in icons:
    task = ue.AssetImportTask()
    for key, value in {
        'filename': str(icon),
        'destination_path': folder,
        'automated': True,
        'save': False,
        'replace_existing': True,
        'replace_existing_settings': True,
    }.items():
        task.set_editor_property(key, value)
    tasks.append(task)

ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for icon, folder in icons:
    path = f'{folder}/{icon.stem}'
    texture = ue.EditorAssetLibrary.load_asset(path)
    assert isinstance(texture, ue.Texture2D), path
    texture.set_editor_property('compression_settings', ue.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', ue.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('mip_gen_settings', ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('never_stream', True)
    texture.set_editor_property('srgb', True)
    assert ue.EditorAssetLibrary.save_loaded_asset(texture, False), path
    ue.log(f'SHADYPORT_FIELD_ICON imported {path}')
