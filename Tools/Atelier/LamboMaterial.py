"""Import the Tripo maps into a single lit surface material."""
import unreal as u
from pathlib import Path
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Assets/Veiculos/Lambo'
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
folder='/Game/Shadyport/Art/Lambo/Bodywork/QuarterGlass'
assets.make_directory(folder)
material=folder+'/M_Lambo'
mat=assets.load_asset(material) if assets.does_asset_exist(material) else tools.create_asset('M_Lambo',folder,u.Material,u.MaterialFactoryNew())
mel.delete_all_material_expressions(mat)
mat.set_editor_property('two_sided',True)
maps=[]
for i,(kind,sampler) in enumerate([('Color',u.MaterialSamplerType.SAMPLERTYPE_COLOR),('RM',u.MaterialSamplerType.SAMPLERTYPE_MASKS),('Normal',u.MaterialSamplerType.SAMPLERTYPE_NORMAL)]):
 task=u.AssetImportTask()
 task.filename=str(src/('T_Lambo_'+kind+('.png' if i==2 else '.jpg')))
 task.destination_path=folder
 task.automated=True
 task.replace_existing=True
 task.save=True
 tools.import_asset_tasks([task])
 tex=assets.load_asset(task.imported_object_paths[0])
 tex.set_editor_property('compression_settings',[u.TextureCompressionSettings.TC_BC7,u.TextureCompressionSettings.TC_MASKS,u.TextureCompressionSettings.TC_NORMALMAP][i])
 tex.set_editor_property('srgb',i==0)
 if i==2:tex.set_editor_property('flip_green_channel',True)
 tex.set_editor_property('max_texture_size',2048)
 tex.set_editor_property('never_stream',True)
 assets.save_loaded_asset(tex)
 node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-1090,i*330)
 node.set_editor_property('texture',tex)
 node.set_editor_property('sampler_type',sampler)
 maps.append(node)

def expression(label,code,inputs,x,y,vector=False):
    pins=[]
    for name in inputs:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',name)
        pins.append(pin)
    result=mel.create_material_expression(mat,u.MaterialExpressionCustom,x,y)
    result.set_editor_property('inputs',pins)
    result.set_editor_property('description',label)
    result.set_editor_property('code',code)
    result.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3 if vector else u.CustomMaterialOutputType.CMOT_FLOAT1)
    for name,(node,channel) in inputs.items():
        assert mel.connect_material_expressions(node,channel,result,name)
    return result

# Work in linear light. The least bright channel rejects saturated lights and
# red calipers. One continuous paint mask drives all four material properties.
mask=expression('White enamel coverage',
    'return smoothstep(0.165,0.31,min(Albedo.r,min(Albedo.g,Albedo.b)));',
    {'Albedo':(maps[0],'RGB')},-705,-150)
# The roof atlas uses sRGB 24,32,55. Keep the analytic crown normals
# independent of normal-map compression and tangent flips on mirrored UVs.
navy=expression('Navy roof lacquer',
    'return 1.0-smoothstep(0.007,0.017,distance(Albedo,float3(0.00913,0.01444,0.0382)));',
    {'Albedo':(maps[0],'RGB')},-705,180)
for kind,i,channel,code,y in [
    ('BASE_COLOR',0,'RGB','return lerp(lerp(Detail,float3(0.00913,0.01444,0.0382),Navy),float3(0.79,0.815,0.845),Coat);',0),
    ('ROUGHNESS',1,'G','return lerp(lerp(clamp(Detail,0.36,0.85),0.43,Navy),0.32,Coat);',260),
    ('METALLIC',1,'B','return lerp(clamp(Detail,0.0,0.45),0.02,max(Coat,Navy));',470),
    ('NORMAL',2,'RGB','return normalize(lerp(Detail,float3(0,0,1),max(Coat,Navy)));',680)]:
    result=expression(kind,code,{'Detail':(maps[i],channel),'Coat':(mask,''),'Navy':(navy,'')},-360,y,channel=='RGB')
    assert mel.connect_material_property(result,'',getattr(u.MaterialProperty,'MP_'+kind))
# Shader compilation happens on first rendered load.
assert assets.save_loaded_asset(mat,False)
u.log('LAMBO_MATERIAL_OK')
