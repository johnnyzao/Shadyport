"""Imports the city arrival with the Unreal Python commandlet.

UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<this file> -AllowCommandletRendering -unattended"""
from pathlib import Path

import unreal as ue

ORIGIN = Path(__file__).resolve().parents[2] / "Assets/Interface/Arrival"
TARGET = "/Game/Shadyport/Art/Arrival"
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
MAT = ue.MaterialEditingLibrary
P = ue.MaterialProperty
# sRGB colour, roughness, metal, emission
COLORS = {
    "branco": ("E9EDF0", .42, 0, 0), "cinza_claro": ("B4BEC6", .45, 0, 0), "cinza": ("5B6975", .5, .1, 0),
    "cobalto": ("17386B", .42, 0, 0), "ciano": ("4AD8E8", .5, 0, .25), "metal": ("A9B2BA", .28, .85, 0),
    "preto": ("11161C", .5, 0, 0), "borracha": ("15171A", .85, 0, 0), "vidro_escuro": ("0B1826", .08, .2, 0),
    "farol": ("FFF3D6", .5, 0, 40), "relva": ("5F6B3A", .95, 0, 0), "mar": ("1C5A78", .12, 0, 0),
    "betao": ("A09C93", .9, 0, 0), "asfalto": ("3B3E43", .88, 0, 0), "tinta": ("E8E6DD", .7, 0, 0),
    "luz_quente": ("FFC774", .5, 0, 12), "vidro_terminal": ("2A5C78", .08, .3, .25), "colina": ("4B6272", .95, 0, 0),
    "cidade_a": ("B9B4AE", .8, 0, 0), "cidade_b": ("8FA0AE", .7, 0, 0), "cidade_c": ("C7A98E", .8, 0, 0),
    "janela": ("FFD58A", .4, 0, 1.2), "chao": ("B9C0C4", .16, 0, 0), "junta": ("6F7A82", .7, 0, 0),
    "alcatifa": ("22426F", .95, 0, 0), "parede": ("D5DBDE", .8, 0, 0), "teto": ("8E9BA5", .9, 0, 0),
    "parede_escura": ("1B2B40", .7, 0, 0), "luz_fria": ("EAF6FF", .5, 0, 5), "luz_ciano": ("4AD8E8", .5, 0, 6),
    "ceu_janela": ("FFC48C", .9, 0, 1.1), "madeira": ("A87C53", .42, 0, 0), "madeira_escura": ("4A2C1A", .3, 0, 0),
    "capa": ("12305E", .55, 0, 0), "papel": ("EFE9DA", .85, 0, 0), "ouro": ("D9AE4E", .32, .8, 0),
    "tinta_carimbo": ("8C1F2E", .6, 0, 0), "fundo_foto": ("B9D5E2", .9, 0, 0), "softbox": ("FFFFFF", .5, 0, 7),
    "passeio": ("C4B9A8", .85, 0, 0), "tronco": ("7B6249", .9, 0, 0), "folhagem": ("41703F", .65, 0, .04),
}

# Material slot stored in the pieces -> name of the instance
NAMES = {
    "alcatifa": "carpet", "asfalto": "asphalt", "betao": "concrete", "borracha": "rubber",
    "branco": "white", "capa": "cover", "ceu_janela": "window_sky", "chao": "floor",
    "ciano": "cyan", "cidade_a": "city_a", "cidade_b": "city_b", "cidade_c": "city_c",
    "cinza": "grey", "cinza_claro": "grey_light", "cobalto": "cobalt", "colina": "hill",
    "farol": "lighthouse", "folhagem": "foliage", "fundo_foto": "photo_back", "janela": "window",
    "junta": "joint", "luz_ciano": "light_cyan", "luz_fria": "light_cool", "luz_quente": "light_warm",
    "madeira": "wood", "madeira_escura": "wood_dark", "mar": "sea", "metal": "metal",
    "ouro": "gold", "papel": "paper", "parede": "wall", "parede_escura": "wall_dark",
    "passeio": "sidewalk", "preto": "black", "relva": "grass", "softbox": "softbox",
    "teto": "ceiling", "tinta": "ink", "tinta_carimbo": "stamp_ink", "tronco": "trunk",
    "vidro_escuro": "glass_dark", "vidro_terminal": "glass_terminal",
}


def store(a):
    if not ASSETS.save_loaded_asset(a, only_if_is_dirty=False):
        raise RuntimeError(a.get_path_name())


def linear(color):
    c = [int(color[j:j + 2], 16) / 255 for j in (0, 2, 4)]
    return ue.LinearColor(*(v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4 for v in c), 1)


def material(name, blend=None, sides=False, light=True):
    c = f"{TARGET}/{name}"
    if ASSETS.does_asset_exist(c):
        m = ASSETS.load_asset(c)
        MAT.delete_all_material_expressions(m)
    else:
        m = TOOLS.create_asset(name, TARGET, ue.Material, ue.MaterialFactoryNew())
    m.set_editor_property("two_sided", sides)
    if blend:
        m.set_editor_property("blend_mode", blend)
    if not light:
        m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    return m


def no(m, category, y, **k):
    e = MAT.create_material_expression(m, category, -500, y)
    for n, v in k.items():
        e.set_editor_property(n, v)
    return e


def scale(m, name, value, y, goal=None):
    e = no(m, ue.MaterialExpressionScalarParameter, y, parameter_name=name, default_value=value)
    if goal is not None:
        MAT.connect_material_property(e, "", goal)
    return e


