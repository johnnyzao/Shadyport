"""UE 5.9 commandlet. Resources for the main Shadyport project in /Game/Shadyport/Caldera."""
import os, json
from pathlib import Path
import unreal as u

here=Path(__file__).resolve().parent
models=here.parent/'Assets/Grenades/Caldera/Models'
audio=here.parent/'Assets/Grenades/Caldera/Audio'
folder='/Game/Shadyport/Caldera'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
P=u.MaterialProperty

# Material slot stored in the pieces -> name of the instance
NAMES={'Aco':'Steel','Agata':'Agate','Alcatrao':'Tar','Basalto':'Basalt','Cobre':'Copper','Lilas':'Lilac','Lima':'Lime','Marfim':'Ivory','Mel':'Honey','Menta':'Mint','Ouro':'Gold','Pano':'Cloth','Petroleo':'Petrol','Pinhal':'Pinewood','Rosa':'Rose','Tijolo':'Brick','Vermelho':'Red','Violeta':'Violet'}

def ingest(file,options=None):
    task=u.AssetImportTask()
    for k,v in dict(filename=str(file),destination_path=folder,automated=True,save=True,
                    replace_existing=True,replace_existing_settings=True).items():
        task.set_editor_property(k,v)
    if options: task.set_editor_property('options',options)
    tools.import_asset_tasks([task])
    obj=lib.load_asset(folder+'/'+file.stem)
    assert obj, str(file)
    return obj

def asset(key,cls,factory):
    path=folder+'/'+key
    return lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(key,folder,cls,factory())

def material(key):
    m=asset(key,u.Material,u.MaterialFactoryNew)
    ed.delete_all_material_expressions(m)
    return m

def prop(obj,**kwargs):
    for k,v in kwargs.items(): obj.set_editor_property(k,v)
    return obj

def node(cls,x,y,**kwargs):
    return prop(ed.create_material_expression(m,cls,x,y),**kwargs)
def connect(src,dst,key):
    assert ed.connect_material_expressions(src,'',dst,key),key
def output(n,p):
    assert ed.connect_material_property(n,'',p)
def save(m):
    assert lib.save_loaded_asset(m,False)

if not os.environ.get('CALDERA_VFX_ONLY'):
    m=material('M_Clay')
    tint=node(u.MaterialExpressionVectorParameter,-600,0,parameter_name='Tint',default_value=u.LinearColor(.3,.3,.3,1))
    output(tint,P.MP_BASE_COLOR)
    bounce=node(u.MaterialExpressionMultiply,-300,-160,const_b=.24)
    connect(tint,bounce,'A')
    output(bounce,P.MP_EMISSIVE_COLOR)
    for i,(p,v) in enumerate([(P.MP_ROUGHNESS,.69),(P.MP_SPECULAR,.24)]):
        output(node(u.MaterialExpressionConstant,-320,150+125*i,r=v),p)
    save(m)
    def linear(v):return ((v/255+.055)/1.055)**2.4 if v>10 else v/3294.6
    palette={}
    for name,hexval in json.loads((models/'paleta.json').read_text(encoding='utf8')).items():
        mi=asset('MI_'+NAMES.get(name,name),u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew)
        ed.set_material_instance_parent(mi,m)
        ed.set_material_instance_vector_parameter_value(mi,'Tint',u.LinearColor(*map(linear,bytes.fromhex(hexval[1:])),1))
        ed.update_material_instance(mi)
        save(mi)
        palette[name]=mi

    for file in sorted(models.glob('*.fbx')):
        options=u.FbxImportUI()
        prop(options,automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
             import_materials=False,import_textures=False,import_as_skeletal=False,import_animations=False)
        prop(options.get_editor_property('static_mesh_import_data'),combine_meshes=True,auto_generate_collision=False,
             normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        mesh=ingest(file,options)
        for i,slot in enumerate(mesh.get_editor_property('static_materials')):
            key=str(slot.get_editor_property('material_slot_name')).split('.')[0]
            mesh.set_material(i,palette[key])
        save(mesh)
        u.log('CALDERA_OK '+file.stem+' '+str(mesh.get_bounds().box_extent))
    for file in sorted(audio.glob('*.wav')):
        wave=ingest(file)
        assert wave.get_editor_property('duration')>0
        u.log('CALDERA_AUDIO '+file.stem)
    m=material('M_Gloss')
    prop(m,shading_model=u.MaterialShadingModel.MSM_UNLIT)
    output(node(u.MaterialExpressionVectorParameter,-450,0,parameter_name='Tint'),P.MP_EMISSIVE_COLOR)
    save(m)
m=material('M_DenseTide_HD')
prop(m,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT,
     two_sided=True,disable_depth_test=True)
params={
    'Pos':node(u.MaterialExpressionWorldPosition,-950,0),
    'Eye':node(u.MaterialExpressionCameraPositionWS,-950,160),
    'CameraRay':node(u.MaterialExpressionCameraVectorWS,-950,320),
    'Facing':node(u.MaterialExpressionTwoSidedSign,-950,460),
    'OpaqueDepth':node(u.MaterialExpressionSceneDepth,-950,550),
    'SurfaceDepth':node(u.MaterialExpressionPixelDepth,-950,640),
}
for i,(key,value) in enumerate([('GroundOrigin',u.LinearColor(0,0,0,0)),
                                ('CutPoint',u.LinearColor(0,0,0,0)),
                                ('CutDir',u.LinearColor(1,0,0,0))]):
    params[key]=node(u.MaterialExpressionVectorParameter,-950,780+i*150,parameter_name=key,default_value=value)
for i,(key,value) in enumerate([('Age',-10.),('Kind',0.),('Shot',-10.),('Blast',-10.),('Lifetime',30.),('Spread',1.25)]):
    params[key]=node(u.MaterialExpressionScalarParameter,-950,1280+i*150,parameter_name=key,default_value=value)
custom=node(u.MaterialExpressionCustom,-545,0,code=(here/'caldera_world.hlsl').read_text(encoding='utf8'),
            output_type=u.CustomMaterialOutputType.CMOT_FLOAT4,
            inputs=[prop(u.CustomInput(),input_name=k) for k in params])
for k,n in params.items(): connect(n,custom,k)
for idx,out in enumerate([P.MP_EMISSIVE_COLOR,P.MP_OPACITY]):
    mask=node(u.MaterialExpressionComponentMask,-215,idx*250,r=not idx,g=not idx,b=not idx,a=bool(idx))
    connect(custom,mask,'')
    output(mask,out)
save(m)
u.log('CALDERA_IMPORT_DONE')

