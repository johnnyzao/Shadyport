"""Import the colete pictures with UnrealEditor-Cmd -run=pythonscript.

From Assets/Equipamento/Colete/Icones2D (made by gerar_cartoes.py), at 256x256:
  recortes/quadrado -> T_Vest           transparent cutout, for the inventory tiles, which paint their own box
  cartoes/sombra    -> T_Vest_<Rarity>  card in the rarity colour (1 Uncommon, 2 Rare, 3 Epic, 5 Legendary), for the administrator menu
Both land in /Game/Shadyport/Equipamento/Colete.
"""

from pathlib import Path

import unreal as ue

source = Path(__file__).resolve().parents[1] / 'Assets/Equipamento/Colete/Icones2D'
destination = '/Game/Shadyport/Equipamento/Colete'
icons = [(source / 'recortes/quadrado/colete_q256.png', 'T_Vest')]
icons += [(source / f'cartoes/sombra/colete_{key}_q256.png', f'T_Vest_{rarity}')
          for rarity, key in ((1, 'incomum'), (2, 'rara'), (3, 'epica'), (5, 'lendaria'))]
assert all(icon.is_file() for icon, _ in icons), f'Vest pictures missing in {source}'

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
    # Drawn well below its size in the grid, so it needs mipmaps.
    texture.set_editor_property('compression_settings', ue.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', ue.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('mip_gen_settings', ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    texture.set_editor_property('filter', ue.TextureFilter.TF_TRILINEAR)
    texture.set_editor_property('never_stream', True)
    texture.set_editor_property('srgb', True)
    assert ue.EditorAssetLibrary.save_loaded_asset(texture, False), path
    ue.log(f'SHADYPORT_VEST_PICTURE imported {path}')
