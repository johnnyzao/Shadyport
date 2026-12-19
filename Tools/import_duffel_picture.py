"""Importa o ícone e as cartas 2D da mala. Correr com UnrealEditor-Cmd -run=pythonscript."""
from pathlib import Path

import unreal as ue

folder = Path(__file__).resolve().parents[1] / 'Assets/Equipamento/Mochilas/Duffel/Icone2D'
destination = '/Game/Shadyport/Equipamento/Saco'
for name in ('T_Duffel_Icon2D', *(f'T_Duffel_{i}' for i in (0, 1, 2, 3, 5))):
    source = folder / f'{name}.png'
    assert source.is_file(), source
    task = ue.AssetImportTask()
    for key, value in {'filename': str(source), 'destination_path': destination, 'destination_name': name,
                       'automated': True, 'save': False, 'replace_existing': True, 'replace_existing_settings': True}.items():
        task.set_editor_property(key, value)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = ue.EditorAssetLibrary.load_asset(f'{destination}/{name}')
    assert isinstance(texture, ue.Texture2D)
    for key, value in {'compression_settings': ue.TextureCompressionSettings.TC_EDITOR_ICON,
                       'lod_group': ue.TextureGroup.TEXTUREGROUP_UI,
                       'mip_gen_settings': ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                       'filter': ue.TextureFilter.TF_TRILINEAR, 'never_stream': True, 'srgb': True}.items():
        texture.set_editor_property(key, value)
    # Um jogo aberto pode ter preso o ficheiro que já existia e não mudou.
    saved = ue.EditorAssetLibrary.save_loaded_asset(texture, False)
    ue.log(f'DUFFEL_PICTURE {name} {"OK" if saved else "PRESO"}')
