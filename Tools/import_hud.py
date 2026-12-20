"""Run via UnrealEditor-Cmd -run=pythonscript -script=.../Tools/import_hud.py."""
from pathlib import Path
import unreal as ue

dest = '/Game/Shadyport/Art/Barro/HUD'
args = ue.SystemLibrary.get_command_line().split()
if '-PortoGaiaChart' in args:
    names = ['CartaPortoGaia']
elif '-MarinaChart' in args:
    names = ['CartaMarina']
elif '-BrumaIcons' in args:
    names = ['BrumaIcons']
elif '-BrumaChart' in args:
    names = ['CartaBruma']
else:
    names = ['Barro']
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
    tex.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('lod_group',ue.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('mip_gen_settings',ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('never_stream',True)
    tex.set_editor_property('srgb',True)
    assert ue.EditorAssetLibrary.save_loaded_asset(tex,False)
    ue.log('HUD_C2 imported '+name)

