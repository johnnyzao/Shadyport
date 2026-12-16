"""Import the humanoid skeletal meshes and their surface maps in Unreal Editor."""
from pathlib import Path
from os import environ
from struct import unpack
import unreal as u
root=Path(__file__).resolve().parents[1]
src=root/'Assets/Personagens/Importacao'
dest='/Game/Shadyport/Pessoas/Retrato'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
ed=u.MaterialEditingLibrary
masked_kinds={'Eyes','Brow','Lash'}
roughness={'Eyes':.48,'Skin':.79,'Hair':.87,'Coat':.91,'Shoes':.84,'Brow':.85,'Lash':.82,'Gloves':.89}
specular={'Eyes':.28,'Skin':.21}
def task(path,opts=None):
    item=u.AssetImportTask()
    for k,v in dict(filename=str(path),destination_path=dest,automated=True,save=False,replace_existing=True,replace_existing_settings=True).items():
        item.set_editor_property(k,v)
    if opts: item.set_editor_property('options',opts)
    tools.import_asset_tasks([item])
    result=lib.load_asset(dest+'/'+path.stem)
    if not result: raise RuntimeError('No result '+path.name+' '+str(item.imported_object_paths))
    return result

def import_color(file,kind):
    tex=task(file)
    tex.set_editor_property('never_stream',kind=='Eyes')
    if kind=='Eyes':
        # The pupil occupies just a few pixels in the portrait. Avoid a blurred
        # lower mip when the rest of the level puts pressure on streaming.
        tex.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('compression_no_alpha',kind not in masked_kinds)
    assert lib.save_loaded_asset(tex,False)
    with file.open('rb') as png:
        png.seek(16)
        width,height=unpack('>II',png.read(8))
    assert 32<=min(width,height)<=max(width,height)<=1024
    assert (tex.blueprint_get_size_x(),tex.blueprint_get_size_y())==(width,height)
    u.log(f'PERSON_TEXTURE {file.stem} {width}x{height} {file.stat().st_size}')
    return tex


def make_material(file, reuse=False):
    name=file.stem[2:]
    kind=name.split('_')[-1]
    gloves=kind=="Gloves"
    if not gloves:
        tex=lib.load_asset(dest+'/'+file.stem) if reuse else import_color(file,kind)
    label='M_'+name
    mat=lib.load_asset(dest+'/'+label) if lib.does_asset_exist(dest+'/'+label) else tools.create_asset(label,dest,u.Material,u.MaterialFactoryNew())
    ed.delete_all_material_expressions(mat)
    masked=kind in masked_kinds
    mat.set_editor_property('two_sided',masked or kind=='Coat')
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED if masked else u.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property('opacity_mask_clip_value',.28 if kind=='Eyes' else .61 if kind=='Lash' else .18)
    ed.set_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    ed.set_material_usage(mat,u.MaterialUsage.MATUSAGE_MORPH_TARGETS)
    tint=ed.create_material_expression(mat,u.MaterialExpressionVectorParameter,-700,240)
    tint.set_editor_property('parameter_name','Tint')
    tint.set_editor_property('default_value',u.LinearColor(1,1,1,1))
    if gloves:
        tint.set_editor_property('default_value',u.LinearColor(.057,.080,.092,1))
        assert ed.connect_material_property(tint,'',u.MaterialProperty.MP_BASE_COLOR)
    else:
        sample=ed.create_material_expression(mat,u.MaterialExpressionTextureSample,-710,-110)
        sample.set_editor_property('texture',tex)
        color=ed.create_material_expression(mat,u.MaterialExpressionMultiply,-340,0)
        assert ed.connect_material_expressions(sample,'RGB',color,'A')
        assert ed.connect_material_expressions(tint,'',color,'B')
        if kind=='Coat':
            # Tint only the cyan insert. The zip, white collar, strap, trousers and
            # charcoal cloth all use the same texture without a second mask sampler.
            def link(a,b,pin,channel=''):
                assert ed.connect_material_expressions(a,channel,b,pin)
            chroma=ed.create_material_expression(mat,u.MaterialExpressionSubtract,-410,480)
            link(sample,chroma,'A','B')
            link(sample,chroma,'B','R')
            threshold=ed.create_material_expression(mat,u.MaterialExpressionSubtract,-210,480)
            threshold.set_editor_property('const_b',.031)
            link(chroma,threshold,'A')
            strength=ed.create_material_expression(mat,u.MaterialExpressionMultiply,-30,480)
            strength.set_editor_property('const_b',14.)
            link(threshold,strength,'A')
            mask=ed.create_material_expression(mat,u.MaterialExpressionSaturate,150,480)
            link(strength,mask,'')
            mix=ed.create_material_expression(mat,u.MaterialExpressionLinearInterpolate,360,0)
            link(sample,mix,'A','RGB')
            link(color,mix,'B')
            link(mask,mix,'Alpha')
            color=mix
        assert ed.connect_material_property(color,'',u.MaterialProperty.MP_BASE_COLOR)
        if masked: assert ed.connect_material_property(sample,'A',u.MaterialProperty.MP_OPACITY_MASK)
    for i,(prop,value) in enumerate([(u.MaterialProperty.MP_ROUGHNESS,roughness[kind]),(u.MaterialProperty.MP_SPECULAR,specular.get(kind,.18))]):
        node=ed.create_material_expression(mat,u.MaterialExpressionConstant,-320,240+100*i)
        node.set_editor_property('r',value)
        ed.connect_material_property(node,'',prop)
    assert lib.save_loaded_asset(mat,False)
    assert str(tint.get_editor_property('parameter_name'))=='Tint'
    u.log(f'PERSON_MATERIAL {label} {mat.get_editor_property("blend_mode")} Tint roughness={roughness[kind]}')
    return mat

