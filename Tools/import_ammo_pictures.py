"""Import the ammunition pictures with UnrealEditor-Cmd -run=pythonscript.

From Assets/Equipamento/Municoes/Icones2D (made by gerar_cartoes.py), at 256x256:
  recortes/quadrado -> T_Ammo_<Name>       transparent cutout, for the inventory tiles, which paint their own box
  cartoes/sombra    -> T_Ammo_<Name>_Card  neutral Sombra card, for the administrator menu
Both land in /Game/Shadyport/Art/Barro/HUD/Inventario/Municoes. Neither has a number: the code draws the stack.
"""

from pathlib import Path

import unreal as ue

source = Path(__file__).resolve().parents[1] / 'Assets/Equipamento/Municoes/Icones2D'
destination = '/Game/Shadyport/Art/Barro/HUD/Inventario/Municoes'
names = {'pistol': 'Pistol', 'smg': 'SMG', 'rifle': 'Rifle', 'sniper': 'Sniper', 'shotgun': 'Shotgun'}
icons = [(source / folder / f'{key}_q256.png', f'T_Ammo_{name}{suffix}')
         for key, name in names.items()
         for folder, suffix in (('recortes/quadrado', ''), ('cartoes/sombra', '_Card'))]
assert all(icon.is_file() for icon, _ in icons), f'Ammunition pictures missing in {source}'

tasks = []
for icon, asset in icons:
    task = ue.AssetImportTask()
    for key, value in {
        'filename': str(icon),
        'destination_path': destination,
        'destination_name': asset,
        'automated': True,
        'save': False,
        'replace_existing': True,
        'replace_existing_settings': True,
    }.items():
        task.set_editor_property(key, value)
    tasks.append(task)

ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for _, asset in icons:
    path = f'{destination}/{asset}'
    texture = ue.EditorAssetLibrary.load_asset(path)
    assert isinstance(texture, ue.Texture2D), path
    # Drawn at about a quarter of its size in the grid, so it needs mipmaps: without them the edges look jagged.
    texture.set_editor_property('compression_settings', ue.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', ue.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('mip_gen_settings', ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    texture.set_editor_property('filter', ue.TextureFilter.TF_TRILINEAR)
    texture.set_editor_property('never_stream', True)
    texture.set_editor_property('srgb', True)
    assert ue.EditorAssetLibrary.save_loaded_asset(texture, False), path
    ue.log(f'SHADYPORT_AMMO_PICTURE imported {path} {texture.blueprint_get_size_x()}x{texture.blueprint_get_size_y()}')
