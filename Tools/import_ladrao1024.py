"""Run after export_ladrao1024.py via UnrealEditor-Cmd -run=pythonscript."""
from pathlib import Path
import unreal as u
src=Path(__file__).resolve().parents[1]/'Assets/Personagens/Modelos/Ladrao1024'
dest='/Game/Shadyport/Pessoas/Ladrao1024'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
ed=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')

def load(filename,options=None):
    task=u.AssetImportTask()
    task.filename=str(src/filename)
    task.destination_path=dest
    task.automated=True
    task.replace_existing=True
    task.save=True
    if options: task.options=options
    tools.import_asset_tasks([task])
    assert task.imported_object_paths,filename
    return lib.load_asset(task.imported_object_paths[0])

def material(part):
    name='M_Ladrao_'+part
    path=dest+'/'+name
    m=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    ed.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',part=='Corpo')
    for i,kind in enumerate(['D','RM']+(['N'] if part=='Corpo' else [])):
        t=load(f'T_Ladrao_{part}_{kind}.png')
        samp=u.MaterialSamplerType.SAMPLERTYPE_COLOR
        if kind!='D':
            normal=kind=='N'
            t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP if normal else u.TextureCompressionSettings.TC_MASKS)
            t.set_editor_property('srgb',False)
            if normal:t.set_editor_property('flip_green_channel',True)
            samp=u.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else u.MaterialSamplerType.SAMPLERTYPE_MASKS
        else:
            t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_DEFAULT)
            t.set_editor_property('srgb',True)
        lib.save_loaded_asset(t,False)
        node=ed.create_material_expression(m,u.MaterialExpressionTextureSample,-510,i*270)
        node.set_editor_property('texture',t)
        node.set_editor_property('sampler_type',samp)
        props={'D':[('RGB','BASE_COLOR')],'RM':[('G','ROUGHNESS'),('B','METALLIC')],'N':[('RGB','NORMAL')]}
        for channel,prop in props[kind]:
            assert ed.connect_material_property(node,channel,getattr(u.MaterialProperty,'MP_'+prop))
    ed.recompile_material(m)
    lib.save_loaded_asset(m,False)
    return m

fbx=u.FbxImportUI()
fbx.import_materials=False
fbx.import_textures=False
fbx.import_as_skeletal=False
d=fbx.static_mesh_import_data
d.set_editor_property('combine_meshes',True)
d.set_editor_property('generate_lightmap_u_vs',False)
d.set_editor_property('auto_generate_collision',False)
d.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
mesh=load('SM_Ladrao1024.fbx',fbx)
slots=[str(x.material_slot_name) for x in mesh.get_editor_property('static_materials')]
u.log('LADRAO_SLOTS '+str(slots)+' '+str(mesh.get_bounding_box()))
assert set(slots)=={'Corpo','Cabeca'}
for i,slot in enumerate(slots):mesh.set_material(i,material(slot))
lib.save_loaded_asset(mesh,False)
assert abs(mesh.get_bounds().box_extent.z*2-182)<1
u.log('LADRAO_OK '+mesh.get_path_name())
