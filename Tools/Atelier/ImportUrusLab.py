"""Unreal 5.9 commandlet for the opt-in Urus Lab exterior. Assets isolated from the fleet."""
from pathlib import Path
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
SRC=ROOT/'output/urus-lab/Art'
DEST='/Game/Shadyport/Art/UrusLab'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
edit=u.MaterialEditingLibrary
mp=u.MaterialProperty
st=u.MaterialSamplerType
tc=u.TextureCompressionSettings

def put(obj,**attrs):
    for k,v in attrs.items():
        obj.set_editor_property(k,v)
    return obj

def texture(name,compression):
    task=put(u.AssetImportTask(),filename=str(SRC/(name+'.png')),destination_path=DEST,
             automated=True,replace_existing=True,replace_existing_settings=True,save=False)
    tools.import_asset_tasks([task])
    tex=lib.load_asset(DEST+'/'+name)
    assert tex and tex.blueprint_get_size_x()==2048 and tex.blueprint_get_size_y()==2048,name
    put(tex,srgb=compression==tc.TC_DEFAULT,compression_settings=compression,
        flip_green_channel=compression==tc.TC_NORMALMAP)
    assert lib.save_loaded_asset(tex,False)
    return tex

color=texture('BaseColor',tc.TC_DEFAULT)
orm=texture('ORM',tc.TC_MASKS)
normal=texture('Normal',tc.TC_NORMALMAP)

def material(slot,roughness,metallic):
    name='M_Lab'+slot
    path=DEST+'/'+name
    m=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    put(m,two_sided=True)
    def sample(tex,kind,y):
        return put(edit.create_material_expression(m,u.MaterialExpressionTextureSample,-900,y),texture=tex,sampler_type=kind)
    # Uniform paint and rubber seals cannot inherit neighbouring texels at any mip.
    if slot in ("Paint","Trim"):
        paint=slot=="Paint"
        tint=(.77,.755,.71) if paint else (.008,.011,.016)
        c=put(edit.create_material_expression(m,u.MaterialExpressionConstant3Vector,-420,-180),
              constant=u.LinearColor(*tint))
        assert edit.connect_material_property(c,'',mp.MP_BASE_COLOR)
        for i,(prop,value) in enumerate([(mp.MP_ROUGHNESS,.36 if paint else .59),
                                          (mp.MP_METALLIC,.06 if paint else 0.)]):
            node=put(edit.create_material_expression(m,u.MaterialExpressionConstant,-360,120*i),r=value)
            assert edit.connect_material_property(node,'',prop)
    else:
        rgb=sample(color,st.SAMPLERTYPE_COLOR,-320)
        masks=sample(orm,st.SAMPLERTYPE_MASKS,0)
        n=sample(normal,st.SAMPLERTYPE_NORMAL,580)
        assert edit.connect_material_property(rgb,'RGB',mp.MP_BASE_COLOR)
        assert edit.connect_material_property(n,'RGB',mp.MP_NORMAL)
        assert edit.connect_material_property(masks,'R',mp.MP_AMBIENT_OCCLUSION)
        for i,(channel,limits,prop) in enumerate([('G',roughness,mp.MP_ROUGHNESS),('B',metallic,mp.MP_METALLIC)]):
            clamp=put(edit.create_material_expression(m,u.MaterialExpressionClamp,-370,i*230),
                      min_default=limits[0],max_default=limits[1])
            assert edit.connect_material_expressions(masks,channel,clamp,'')
            assert edit.connect_material_property(clamp,'',prop)
    # Save the graph under NullRHI. The rendered Development probe compiles its shaders.
    assert lib.save_loaded_asset(m,False)
    u.log('URUS_LAB_IMPORTED '+name)

for row in [
    ('Paint',(.24,.39),(0.,.15)),('Metal',(.23,.52),(.65,1.)),
    ('Lights',(.13,.29),(0.,.2)),('Trim',(.41,.78),(0.,.12)),
    ('Mirror',(.16,.45),(0.,.75)),('Grille',(.34,.62),(.1,.6)),
    ('Rim',(.21,.46),(.57,.94))]:
    material(*row)
u.log('URUS_LAB_IMPORT PASS')
