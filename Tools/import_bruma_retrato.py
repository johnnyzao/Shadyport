"""Import Slate sheets and the fixed screen-space cyclorama behind the avatar."""
from pathlib import Path
import unreal as u
import os
src=Path(__file__).resolve().parents[1]/'Assets/Interface/Bruma'
dest='/Game/Shadyport/Art/Bruma'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
skin_only=os.getenv('SHADYPORT_WARDROBE_SKIN')=='1'
sheets=('Estudio','CategoriasBruma') if skin_only else ('Estudio','CategoriasBruma','RostosLadrao','Estilos')
if os.getenv('SHADYPORT_WARDROBE_PORTRAITS')=='1':
    sheets=('RostosLadrao',)
for name in sheets:
    assert (src/(name+'.png')).is_file()
    job=u.AssetImportTask()
    for k,v in dict(filename=str(src/(name+'.png')),destination_path=dest,automated=True,save=False,
                    replace_existing=True,replace_existing_settings=True).items():
        job.set_editor_property(k,v)
    tools.import_asset_tasks([job])
    tex=lib.load_asset(dest+'/'+name)
    assert tex
    if name!='Estudio':
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('never_stream',True)
    tex.set_editor_property('srgb',True)
    assert lib.save_loaded_asset(tex,False)
    u.log('BRUMA_PORTRAIT '+tex.get_path_name())
    if skin_only or name!='Estudio': continue
    mat=lib.load_asset(dest+'/M_Estudio') if lib.does_asset_exist(dest+'/M_Estudio') else tools.create_asset('M_Estudio',dest,u.Material,u.MaterialFactoryNew())
    ed.delete_all_material_expressions(mat)
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    screen=ed.create_material_expression(mat,u.MaterialExpressionScreenPosition,-770,-80)
    sample=ed.create_material_expression(mat,u.MaterialExpressionTextureSample,-510,-80)
    sample.set_editor_property('texture',tex)
    assert ed.connect_material_expressions(screen,'',sample,'UVs')
    assert ed.connect_material_property(sample,'RGB',u.MaterialProperty.MP_EMISSIVE_COLOR)

    assert lib.save_loaded_asset(mat,False)
    u.log('BRUMA_PORTRAIT '+mat.get_path_name())

