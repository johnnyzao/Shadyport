"""Materials shared by the street pieces and the smoke, without texture maps."""
from foz_parts import catalog

COLOR = """
float3 rgb = float3(floor(UV.x/32.),fmod(UV.x,32.),fmod(UV.y,32.))/31.;
return rgb*rgb;
"""
LIGHT = """
float tipo = floor(UV.y / 32.);
float3 frio = float3(.60,.84,1.0);
float3 lume = float3(1.,.51,.145);
float fase = sin(Clock*.19+Variante*32.);
float aceso = lerp(smoothstep(-.49,-.46,fase),1.,step(.44,Variante));
float3 janela = lerp(float3(1.,.73,.34),lume,step(1.5,tipo));
return tipo>=3. ? (tipo==5. ? frio : lume)*tipo*1.7 : janela*aceso*tipo*1.08;
"""
SMOKE = """
float id = floor(UV.x*.25);
float j = floor(UV.y/32.);
float3 localP = float3(UV.x-id*4.-1., fmod(UV.y,32.)/12.-1., j*.5-1.);
float t = frac(Clock*(.155+.046*Variante) + Variante + id*.25);
float sizeFactor = (.36+.6*t)*smoothstep(0.,.115,t)*(1.-smoothstep(.72,1.,t));
float3 drift = float3(t*t*2.7+.23*t*sin(Clock*1.79+id),.65*t*t,.14+t*5.58);
float3 rest = float3(1.85,.55,5.25)*id/3.+float3(0.,0.,.56);
return 100.*(drift-rest+(sizeFactor-1.)*localP);
"""


def material(ue, name, smoke):
    path="/Game/Shadyport/Art/Foz"
    assets=ue.EditorAssetLibrary
    edit=ue.MaterialEditingLibrary
    if assets.does_asset_exist(path+"/"+name):
        mat=assets.load_asset(path+"/"+name)
        edit.delete_all_material_expressions(mat)
    else:
        mat=ue.AssetToolsHelpers.get_asset_tools().create_asset(
            name,path,ue.Material,ue.MaterialFactoryNew())
    def node(cls,x,y):
        return edit.create_material_expression(mat,cls,x,y)
    sources=[("UV",node(ue.MaterialExpressionTextureCoordinate,-1000,-220)),
             ("Clock",node(ue.MaterialExpressionTime,-1000,0)),
             ("Variante",node(ue.MaterialExpressionPerInstanceRandom,-1000,210))]
    def output(code,prop,n,y):
        expr=node(ue.MaterialExpressionCustom,-590,y)
        args=[]
        for label,_ in sources[:n]:
            arg=ue.CustomInput()
            arg.set_editor_property("input_name",label)
            args.append(arg)
        expr.set_editor_property("inputs",args)
        expr.set_editor_property("output_type",ue.CustomMaterialOutputType.CMOT_FLOAT3)
        expr.set_editor_property("code",code)
        for label,source in sources[:n]:
            assert edit.connect_material_expressions(source,"",expr,label)
        assert edit.connect_material_property(expr,"",prop)
    p=ue.MaterialProperty
    output("return float3(.83,.79,.69);" if smoke else COLOR,p.MP_BASE_COLOR,1,-240)
    output(SMOKE if smoke else LIGHT,p.MP_WORLD_POSITION_OFFSET if smoke else p.MP_EMISSIVE_COLOR,3,100)
    rough=node(ue.MaterialExpressionConstant,-320,460)
    rough.set_editor_property("r",.87)
    assert edit.connect_material_property(rough,"",p.MP_ROUGHNESS)
    edit.set_material_usage(mat,ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    edit.recompile_material(mat)
    if not assets.save_loaded_asset(mat,only_if_is_dirty=False):
        raise RuntimeError(name)
    return mat


def build(ue,surface):
    mate=material(ue,"M_Street",False)
    smoke=material(ue,"M_Fumo",True)
    kits={}
    for name,m in catalog().items():
        mat=smoke if name=="Smoke" else mate
        kits[name]=(surface(name,m.vertices,m.uv,mat,"SM_Street_"),mat)
    return kits

