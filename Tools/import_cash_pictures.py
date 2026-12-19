"""Import the cash stack pictures of the inventory with UnrealEditor-Cmd -run=pythonscript.

Assets/Interface/Inventario/Dinheiro holds T_Cash_5k/10k/25k/50k.png (512x512, transparent).
They land next to the other item pictures, in /Game/Shadyport/Art/Barro/HUD/Inventario/Dinheiro.
"""

from pathlib import Path

import unreal as ue

source = Path(__file__).resolve().parents[1] / 'Assets/Interface/Inventario/Dinheiro'
destination = '/Game/Shadyport/Art/Barro/HUD/Inventario/Dinheiro'
icons = [source / f'T_Cash_{tier}.png' for tier in ('5k', '10k', '25k', '50k')]
assert all(icon.is_file() for icon in icons), f'Cash pictures missing in {source}'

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
    # Drawn at about a tenth of its size in the grid, so it keeps its mipmaps.
    texture.set_editor_property('compression_settings', ue.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', ue.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('mip_gen_settings', ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    texture.set_editor_property('filter', ue.TextureFilter.TF_TRILINEAR)
    texture.set_editor_property('never_stream', True)
    texture.set_editor_property('srgb', True)
    assert ue.EditorAssetLibrary.save_loaded_asset(texture, False), path
    ue.log(f'SHADYPORT_CASH_PICTURE imported {path} {texture.blueprint_get_size_x()}x{texture.blueprint_get_size_y()}')
