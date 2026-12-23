"""Import the approved inventory artwork and verify the saved UI textures in Unreal."""
import json
from pathlib import Path
import unreal as ue

root = Path(__file__).resolve().parent
entries = json.loads((root / 'textures.json').read_text(encoding='utf-8'))
assert len({entry['target'] for entry in entries}) == len(entries)
tasks = []
for entry in entries:
    source = root / entry['file']
    assert source.is_file() and source.stem == Path(entry['target']).name
    task = ue.AssetImportTask()
    for key, value in dict(filename=str(source), destination_path='/Game/Shadyport/' + str(Path(entry['target']).parent.as_posix()),
                           automated=True, save=False, replace_existing=True, replace_existing_settings=True).items():
        task.set_editor_property(key, value)
    tasks.append(task)

verify = '-CheckInventoryIcons' in ue.SystemLibrary.get_command_line()
if not verify:
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for entry, task in zip(entries, tasks):
    target = '/Game/Shadyport/' + entry['target']
    if not verify:
        assert task.get_editor_property('imported_object_paths'), target
    tex = ue.EditorAssetLibrary.load_asset(target)
    assert isinstance(tex, ue.Texture2D), target
    assert (tex.blueprint_get_size_x(), tex.blueprint_get_size_y()) == (entry['width'], entry['height']), target
    settings = dict(compression_settings=ue.TextureCompressionSettings.TC_EDITOR_ICON,
                    lod_group=ue.TextureGroup.TEXTUREGROUP_UI, mip_gen_settings=ue.TextureMipGenSettings.TMGS_NO_MIPMAPS,
                    never_stream=True, srgb=True)
    for key, value in settings.items():
        if not verify:
            tex.set_editor_property(key, value)
        assert tex.get_editor_property(key) == value, (target, key)
    if not verify:
        assert ue.EditorAssetLibrary.save_loaded_asset(tex, False), target
ue.log(f"INVENTORY_V3 {'verified' if verify else 'imported'} {len(entries)} textures")
