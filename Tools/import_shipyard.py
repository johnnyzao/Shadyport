"""Run with the Unreal Python commandlet and SHADYPORT_ESTALEIRO_SRC set to the FBX staging directory."""
import os, json
from pathlib import Path
import unreal as ue

src=Path(os.environ['SHADYPORT_ESTALEIRO_SRC'])
folder='/Game/Shadyport/Estaleiro'
audio='/Game/Shadyport/Audio'
root=Path(__file__).resolve().parents[1]
tools=ue.AssetToolsHelpers.get_asset_tools()
lib=ue.EditorAssetLibrary
edit=ue.MaterialEditingLibrary
files=sorted(src.glob('SM_*.fbx'))
assert len(files)==9
palette=json.loads((src/'palette.json').read_text())
def ingest(file,destination,options=None):
    task=ue.AssetImportTask()
    for k,v in dict(filename=str(file), destination_path=destination, automated=True, save=True,
                    replace_existing=True, replace_existing_settings=True).items():
        task.set_editor_property(k,v)
    if options: task.set_editor_property('options',options)
    tools.import_asset_tasks([task])
    obj=lib.load_asset(destination+'/'+file.stem)
    if not obj: raise RuntimeError(str(file))
    return obj

def surface(name,rough):
    tex=ingest(src/('T_'+name+'.png'),folder)
    key='M_'+name
    path=folder+'/'+key
    mat=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(key,folder,ue.Material,ue.MaterialFactoryNew())
    edit.delete_all_material_expressions(mat)
    def node(cls,x,y):
        return edit.create_material_expression(mat,cls,x,y)
    tint=node(ue.MaterialExpressionVectorParameter,-780,0)
    tint.set_editor_property('parameter_name','Tint')
    tint.set_editor_property('default_value',ue.LinearColor(.3,.3,.3,1))
    sample=node(ue.MaterialExpressionTextureSample,-780,220)
    sample.set_editor_property('texture',tex)
    # Grayscale source maps are sampled as monochrome in the editor and cooked assets.
    sample.set_editor_property('sampler_type',ue.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE if tex.get_editor_property('compression_settings')==ue.TextureCompressionSettings.TC_GRAYSCALE else ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
    mix=node(ue.MaterialExpressionMultiply,-475,0)
    assert edit.connect_material_expressions(tint,'',mix,'A')
    assert edit.connect_material_expressions(sample,'R',mix,'B')
    assert edit.connect_material_property(mix,'',ue.MaterialProperty.MP_BASE_COLOR)
    bounce=node(ue.MaterialExpressionMultiply,-230,-160)
    bounce.set_editor_property('const_b',.19)
    assert edit.connect_material_expressions(mix,'',bounce,'A')
    assert edit.connect_material_property(bounce,'',ue.MaterialProperty.MP_EMISSIVE_COLOR)
    for i,(prop,val) in enumerate(((ue.MaterialProperty.MP_ROUGHNESS,rough),(ue.MaterialProperty.MP_SPECULAR,.24))):
        n=node(ue.MaterialExpressionConstant,-270,210+120*i)
        n.set_editor_property('r',val)
        assert edit.connect_material_property(n,'',prop)

    assert lib.save_loaded_asset(mat,False)
    return mat
bases={key:surface(key,r) for key,r in [('Clay',.76),('Timber',.64),('Weave',.88)]}
materials={}
for key,rgb in palette.items():
    path=folder+'/MI_'+key
    instance=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset('MI_'+key,folder,ue.MaterialInstanceConstant,ue.MaterialInstanceConstantFactoryNew())
    kind='Timber' if key in ['wood','grain','drift'] else 'Weave' if key in ['rub','ink'] else 'Clay'
    edit.set_material_instance_parent(instance,bases[kind])
    assert edit.set_material_instance_vector_parameter_value(instance,'Tint',ue.LinearColor(*rgb,1))
    edit.update_material_instance(instance)
    assert lib.save_loaded_asset(instance,False)
    materials[key]=instance

for file in files:
    settings=ue.FbxImportUI()
    settings.set_editor_property('automated_import_should_detect_type',False)
    settings.set_editor_property('mesh_type_to_import',ue.FBXImportType.FBXIT_STATIC_MESH)
    for k in ('import_materials','import_textures','import_as_skeletal','import_animations'):
        settings.set_editor_property(k,False)
    data=settings.get_editor_property('static_mesh_import_data')
    data.set_editor_property('combine_meshes',True)
    data.set_editor_property('auto_generate_collision',False)
    data.set_editor_property('normal_import_method',ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    mesh=ingest(file,folder,settings)
    for i,slot in enumerate(mesh.get_editor_property('static_materials')):
        key=str(slot.get_editor_property('material_slot_name')).split('.')[0].split('_')[0]
        mesh.set_material(i,materials[key])
    assert lib.save_loaded_asset(mesh,False)
    if not file.stem.startswith('SM_Tag'):
        name=file.stem[3:]
        wave=ingest(root/'Assets/Weapons/Shipyard/Audio'/(name+'.wav'),audio)
        assert wave.get_editor_property('duration')>0
    ue.log('ESTALEIRO_OK '+file.stem)


