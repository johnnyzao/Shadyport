# Creates the Booking intro assets that write the name on the plate: the film texture (MT_Booking), the name texture (RT_BookingName)
# and the M_BookingFilm interface material. Booking.mp4 has the film on top (1280x720) and, below, the plate
# coordinate pass rendered in Blender (six 426x240 panels, see the HLSL code). The material reads the pass,
# fetches the name's letter at those coordinates and paints it over the plate with the film's own light.
# Usage: UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<this file> -unattended -NullRHI
import unreal
D = '/Game/Shadyport/Movies'
at = unreal.AssetToolsHelpers.get_asset_tools(); lib = unreal.EditorAssetLibrary
def make(name, cls, factory):
    path = f'{D}/{name}'
    if lib.does_asset_exist(path): return lib.load_asset(path)
    return at.create_asset(name, D, cls, factory)
mt = make('MT_Booking', unreal.MediaTexture, unreal.MediaTextureFactoryNew())
mt.set_editor_property('new_style_output', True)
mt.set_editor_property('auto_clear', True); mt.set_editor_property('clear_color', unreal.LinearColor(0, 0, 0, 1))
rt = make('RT_BookingName', unreal.TextureRenderTarget2D, unreal.TextureRenderTargetFactoryNew())
rt.set_editor_property('size_x', 1080); rt.set_editor_property('size_y', 237)
rt.set_editor_property('render_target_format', unreal.TextureRenderTargetFormat.RTF_RGBA8)
rt.set_editor_property('clear_color', unreal.LinearColor(0, 0, 0, 1))
path = f'{D}/M_BookingFilm'
if lib.does_asset_exist(path): lib.delete_asset(path)
m = at.create_asset('M_BookingFilm', D, unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property('material_domain', unreal.MaterialDomain.MD_UI)
m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE)
ML = unreal.MaterialEditingLibrary
film = ML.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -900, -200)
film.set_editor_property('parameter_name', 'Film'); film.set_editor_property('texture', mt)
film.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
name = ML.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -900, 0)
name.set_editor_property('parameter_name', 'Name'); name.set_editor_property('texture', rt)
name.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
uv = ML.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 200)
dec = ML.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 300)
dec.set_editor_property('parameter_name', 'Decoded'); dec.set_editor_property('default_value', 2.0)   # 2 = automatic
ink = ML.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 400)
ink.set_editor_property('parameter_name', 'Ink'); ink.set_editor_property('default_value', 1.0)
cu = ML.create_material_expression(m, unreal.MaterialExpressionCustom, -400, 0)
cu.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
cu.set_editor_property('description', 'BookingPlate')
ins = []
for n in ('Film', 'Name', 'UV', 'Decoded', 'Ink'):
    i = unreal.CustomInput(); i.set_editor_property('input_name', n); ins.append(i)
