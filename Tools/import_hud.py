"""Run via UnrealEditor-Cmd -run=pythonscript -script=.../Tools/import_hud.py."""
from pathlib import Path
import unreal as ue

dest = '/Game/Shadyport/Art/Clay/HUD'
args = ue.SystemLibrary.get_command_line().split()
if '-PortoGaiaChart' in args:
    names = ['PortoGaiaChart']
elif '-CityMini' in args:
    names = ['PortoGaiaMini','MarinaMini']
elif '-MarinaChart' in args:
    names = ['MarinaChart']
elif '-HazeIcons' in args:
    names = ['HazeIcons']
elif '-HazeChart' in args:
    names = ['HazeChart']
else:
    names = ['Clay']
for name in names:
    src = Path(__file__).resolve().parents[1]/'Assets/Interface/HUD'/(name+'.png')
    asset_name = name
    task = ue.AssetImportTask()
    for key,value in dict(filename=str(src),destination_path=dest,destination_name=asset_name,automated=True,save=False,
                          replace_existing=True,replace_existing_settings=True).items():
        task.set_editor_property(key,value)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = ue.EditorAssetLibrary.load_asset(dest+'/'+asset_name)
    assert tex, name
    # The minimap is a flat drawing: BC7 keeps it at a quarter of the memory.
    tex.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_BC7 if name.endswith('Mini') else ue.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('lod_group',ue.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('mip_gen_settings',ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('never_stream',True)
    tex.set_editor_property('srgb',True)
    assert ue.EditorAssetLibrary.save_loaded_asset(tex,False)
    ue.log('HUD_C2 imported '+name)

