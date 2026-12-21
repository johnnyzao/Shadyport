"""Run only during coordinated integration in Unreal. No map changes."""
import unreal as ue
from pathlib import Path
import json
D=Path(__file__).resolve().parent
dest='/Game/Shadyport/Environments/Farm'
catalog=json.loads((D/'catalog.json').read_text())
tasks=[]
icons=[D/'Icons'/f'T_Farm_{i}{suffix}.png' for i in range(150,178) for suffix in ('','_Card')]
for path in icons+[D/'Meshes'/(name+'.fbx') for name in catalog]:
    assert path.is_file(),path
    task=ue.AssetImportTask()
    task.filename=str(path)
    task.destination_path=dest+('/Icons' if path in icons else '')
    task.destination_name=path.stem
    task.automated=True
    task.replace_existing=False
    task.save=False
    if path not in icons:
        opts=ue.FbxImportUI()
        opts.set_editor_property('automated_import_should_detect_type',False)
        opts.mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH
        opts.import_mesh=True
        opts.import_as_skeletal=False
        opts.import_materials=True
        opts.import_textures=False
        data=opts.static_mesh_import_data
        data.set_editor_property('combine_meshes',True)
        data.set_editor_property('auto_generate_collision',path.stem not in ('SM_Rotor','SM_Light','SM_LightPlus','SM_Irrigation'))
        data.set_editor_property('generate_lightmap_u_vs',False)
        task.options=opts
    tasks.append(task)
lib=ue.EditorAssetLibrary
assert all(not lib.does_asset_exist(t.destination_path+'/'+t.destination_name) for t in tasks),'Fresh import only'
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for t in tasks:
    path=t.destination_path+'/'+t.destination_name
    asset=lib.load_asset(path)
    if t.destination_name in catalog:
        assert isinstance(asset,ue.StaticMesh),path
        dims=asset.get_bounds().box_extent
        assert all(abs(2*x-y)<.5 for x,y in zip((dims.x,dims.y,dims.z),catalog[t.destination_name]['cm'])),path
        for slot in asset.get_editor_property('static_materials'):
            mat=slot.get_editor_property('material_interface')
            assert mat,path
            if mat.get_path_name().startswith(dest+'/'):
                lib.save_loaded_asset(mat,False)
    else:
        assert isinstance(asset,ue.Texture2D),path
        asset.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_EDITOR_ICON)
        asset.set_editor_property('lod_group',ue.TextureGroup.TEXTUREGROUP_UI)
        asset.set_editor_property('mip_gen_settings',ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
        asset.set_editor_property('filter',ue.TextureFilter.TF_TRILINEAR)
        asset.set_editor_property('never_stream',True)
        asset.set_editor_property('srgb',True)
    assert lib.save_loaded_asset(asset,False),path
    ue.log('FARM_F8 '+path)
