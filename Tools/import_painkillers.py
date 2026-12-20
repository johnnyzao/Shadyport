"""Update only the approved bottle's packed PBR maps. The geometry is identical."""
from pathlib import Path
import unreal as ue

source = Path(__file__).resolve().parents[1] / 'Assets/Equipment/Medical/Sources/Painkillers'
destination = '/Game/Shadyport/Equipment/Pills'
lib = ue.EditorAssetLibrary
for label, channel in [('Color','BaseColor'), ('Normal','Normal'), ('RM','RM')]:
    name = 'T_Pills_HD_' + channel
    task = ue.AssetImportTask()
    for key, value in dict(filename=str(source / ('pills' + label + '.png')), destination_path=destination,
                           destination_name=name, automated=True, save=False, replace_existing=True,
                           replace_existing_settings=True).items():
        task.set_editor_property(key, value)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    path = destination + '/' + name
    texture = lib.load_asset(path)
    assert task.imported_object_paths and texture and texture.blueprint_get_size_x() == 2048, path
    tc = ue.TextureCompressionSettings
    texture.set_editor_property('srgb', label == 'Color')
    texture.set_editor_property('compression_settings', {'Normal':tc.TC_NORMALMAP,'RM':tc.TC_MASKS,'Color':tc.TC_DEFAULT}[label])
    if label == 'Normal':
        texture.set_editor_property('flip_green_channel', True)
    assert lib.save_loaded_asset(texture, False), name
    ue.log('PAINKILLER_MAP ' + path)
mesh = lib.load_asset(destination + '/SM_Pills')
material = mesh.get_material(0)
assert material.get_name() == 'M_Pills_HD'
# NullRHI does not populate the rendered-texture cache. Verify the saved package references.
registry = ue.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
dependencies = registry.get_dependencies(destination + '/M_Pills_HD', ue.AssetRegistryDependencyOptions(True, True, False, False, False))
used = {str(pkg).rsplit('/', 1)[-1] for pkg in dependencies if str(pkg).startswith(destination + '/')}
assert all('T_Pills_HD_' + key in used for key in ('BaseColor','Normal','RM')), used
ue.log('PAINKILLER_PBR_OK ' + str(used))