cu.set_editor_property('inputs', ins)
cu.set_editor_property('code', r'''
// Booking.mp4 is 1280x1200: the film in the top 720 rows, then 2x3 panels of 426x240 premultiplied by the board's
// coverage: [coarse u | v | coverage] / [wave 1 | wave 2 | 50% grey]. The waves are triangles, 8 periods across the box,
// a quarter period apart: one of them is always in its straight part, and coarse u only has to pick the period.
float2 P = UV;
const float FilmV = 720.0 / 1200.0, PW = 426.0 / 1280.0, PH = 240.0 / 1200.0;
float2 FU = float2(P.x, min(P.y, 0.9985) * FilmV);
float3 F = Texture2DSample(Film, FilmSampler, FU).rgb;
float2 T = float2(clamp(P.x, 0.002, 0.998) * PW, FilmV + clamp(P.y, 0.004, 0.996) * PH);
float U0 = Texture2DSample(Film, FilmSampler, T).r;
float V0 = Texture2DSample(Film, FilmSampler, T + float2(PW, 0)).r;
float C0 = Texture2DSample(Film, FilmSampler, T + float2(2 * PW, 0)).r;
float W1 = Texture2DSample(Film, FilmSampler, T + float2(0, PH)).r;
float W2 = Texture2DSample(Film, FilmSampler, T + float2(PW, PH)).r;
// The grey panel tells whether the player already decoded the video from sRGB (0.21) or not (0.5).
float Grey = Texture2DSample(Film, FilmSampler, float2(2.5 * PW, FilmV + 1.5 * PH)).r;
if (Decoded > 1.5) Decoded = Grey < 0.35 ? 1 : 0;
float3 Fs = F;
if (Decoded > 0.5)
{
    U0 = pow(saturate(U0), 1.0 / 2.2); V0 = pow(saturate(V0), 1.0 / 2.2); C0 = pow(saturate(C0), 1.0 / 2.2);
    W1 = pow(saturate(W1), 1.0 / 2.2); W2 = pow(saturate(W2), 1.0 / 2.2); Fs = pow(saturate(F), 1.0 / 2.2);
}
float Cc = max(C0, 0.001);
float Cu = saturate((U0 / Cc - 0.1) / 0.8), Bv = saturate((V0 / Cc - 0.1) / 0.8);
float F1 = saturate((W1 / Cc - 0.1) / 0.8), F2 = saturate((W2 / Cc - 0.1) / 0.8);
float A1 = F2 > 0.5 ? F1 * 0.5 : 1 - F1 * 0.5;
float A2 = frac((F1 < 0.5 ? F2 * 0.5 : 1 - F2 * 0.5) - 0.25 + 1);
float Ph = abs(F1 - 0.5) < abs(F2 - 0.5) ? A1 : A2;
float Bu = (round(Cu * 8 - Ph) + Ph) / 8;
float2 Tx = float2(saturate(Bu), Bv);
// Board seen edge-on: the letters squeeze to a smear, so they fade out as the footprint gets anisotropic.
float2 Jx = ddx(Tx) * float2(1080, 237), Jy = ddy(Tx) * float2(1080, 237);
float Tr = dot(Jx, Jx) + dot(Jy, Jy), De = abs(Jx.x * Jy.y - Jx.y * Jy.x);
float Q = sqrt(max(Tr * Tr - 4 * De * De, 0));
float Aniso = sqrt((Tr + Q) * 0.5) / sqrt(max((Tr - Q) * 0.5, 1e-6));
float Cover = saturate((C0 - 0.4) / 0.45) * saturate((4.5 - Aniso) * 0.5) * Ink;
// Four taps a quarter pixel apart, so small or blurred boards do not shimmer.
float2 Ox = ddx(Tx) * 0.25, Oy = ddy(Tx) * 0.25;
float Letter = 0.25 * (Texture2DSample(Name, NameSampler, Tx + Ox + Oy).r + Texture2DSample(Name, NameSampler, Tx - Ox + Oy).r
                     + Texture2DSample(Name, NameSampler, Tx + Ox - Oy).r + Texture2DSample(Name, NameSampler, Tx - Ox - Oy).r);
float A = Letter * Cover;
float3 O = Fs;
if (A > 0.001)
{
    // Cream paint lit like the board under it: the film's light, smoothed over the board's ribs.
    float L = 0;
    for (int X = -1; X <= 1; X++)
        for (int Y = -2; Y <= 2; Y++)
        {
            float3 S = Texture2DSample(Film, FilmSampler, FU + float2(X * 3.0 / 1280.0, Y * 3.0 / 1200.0)).rgb;
            if (Decoded > 0.5) S = pow(saturate(S), 1.0 / 2.2);
            L += dot(S, float3(0.2126, 0.7152, 0.0722));
        }
    L /= 15.0;
    float3 Paint = min(float3(0.93, 0.91, 0.85) * pow(L / 0.27, 0.9), 0.96);
    O = lerp(Fs, Paint, A);
}
if (Decoded > 0.5) O = pow(O, 2.2);
return O;
''')


ML.connect_material_expressions(film, '', cu, 'Film')
ML.connect_material_expressions(name, '', cu, 'Name')
ML.connect_material_expressions(uv, '', cu, 'UV')
ML.connect_material_expressions(dec, '', cu, 'Decoded')
ML.connect_material_expressions(ink, '', cu, 'Ink')
ML.connect_material_property(cu, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
ML.recompile_material(m)
for a in (mt, rt, m): lib.save_loaded_asset(a, False)
print('FICHA_ASSETS_OK')
