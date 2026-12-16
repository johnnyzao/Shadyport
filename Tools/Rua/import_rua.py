"""Import the street characters: bodies, hair, beards, ink layers and their materials."""
import os
from pathlib import Path
import unreal as u
SRC=Path(os.environ['SHADYPORT_RUA'])
DEST='/Game/Shadyport/Pessoas/Rua'
LIB=u.EditorAssetLibrary;TOOLS=u.AssetToolsHelpers.get_asset_tools();EDIT=u.MaterialEditingLibrary
MP=u.MaterialProperty
ONLY=os.environ.get('SHADYPORT_RUA_ONLY','')

def run(task):
    task.automated=True;task.replace_existing=True;task.save=False;TOOLS.import_asset_tasks([task]);assert task.imported_object_paths,task.filename
    return LIB.load_asset(task.imported_object_paths[0])
def texture(png):
    n=png.stem;t=u.AssetImportTask();t.filename=str(png);t.destination_path=DEST+'/Texturas'
    x=run(t);C=u.TextureCompressionSettings
    color=n.startswith(('T_Pele_M','T_Pele_F','T_Marca','T_Olho','T_Dentes','T_Rua_UI')) and not n.endswith(('_N','_RM'))
    mode=C.TC_NORMALMAP if n.endswith('_N') else C.TC_GRAYSCALE if n=='T_Tinta_Zonas' or n.startswith(('T_Corte','T_Barba')) else C.TC_BC7
    x.set_editor_property('compression_settings',mode);x.set_editor_property('srgb',color)
    if n=='T_Tinta_Zonas':x.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS);x.set_editor_property('filter',u.TextureFilter.TF_NEAREST)
    if n.startswith('T_Pele') or n in('T_Tinta','T_Madeixas'):x.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_SHARPEN2)
    # The wardrobe is seen up close: a late mip shows blurred ink and cloth.
    x.set_editor_property('never_stream',True)
    assert LIB.save_loaded_asset(x,False);return x

