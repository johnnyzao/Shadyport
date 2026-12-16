"""Water falling along a ribbon. UVs are distances in metres, not a texture lookup."""
SHADER = """
float x = UV.x;
float y = UV.y;
float streak = sin(5.2*x + 0.6*sin(1.7*y - Clock*5.0));
float phase = y*1.65 - Clock*8.5 + 2.3*sin(x*3.1) + 1.8*streak;
float glint = smoothstep(0.64, 0.96, sin(phase)) * smoothstep(0.1,0.9,streak);
float white = smoothstep(0.35, 0.49, abs(frac(x * 0.0714)-0.5));
float foam = saturate(0.20*white + glint*.52 + .23*smoothstep(.35,1.0,cos(1.8*x)));
return lerp(float3(0.044,0.53,0.67), float3(0.87,1.0,1.0), foam);
"""


def cascata(ue):
    assets = ue.EditorAssetLibrary
    folder = "/Game/Shadyport/Art/Foz"
    path = folder+"/M_Queda"
    if assets.does_asset_exist(path):
        material = assets.load_asset(path)
    else:
        material = ue.AssetToolsHelpers.get_asset_tools().create_asset(
            "M_Queda",folder,ue.Material,ue.MaterialFactoryNew())
    edit = ue.MaterialEditingLibrary
    edit.delete_all_material_expressions(material)
    def expr(cls,x,y):
        return edit.create_material_expression(material,cls,x,y)
    uv = expr(ue.MaterialExpressionTextureCoordinate,-780,-120)
    clock = expr(ue.MaterialExpressionTime,-780,130)
    flow = expr(ue.MaterialExpressionCustom,-510,-60)
    inputs=[]
    for label in ("UV","Clock"):
        arg=ue.CustomInput()
        arg.set_editor_property("input_name",label)
        inputs.append(arg)
    flow.set_editor_property("inputs",inputs)
    flow.set_editor_property("output_type",ue.CustomMaterialOutputType.CMOT_FLOAT3)
    flow.set_editor_property("code",SHADER)
    assert edit.connect_material_expressions(uv,"",flow,"UV")
    assert edit.connect_material_expressions(clock,"",flow,"Clock")
    assert edit.connect_material_property(flow,"",ue.MaterialProperty.MP_BASE_COLOR)
    bounce = expr(ue.MaterialExpressionMultiply,-230,160)
    bounce.set_editor_property("const_b",.33)
    assert edit.connect_material_expressions(flow,"",bounce,"A")
    assert edit.connect_material_property(bounce,"",ue.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.set_material_usage(material,ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    edit.recompile_material(material)
    if not assets.save_loaded_asset(material,only_if_is_dirty=False):
        raise RuntimeError("Waterfall material was not saved")
    return material

