"""UnrealEditor-Cmd -run=pythonscript: M_BrokenGlass in /Game/Shadyport/Environments/Interiors, for the panes of ShadyportGlass.cpp.

The fall of every shard runs in the vertex shader, from numbers in the UV channels: 0 way from the centre of the shard,
1 speed to the left and up, 2 speed inwards and the second it lands, 3 and 4 spin and kind (0 shard, 1 splinter, 2 tooth),
5 distance to the edge and to the blow. Two parameters: the time of the break (BrokeAt) and the radius of the crack (Crack).
"""
import unreal as ue

NAME, FOLDER = 'M_BrokenGlass', '/Game/Shadyport/Environments/Interiors'
TOOLS, LIB, EDIT, MP = ue.AssetToolsHelpers.get_asset_tools(), ue.EditorAssetLibrary, ue.MaterialEditingLibrary, ue.MaterialProperty

FALL = r'''
struct FHelp
{
    float3 Turn(float3 V,float3 A,float W) { float S,C; sincos(W,S,C); return V*C+cross(A,V)*S+A*dot(A,V)*(1.-C); }
} Help;
float Land=Inward.y, Kind=SpinB.y, U;
float3 Off=float3(Shape,0), Way=0, Spin=float3(SpinA,SpinB.x);
if (Kind<1.5)
{
    U=min(max(0.,T-Edge.y*.0011),Land);
    float Lies=Kind<.5 ? smoothstep(.55,1.,U/Land) : 0.;
    Off=Help.Turn(Off,normalize(Spin+1e-4),length(Spin)*U*(1.-Lies)*1.7);
    Off=Help.Turn(Off,float3(1,0,0),1.5708*Lies);
    Off*=Kind<.5 ? 1.-smoothstep(1.7,2.3,T) : step(1e-4,T)*(1.-smoothstep(.35,.7,T));
    Way=float3(Speed.x*U,Speed.y*U-490.*U*U,Inward.x*U);
}
else Off*=step(1e-4,T);
float3 Move=Way+Off-float3(Shape,0);
return float3(-Move.z,Move.x,Move.y);
'''
LOOK = r'''
float Broken=step(1e-4,T), Line=1.-smoothstep(0.,max(fwidth(Edge.x)*1.6,.035),Edge.x);
float Show=max(Broken,1.-smoothstep(Crack*.72,Crack+.01,Edge.y));
Line*=Show;
float3 N=normalize(cross(ddx(Place),ddy(Place))+1e-6), V=normalize(View);
float Rim=pow(1.-abs(dot(N,V)),3.), Shine=pow(saturate(dot(reflect(-V,N),normalize(float3(-.55,.35,.75)))),24.)*Broken;
float White=Crack>0. ? (1.-smoothstep(1.,9.,Edge.y))*Show*(1.-Broken)*.45 : 0.;
float3 Colour=lerp(float3(.55,.68,.7),float3(.95,1,.99),saturate(Line+Shine+Rim*.5+White));
return float4(Colour,min(.95,.12+.3*Rim+.62*Line+.7*Shine+White));
'''


def node(kind, y, **values):
    n = EDIT.create_material_expression(mat, kind, -1200, y)
    for k, x in values.items(): n.set_editor_property(k, x)
    return n


def custom(code, kind, inputs, y):
    n = EDIT.create_material_expression(mat, ue.MaterialExpressionCustom, -500, y)
    n.set_editor_property('code', code)
    n.set_editor_property('output_type', kind)
    pins = []
    for name in inputs:
        pin = ue.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    n.set_editor_property('inputs', pins)
    for name, source in inputs.items(): assert EDIT.connect_material_expressions(source, '', n, name), name
    return n


path = f'{FOLDER}/{NAME}'
mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(NAME, FOLDER, ue.Material, ue.MaterialFactoryNew())
EDIT.delete_all_material_expressions(mat)
mat.set_editor_property('blend_mode', ue.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('two_sided', True)
uv = [node(ue.MaterialExpressionTextureCoordinate, 120 * i, coordinate_index=i) for i in range(6)]
since = node(ue.MaterialExpressionSubtract, 780)
broke = node(ue.MaterialExpressionScalarParameter, 900, parameter_name='BrokeAt', default_value=1e6)
assert EDIT.connect_material_expressions(node(ue.MaterialExpressionTime, 780), '', since, 'A')
assert EDIT.connect_material_expressions(broke, '', since, 'B')
crack = node(ue.MaterialExpressionScalarParameter, 1020, parameter_name='Crack', default_value=0.)
F3, F4 = ue.CustomMaterialOutputType.CMOT_FLOAT3, ue.CustomMaterialOutputType.CMOT_FLOAT4
fall = custom(FALL, F3, dict(Shape=uv[0], Speed=uv[1], Inward=uv[2], SpinA=uv[3], SpinB=uv[4], Edge=uv[5], T=since), 0)
world = EDIT.create_material_expression(mat, ue.MaterialExpressionTransform, -200, 0)
world.set_editor_property('transform_source_type', ue.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
world.set_editor_property('transform_type', ue.MaterialVectorCoordTransform.TRANSFORM_WORLD)
assert EDIT.connect_material_expressions(fall, '', world, '')
assert EDIT.connect_material_property(world, '', MP.MP_WORLD_POSITION_OFFSET)
look = custom(LOOK, F4, dict(Edge=uv[5], T=since, Crack=crack, Place=node(ue.MaterialExpressionWorldPosition, 1140), View=node(ue.MaterialExpressionCameraVectorWS, 1260)), 400)
for y, (pins, prop) in enumerate((('rgb', MP.MP_BASE_COLOR), ('a', MP.MP_OPACITY))):
    mask = EDIT.create_material_expression(mat, ue.MaterialExpressionComponentMask, -200, 400 + 120 * y)
    for c in 'rgba': mask.set_editor_property(c, c in pins)
    assert EDIT.connect_material_expressions(look, '', mask, '')
    assert EDIT.connect_material_property(mask, '', prop)
assert EDIT.connect_material_property(node(ue.MaterialExpressionConstant, 1380, r=.08), '', MP.MP_ROUGHNESS)
EDIT.recompile_material(mat)
assert LIB.save_loaded_asset(mat, only_if_is_dirty=False)
stats = EDIT.get_statistics(mat)
ue.log(f'GLASS vertex {stats.num_vertex_shader_instructions} pixel {stats.num_pixel_shader_instructions} samplers {stats.num_samplers}')
ue.log('GLASS PASS')
