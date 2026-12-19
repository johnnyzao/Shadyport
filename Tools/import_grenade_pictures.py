from pathlib import Path

import unreal as ue

source = Path(__file__).resolve().parents[1] / 'Assets/Granadas/Caldeira/Icones2D'
destination = '/Game/Shadyport/Caldeira/Icones2D'
icons = [(source / folder / f'{kind.lower()}_q256.png', f'T_Grenade_{kind}{suffix}')
         for kind in ('Nevoa', 'Sismo', 'Lume', 'Alga')
         for folder, suffix in (('recortes/quadrado', ''), ('cartoes/sombra', '_Card'))]
assert all(icon.is_file() for icon, _ in icons), f'Grenade pictures missing in {source}'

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
    ue.log(f'SHADYPORT_GRENADE_PICTURE imported {path}')
