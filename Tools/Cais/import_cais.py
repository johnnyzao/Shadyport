"""Unreal 5.9 Python commandlet. Import the five Cais backpacks. The old clothes are no longer part of the game."""
from pathlib import Path
import os
import unreal as u

src=Path(os.environ['SHADYPORT_CAIS'])
dest='/Game/Shadyport/Pessoas/Ladrao1024/Cais'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
edit=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
skeleton=lib.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
assert skeleton


def settings(obj,**kwargs):
    for k,v in kwargs.items():
        obj.set_editor_property(k,v)
    return obj


def load(file,**kwargs):
    job=settings(u.AssetImportTask(),filename=str(file),destination_path=dest,automated=True,
        replace_existing=True,replace_existing_settings=True,save=False,**kwargs)
    tools.import_asset_tasks([job])
    assert job.imported_object_paths, file
    obj=lib.load_asset(job.imported_object_paths[0])
    assert obj and obj.get_name()==file.stem
    return obj


def save(obj):
    assert lib.save_loaded_asset(obj,False)


def icon(name):
    tex=load(src/name)
    settings(tex,compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
        lod_group=u.TextureGroup.TEXTUREGROUP_UI,mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
        never_stream=True,srgb=True)
    save(tex)


def material():
    tex=load(src/'T_Cais.png')
    settings(tex,srgb=True)
    save(tex)
    path=dest+'/M_Cais'
    mat=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset('M_Cais',dest,u.Material,u.MaterialFactoryNew())
    settings(mat,two_sided=True)
    edit.delete_all_material_expressions(mat)
    edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    sample=settings(edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-510,0),
                    texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    assert edit.connect_material_property(sample,'RGB',u.MaterialProperty.MP_BASE_COLOR)
    for i,(prop,value) in enumerate([(u.MaterialProperty.MP_ROUGHNESS,.79),(u.MaterialProperty.MP_SPECULAR,.29)]):
        node=settings(edit.create_material_expression(mat,u.MaterialExpressionConstant,-320,310+120*i),r=value)
        assert edit.connect_material_property(node,'',prop)
    edit.recompile_material(mat)
    save(mat)
    return mat


def import_mesh(file,mat):
    sk=file.stem.startswith('SK_')
    opt=settings(u.FbxImportUI(),automated_import_should_detect_type=False,
        mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH if sk else u.FBXImportType.FBXIT_STATIC_MESH,
        import_as_skeletal=sk,import_mesh=True,import_materials=False,import_textures=False,import_animations=False)
    if sk:
        settings(opt,create_physics_asset=False,skeleton=skeleton)
        data=settings(opt.get_editor_property('skeletal_mesh_import_data'),update_skeleton_reference_pose=False,
                      use_t0_as_ref_pose=False,import_morph_targets=False)
    else:
        data=settings(opt.get_editor_property('static_mesh_import_data'),combine_meshes=True,
                      auto_generate_collision=False,generate_lightmap_u_vs=False)
    settings(data,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    mesh=load(file,options=opt)
    if sk:
        assert mesh.get_editor_property('skeleton')==skeleton
        slots=list(mesh.get_editor_property('materials'))
        assert len(slots)==1
        settings(slots[0],material_interface=mat)
        settings(mesh,materials=slots)
    else:
        mesh.set_material(0,mat)
        assert mesh.get_material(0)==mat
    b=mesh.get_bounds()
    u.log(f'CAIS {mesh.get_name()} {b.origin} {b.box_extent}')
    assert 85<b.origin.z<190 and .5<b.box_extent.z<42
    if 'Mochila' in file.name:
        assert b.origin.y<0
    save(mesh)


for n in range(1,6):
    icon(f'T_Mochila{n:02}.png')
if not os.environ.get('SHADYPORT_CAIS_ICONS'):
    mat=material()
    files=sorted(src.glob('SM_Mochila*.fbx'))
    assert len(files)==5
    for file in files:
        import_mesh(file,mat)
u.log('CAIS_OK')

