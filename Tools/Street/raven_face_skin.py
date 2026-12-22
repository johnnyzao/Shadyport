"""Run once on a private FitLab mount with the R3 transition mask in RAVEN_MASK."""
import os
import unreal as u
E=u.EditorAssetLibrary
L=u.MaterialEditingLibrary
u.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(['/FitLab'],True)
def props(obj,**attrs):
    for k,v in attrs.items(): obj.set_editor_property(k,v)
    return obj

path='/FitLab/M_RavenFaceLayers'
assert not E.does_asset_exist(path)
task=props(u.AssetImportTask(),automated=True,save=False,filename=os.environ['RAVEN_MASK'],destination_path='/FitLab',destination_name='T_RavenFold')
if not E.does_asset_exist('/FitLab/T_RavenFold'):
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex=props(task.get_objects()[0],srgb=False,compression_settings=u.TextureCompressionSettings.TC_MASKS)
    assert E.save_loaded_asset(tex,False)
tex=E.load_asset('/FitLab/T_RavenFold')
m=E.duplicate_loaded_asset(E.load_asset('/FitLab/M_RavenArmLayers_Forms'),path)
def node(kind,x,y,**attrs):
    return props(L.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y),**attrs)
def wire(a,b,p,key=''):
    assert L.connect_material_expressions(a,key,b,p),p
def output(name,kind,y,**attrs):
    pin=getattr(u.MaterialProperty,'MP_'+name)
    src=L.get_material_property_input_node(m,pin)
    assert src,name
    op=node(kind,120,y,**attrs)
    wire(src,op,'A')
    assert L.connect_material_property(op,'',pin)
    return op

gain=node('VectorParameter',-210,-820,parameter_name='RavenSkinGain',default_value=u.LinearColor(1,1,1,1))
for i,name in enumerate(['BASE_COLOR','SUBSURFACE_COLOR']):
    wire(gain,output(name,'Multiply',-700+i*200),'B')
fold=node('TextureSample',-490,1270,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
active=node('ScalarParameter',-470,1630,parameter_name='RavenFaceActive',default_value=0)
weight=node('Multiply',-150,1390)
wire(fold,weight,'A','R')
wire(active,weight,'B')
for i,name in enumerate(['NORMAL','ROUGHNESS']):
    blend=output(name,'LinearInterpolate',550+i*200,const_b=.605)
    if not i: wire(node('Constant3Vector',-140,930,constant=u.LinearColor(0,0,1,1)),blend,'B')
    wire(weight,blend,'Alpha')
assert E.save_loaded_asset(m,False)
u.log_warning('FACE_MATERIAL_READY')
