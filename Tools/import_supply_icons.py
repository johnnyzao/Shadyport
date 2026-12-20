"""Import supply icons after running build_supply_icons.py."""
from pathlib import Path

import unreal as ue

root = Path(__file__).resolve().parents[1] / 'Assets'
icons = [
    (root / 'Interface/Inventario/T_Field_21.png', '/Game/Shadyport/Equipment/Pills/Icons2D', 'T_Supply_Painkillers'),
    (root / 'Equipment/Medical/Icons2D/cards/shadow/pills_q256.png', '/Game/Shadyport/Equipment/Medical/Icons2D', 'T_Supply_Pills_Card'),
    (root / 'Interface/Inventario/T_Field_17.png', '/Game/Shadyport/Equipment/MedicKit/Icons2D', 'T_Supply_MedicKit'),
    (root / 'Interface/Inventario/T_Field_18.png', '/Game/Shadyport/Art/Barro/HUD/Inventario', 'T_Field_18'),
    (root / 'Equipment/Cocaine/Icons2D/Cocaine_Card_256.png', '/Game/Shadyport/Equipment/Cocaine/Icons2D', 'T_Supply_Cocaine_Card'),
    (root / 'Equipment/Medical/Icons2D/cards/shadow/syringe_q256.png', '/Game/Shadyport/Equipment/Medical/Icons2D', 'T_Supply_Syringe_Card'),
]

tasks = []
for icon, folder, name in icons:
    task = ue.AssetImportTask()
    for key, value in {
        'filename': str(icon), 'destination_name': name,
        'destination_path': folder,
        'automated': True,
        'save': False,
        'replace_existing': True,
        'replace_existing_settings': True,
    }.items():
        task.set_editor_property(key, value)
    tasks.append(task)

ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for icon, folder, name in icons:
    path = f'{folder}/{name}'
    texture = ue.EditorAssetLibrary.load_asset(path)
    assert isinstance(texture, ue.Texture2D), path
    texture.set_editor_property('compression_settings', ue.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', ue.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('mip_gen_settings', ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    texture.set_editor_property('never_stream', True)
    texture.set_editor_property('srgb', True)
    assert ue.EditorAssetLibrary.save_loaded_asset(texture, False), path
    ue.log(f'SHADYPORT_FIELD_ICON imported {path}')
