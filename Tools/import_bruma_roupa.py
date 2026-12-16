"""Import the pre-rendered wardrobe sprite sheet with UnrealEditor-Cmd."""
from pathlib import Path
import unreal as u
src=Path(__file__).resolve().parents[1]/'Assets/Interface/Bruma/Vestuario.png'
dest='/Game/Shadyport/Art/Bruma'
job=u.AssetImportTask()
for name,value in dict(filename=str(src),destination_path=dest,automated=True,save=False,
                       replace_existing=True,replace_existing_settings=True).items():
    job.set_editor_property(name,value)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([job])
tex=u.EditorAssetLibrary.load_asset(dest+'/Vestuario')
assert tex
tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
tex.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
tex.set_editor_property('never_stream',True)
tex.set_editor_property('srgb',True)
assert u.EditorAssetLibrary.save_loaded_asset(tex,False)
u.log('BRUMA_WARDROBE_UI '+tex.get_path_name())