class Mat:
    def __init__(s,name,**kw):
        p=DEST+'/Materiais/'+name
        s.m=LIB.load_asset(p) if LIB.does_asset_exist(p) else TOOLS.create_asset(name,DEST+'/Materiais',u.Material,u.MaterialFactoryNew())
        EDIT.delete_all_material_expressions(s.m);s.y=-600
        for k,v in kw.items():s.m.set_editor_property(k,v)
        EDIT.set_material_usage(s.m,u.MaterialUsage.MATUSAGE_SKELETAL_MESH);EDIT.set_material_usage(s.m,u.MaterialUsage.MATUSAGE_MORPH_TARGETS)
    def node(s,t,x=-800,**kw):
        e=EDIT.create_material_expression(s.m,t,x,s.y);s.y+=170
        for k,v in kw.items():e.set_editor_property(k,v)
        return e
    def tex(s,name,asset,kind,uv=None):
        e=s.node(u.MaterialExpressionTextureSampleParameter2D,parameter_name=name,texture=LIB.load_asset(DEST+'/Texturas/'+asset),sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
        if uv:assert EDIT.connect_material_expressions(uv,'',e,'UVs')
        return e
    def scalar(s,n,v=0):return s.node(u.MaterialExpressionScalarParameter,parameter_name=n,default_value=v)
    def vector(s,n,c=(0,0,0,1)):return s.node(u.MaterialExpressionVectorParameter,parameter_name=n,default_value=u.LinearColor(*c))
    def custom(s,code,pins,out='CMOT_FLOAT3'):
        a=[]
        for k in pins:
            i=u.CustomInput();i.set_editor_property('input_name',k);a.append(i)
        e=s.node(u.MaterialExpressionCustom,-150,inputs=a,code=code,output_type=getattr(u.CustomMaterialOutputType,out))
        for k,(n,c) in pins.items():assert EDIT.connect_material_expressions(n,c,e,k),k
        return e
    def out(s,n,c,p):assert EDIT.connect_material_property(n,c,p)
    def done(s):EDIT.recompile_material(s.m);assert LIB.save_loaded_asset(s.m,False);return s.m

def skin(view=False):
    # The view material is the same skin, cut to the arms for the first-person camera.
    a=Mat('M_PeleVista',blend_mode=u.BlendMode.BLEND_MASKED) if view else Mat('M_Pele');uv=a.node(u.MaterialExpressionTextureCoordinate,-1500)
    face=a.node(u.MaterialExpressionCustom,-1200,code='return float2(UV.x*2,UV.y*2048.0/1344.0);',output_type=u.CustomMaterialOutputType.CMOT_FLOAT2)
    i=u.CustomInput();i.set_editor_property('input_name','UV');face.set_editor_property('inputs',[i]);assert EDIT.connect_material_expressions(uv,'',face,'UV')
    S=a.tex('Pele','T_Pele_M2','COLOR');R=a.tex('Rugosidade','T_Pele_M_RM','MASKS' if False else 'LINEAR_COLOR');N=a.tex('Relevo','T_Pele_M_N','NORMAL')
    mk=a.tex('Maquilhagem','T_Maq_soft','LINEAR_COLOR',face);mr=a.tex('Marca','T_Marca_brow_cut','COLOR',face)
    ct=a.tex('Corte','T_Corte_buzz','LINEAR_GRAYSCALE',face);bd=a.tex('Barba','T_Barba_full','LINEAR_GRAYSCALE',face)
    ink=a.tex('Tinta','T_Tinta','LINEAR_COLOR');zone=a.tex('Zonas','T_Tinta_Zonas','LINEAR_GRAYSCALE')
    pins=dict(UV=(uv,''),S=(S,'RGB'),Cloth=(S,'A'),Mk=(mk,'RGB'),Mr=(mr,'RGB'),MrA=(mr,'A'),Ct=(ct,'R'),Bd=(bd,'R'),Ink=(ink,'RGBA'),Zone=(zone,'R'),
        Shadow=(a.vector('CorSombra',(.2,.05,.1,1)),'RGB'),Lip=(a.vector('CorLabios',(.3,.1,.1,1)),'RGB'),Hair=(a.vector('CorCabelo',(.02,.02,.02,1)),'RGB'),Beard=(a.vector('CorBarba',(.02,.02,.02,1)),'RGB'),
        A=(a.vector('TintaA'),'RGB'),B=(a.vector('TintaB'),'RGB'),OMk=(a.scalar('TemMaquilhagem'),''),OMr=(a.scalar('TemMarca'),''),OCt=(a.scalar('TemCorte'),''),OBd=(a.scalar('TemBarba'),''),Stage=(a.scalar('Palco',1),''))
    code='''// The stage lamp washes out the skin. Deepen it and leave the cloth alone.
float3 c=lerp(S,lerp(S,pow(max(S,0),1.18)*.80,Stage),Cloth);
float face=step(UV.x,.5)*step(UV.y,1344.0/2048.0);
// Choice 0 is bare skin. Choices 1 to 4 read one channel of the ink sheet.
float id=round(Zone*255.0/40.0);
float pick=id<.5?0:id<1.5?A.x:id<2.5?A.y:id<3.5?A.z:id<4.5?B.x:id<5.5?B.y:B.z;
float ink=pick<.5?0:pick<1.5?Ink.r:pick<2.5?Ink.g:pick<3.5?Ink.b:Ink.a;
c=lerp(c,float3(.004,.0054,.0073),ink*Cloth);
float w=face*OMk;
c=c*(1-w*Mk.b)+w*(Mk.r*Shadow+Mk.g*Lip);
c=lerp(c,Mr,MrA*face*OMr);
c=lerp(c,min(c,Hair*.8+.012),Ct*face*OCt);
c=lerp(c,min(c,Beard*.8+.01),Bd*face*OBd);
return c;'''
    col=a.custom(code,pins);a.out(col,'',MP.MP_BASE_COLOR)
    r=a.custom('return clamp(lerp(R,.72,.6*saturate((Ct*OCt+Bd*OBd)*step(UV.x,.5)*step(UV.y,1344.0/2048.0))),.34,.95);',dict(R=(R,'G'),Ct=pins['Ct'],OCt=pins['OCt'],Bd=pins['Bd'],OBd=pins['OBd'],UV=pins['UV']),'CMOT_FLOAT1')
    a.out(r,'',MP.MP_ROUGHNESS);a.out(N,'RGB',MP.MP_NORMAL)
    sp=a.scalar('Especular',.35);a.out(sp,'',MP.MP_SPECULAR)
    if view:
        at=a.node(u.MaterialExpressionPreSkinnedPosition,-900);hold=a.node(u.MaterialExpressionVertexInterpolator,-600);assert EDIT.connect_material_expressions(at,'',hold,'')
        a.out(a.custom('return abs(P.x)>21 && P.z>60;',dict(P=(hold,'')),'CMOT_FLOAT1'),'',MP.MP_OPACITY_MASK)
    return a.done()
def hair():
    a=Mat('M_Cabelo',two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.36)
    t=a.tex('Madeixas','T_Madeixas','LINEAR_COLOR');v=a.node(u.MaterialExpressionVertexColor)
    tint=a.custom('return lerp(CA,CB,V.g)*min(1.8,V.r*1.6*1.45)*lerp(T,.75,Fine);',dict(CA=(a.vector('CorA',(.05,.03,.02,1)),'RGB'),CB=(a.vector('CorB',(.05,.03,.02,1)),'RGB'),V=(v,''),T=(t,'R'),Fine=(a.scalar('Fino'),'')))
    a.out(tint,'',MP.MP_BASE_COLOR)
    m=a.custom('return lerp(T,1,Fine);',dict(T=(t,'G'),Fine=(a.scalar('Fino'),'')),'CMOT_FLOAT1');a.out(m,'',MP.MP_OPACITY_MASK)
    a.out(a.scalar('Rugosidade',.5),'',MP.MP_ROUGHNESS);a.out(a.scalar('Especular',.08),'',MP.MP_SPECULAR)
    return a.done()
def plain():
    a=Mat('M_Olhos');a.out(a.tex('Iris','T_Olho_1','COLOR'),'RGB',MP.MP_BASE_COLOR);a.out(a.scalar('Rugosidade',.12),'',MP.MP_ROUGHNESS);a.out(a.scalar('Especular',.4),'',MP.MP_SPECULAR);a.done()
    a=Mat('M_Dentes');a.out(a.tex('Dentes','T_Dentes','COLOR'),'RGB',MP.MP_BASE_COLOR);a.out(a.scalar('Rugosidade',.35),'',MP.MP_ROUGHNESS);a.done()
    for n,brow in(('M_Sobrancelhas',True),('M_Pestanas',False)):
        a=Mat(n,two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED,dither_opacity_mask=True);v=a.node(u.MaterialExpressionVertexColor)
        c=a.custom('return C*V.rgb;',dict(C=(a.vector('Cor',(.014,.018,.016,1) if brow else (.06,.05,.045,1)),'RGB'),V=(v,'')));a.out(c,'',MP.MP_BASE_COLOR)
        if brow:m=a.custom('return saturate(V*Forca);',dict(V=(v,'A'),Forca=(a.scalar('Forca',2.2),'')),'CMOT_FLOAT1')
        else:
            uv=a.node(u.MaterialExpressionTextureCoordinate);m=a.custom('float t=1-UV.y;return (1-.59*smoothstep(.52,1,t))*(1-.46*smoothstep(.26,.5,abs(UV.x-.5)));',dict(UV=(uv,'')),'CMOT_FLOAT1')
        a.out(m,'',MP.MP_OPACITY_MASK);a.out(a.scalar('Rugosidade',.6),'',MP.MP_ROUGHNESS);a.out(a.scalar('Especular',.2),'',MP.MP_SPECULAR);a.done()
def mesh(fbx):
    sk=LIB.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin');ph=LIB.load_asset('/Game/Characters/Mannequins/Rigs/PA_Mannequin')
    o=u.FbxImportUI()
    for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,import_as_skeletal=True,import_mesh=True,import_materials=False,import_textures=False,import_animations=False,create_physics_asset=False,skeleton=sk).items():o.set_editor_property(k,v)
    d=o.get_editor_property('skeletal_mesh_import_data')
    for k,v in dict(normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,update_skeleton_reference_pose=False,use_t0_as_ref_pose=False,import_morph_targets=True,vertex_color_import_option=u.VertexColorImportOption.REPLACE).items():d.set_editor_property(k,v)
    t=u.AssetImportTask();t.filename=str(fbx);t.destination_path=DEST;t.options=o;m=run(t)
    names={'Pele':'M_Pele','Olhos':'M_Olhos','Sobrancelhas':'M_Sobrancelhas','Pestanas':'M_Pestanas','Dentes':'M_Dentes','Cabelo':'M_Cabelo'}
    slots=list(m.get_editor_property('materials'))
    for i,s in enumerate(slots):
        s.set_editor_property('material_interface',LIB.load_asset(DEST+'/Materiais/'+names[str(s.material_slot_name)]));slots[i]=s
    m.set_editor_property('materials',slots);m.set_editor_property('physics_asset',ph)
    assert m.get_editor_property('skeleton')==sk
    b=m.get_bounds();u.log(f"RUA_MESH {m.get_name()} z={b.box_extent.z:.1f} morphs={len(m.get_editor_property('morph_targets'))} slots={[str(s.material_slot_name) for s in slots]}")
    assert LIB.save_loaded_asset(m,False)
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
if ONLY in('','tex'):
    for p in sorted((SRC/'out').glob('*.png')):texture(p)
if ONLY in('','mat','tex'):skin();skin(True);hair();plain()
if ONLY in('','mesh'):
    for p in sorted((SRC/'fbx').glob(os.environ.get('SHADYPORT_RUA_FBX','*.fbx'))):mesh(p)
u.log('RUA_IMPORT_OK')