def character(file,skel):
    opt=u.FbxImportUI()
    for key,value in dict(automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,import_as_skeletal=True,import_mesh=True,import_materials=False,import_textures=False,import_animations=False,create_physics_asset=False,skeleton=skel).items():
        opt.set_editor_property(key,value)
    data=opt.get_editor_property('skeletal_mesh_import_data')
    data.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    data.set_editor_property('update_skeleton_reference_pose',False)
    data.set_editor_property('use_t0_as_ref_pose',False)
    data.set_editor_property('import_morph_targets',True)
    result=task(file,opt)
    assert result.get_editor_property('skeleton')==skel
    slots=list(result.get_editor_property('materials'))
    labels=[str(s.get_editor_property('material_slot_name')) for s in slots]
    assert set(labels)=={file.stem[3:]+'_'+kind for kind in roughness},labels
    u.log('PERSON_SLOTS '+str(labels))
    for i,(label,slot) in enumerate(zip(labels,slots)):
        mat=make_material(src/('T_'+label+'.png'))
        slot.set_editor_property('material_interface',mat)
        slots[i]=slot
    result.set_editor_property('materials',slots)
    assert len(slots)==8
    for label,slot in zip(labels,result.get_editor_property('materials')):
        assigned=slot.get_editor_property('material_interface')
        assert assigned and assigned.get_name()=='M_'+label, label
    if hasattr(result,"get_bounds"):
        extent=result.get_bounds().box_extent
        u.log('PERSON_BOUNDS '+file.stem+' '+str(extent))
        assert 77<extent.z<104
    assert lib.save_loaded_asset(result,False)
    u.log('PERSON_OK '+result.get_path_name())
if environ.get('SHADYPORT_RETRATO_EYES')=='1':
    for key in ('Duarte','Leonor'):
        make_material(src/('T_'+key+'_Eyes.png'))
        make_material(src/('T_'+key+'_Lash.png'),True)
elif environ.get('SHADYPORT_RETRATO_MATERIALS')=='1':
    for key in ('Duarte','Leonor'):
        for kind in roughness:
            make_material(src/('T_'+key+'_'+kind+'.png'),True)
elif environ.get('SHADYPORT_PESSOAS_COAT_COLORS')=='1':
    for key in ('Duarte','Leonor'):
        file=src/('T_'+key+'_Coat.png')
        assert lib.does_asset_exist(dest+'/'+file.stem)
        import_color(file,'Coat')
else:
    skel=lib.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
    assert skel
    u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
    for file in sorted(src.glob('SK_*.fbx')): character(file,skel)