def times(m, a, sa, b, y):
    e = MAT.create_material_expression(m, ue.MaterialExpressionMultiply, -250, y)
    MAT.connect_material_expressions(a, sa, e, "A")
    MAT.connect_material_expressions(b, "", e, "B")
    return e


def close(m):
    MAT.recompile_material(m)
    store(m)
    return m


def shared(m, color, exit):
    MAT.connect_material_property(color, exit, P.MP_BASE_COLOR)
    scale(m, "Rugosidade", .6, 200, P.MP_ROUGHNESS)
    scale(m, "Metal", 0, 300, P.MP_METALLIC)
    scale(m, "Brilho", .4, 400, P.MP_SPECULAR)
    MAT.connect_material_property(times(m, color, exit, scale(m, "Emissao", 0, 500), 500), "", P.MP_EMISSIVE_COLOR)


ue.log("ARRIVAL inicio")
plain = material("M_Arrival", sides=True)
shared(plain, no(plain, ue.MaterialExpressionVectorParameter, 0, parameter_name="Cor"), "")
close(plain)
page = material("M_ArrivalPage", sides=True)
shared(page, no(page, ue.MaterialExpressionTextureSampleParameter2D, 0, parameter_name="Textura",
                 texture=ASSETS.load_asset("/Engine/EngineResources/WhiteSquareTexture")), "RGB")
close(page)
glass = material("M_ArrivalGlass", ue.BlendMode.BLEND_TRANSLUCENT, True)
MAT.connect_material_property(no(glass, ue.MaterialExpressionConstant3Vector, 0, constant=ue.LinearColor(.25, .55, .68, 1)), "", P.MP_BASE_COLOR)
scale(glass, "Opacidade", .12, 200, P.MP_OPACITY)
scale(glass, "Rugosidade", .05, 300, P.MP_ROUGHNESS)
close(glass)
smoke = material("M_ArrivalSmoke", ue.BlendMode.BLEND_TRANSLUCENT, True, False)
color = no(smoke, ue.MaterialExpressionVectorParameter, 0, parameter_name="Cor", default_value=ue.LinearColor(.8, .8, .82, 1))
MAT.connect_material_property(color, "", P.MP_EMISSIVE_COLOR)
source_code = no(smoke, ue.MaterialExpressionCustom, 200, output_type=ue.CustomMaterialOutputType.CMOT_FLOAT1,
            code="float D=length(UV-0.5)*2; return pow(saturate(1-D),1.6);")
entry = ue.CustomInput()
entry.set_editor_property("input_name", "UV")
source_code.set_editor_property("inputs", [entry])
MAT.connect_material_expressions(no(smoke, ue.MaterialExpressionTextureCoordinate, 300), "", source_code, "UV")
MAT.connect_material_property(times(smoke, source_code, "", scale(smoke, "Alfa", 0, 400), 300), "", P.MP_OPACITY)
close(smoke)

instances = {"vidro": glass, "pagina": page, "cartao": page}
for n, (c, r, m, e) in COLORS.items():
    name = f"MI_{NAMES.get(n, n)}"
    path = f"{TARGET}/{name}"
    i = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset(
        name, TARGET, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    MAT.set_material_instance_parent(i, plain)
    MAT.set_material_instance_vector_parameter_value(i, "Cor", linear(c))
    for k, v in {"Rugosidade": r, "Metal": m, "Emissao": e}.items():
        MAT.set_material_instance_scalar_parameter_value(i, k, v)
    MAT.update_material_instance(i)
    store(i)
    instances[n] = i

for name, side in (("RT_Passport", (2048, 1408)), ("RT_Ticket", (1370, 864)), ("RT_Portrait", (512, 640))):
    c = f"{TARGET}/{name}"
    t = ASSETS.load_asset(c) if ASSETS.does_asset_exist(c) else TOOLS.create_asset(name, TARGET, ue.TextureRenderTarget2D, ue.TextureRenderTargetFactoryNew())
    t.set_editor_property("size_x", side[0])
    t.set_editor_property("size_y", side[1])
    t.set_editor_property("render_target_format", ue.TextureRenderTargetFormat.RTF_RGBA8_SRGB if name != "RT_Portrait" else ue.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
    t.set_editor_property("auto_generate_mips", name != "RT_Portrait")
    store(t)

op = ue.FbxImportUI()
for k, v in dict(automated_import_should_detect_type=False, mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH, import_materials=False,
                 import_textures=False, import_as_skeletal=False, import_animations=False).items():
    op.set_editor_property(k, v)
d = op.get_editor_property("static_mesh_import_data")
for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False,
                 normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
    d.set_editor_property(k, v)
for f in sorted(ORIGIN.glob("SM_*.fbx")):
    t = ue.AssetImportTask()
    for k, v in dict(filename=str(f), destination_path=TARGET, destination_name=f.stem, automated=True, replace_existing=True,
                     replace_existing_settings=True, save=False, options=op).items():
        t.set_editor_property(k, v)
    TOOLS.import_asset_tasks([t])
    mesh = ASSETS.load_asset(f"{TARGET}/{f.stem}")
    if not mesh:
        raise RuntimeError(f.stem)
    for i, s in enumerate(mesh.get_editor_property("static_materials")):
        mesh.set_material(i, instances[str(s.get_editor_property("material_slot_name"))])
    store(mesh)
    b = mesh.get_bounding_box()
    ue.log(f"ARRIVAL {f.stem} min={b.min.x:.1f},{b.min.y:.1f},{b.min.z:.1f} max={b.max.x:.1f},{b.max.y:.1f},{b.max.z:.1f}")
ue.log("ARRIVAL OK")
