"""Importa a entrada Drum com o commandlet Python do Unreal."""
from pathlib import Path

import unreal as ue

ORIGIN = Path(__file__).resolve().parents[1] / "Assets/Interface/Menu"
TARGET = "/Game/Shadyport/Art/Menu/Drum"
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
MAT = ue.MaterialEditingLibrary
# sRGB colour, roughness, metal, emission
COLORS = {
    "sal": ("FFFFFF", .6, 0, .3), "sol": ("FFC01A", .5, 0, .2), "ouro": ("F2AE12", .38, .2, .04),
    "aco": ("3A4A5E", .45, .3, 0), "latao": ("E0A23C", .32, .45, .02), "cobre": ("C4673A", .36, .4, 0),
    "preto": ("0A1019", .8, 0, 0), "parede": ("13243A", .95, 0, 0), "fogo": ("FFE9A0", .5, 0, 14),
}
TEXTURES = {"cara": ("T_Coin", .6, .12), "nota": ("T_Note", .8, .06)}

# Material slot stored in the pieces -> name of the instance
NAMES = {"sal": "salt", "sol": "sun", "ouro": "gold", "aco": "steel", "latao": "brass", "cobre": "copper", "preto": "black", "parede": "wall", "fogo": "fire", "cara": "face", "nota": "note"}


def store(asset):
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Did not save {asset.get_path_name()}")


def bring(file, name, options=None):
    task = ue.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path=TARGET, destination_name=name, automated=True,
                     replace_existing=True, replace_existing_settings=True, save=False).items():
        task.set_editor_property(k, v)
    if options:
        task.set_editor_property("options", options)
    TOOLS.import_asset_tasks([task])
    asset = ASSETS.load_asset(f"{TARGET}/{name}")
    if not asset:
        raise RuntimeError(f"Did not import {file}")
    return asset


def texture(file, name, ui=False):
    t = bring(file, name)
    t.set_editor_property("srgb", True)
    t.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    if ui:
        t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_EDITOR_ICON)
        t.set_editor_property("filter", ue.TextureFilter.TF_TRILINEAR)
    t.set_editor_property("never_stream", True)
    store(t)
    return t


def base(name, with_texture):
    path = f"{TARGET}/{name}"
    if ASSETS.does_asset_exist(path):
        m = ASSETS.load_asset(path)
        MAT.delete_all_material_expressions(m)
    else:
        m = TOOLS.create_asset(name, TARGET, ue.Material, ue.MaterialFactoryNew())
    m.set_editor_property("two_sided", with_texture)
    P = ue.MaterialProperty
    if with_texture:
        color = MAT.create_material_expression(m, ue.MaterialExpressionTextureSampleParameter2D, -600, 0)
        color.set_editor_property("parameter_name", "Textura")
        color.set_editor_property("texture", ASSETS.load_asset(f"{TARGET}/T_Note"))
        exit = "RGB"
    else:
        color = MAT.create_material_expression(m, ue.MaterialExpressionVectorParameter, -600, 0)
        color.set_editor_property("parameter_name", "Cor")
        exit = ""
    MAT.connect_material_property(color, exit, P.MP_BASE_COLOR)
    for i, (n, goal) in enumerate((("Rugosidade", P.MP_ROUGHNESS), ("Metal", P.MP_METALLIC), ("Brilho", P.MP_SPECULAR), ("Emissao", None))):
        e = MAT.create_material_expression(m, ue.MaterialExpressionScalarParameter, -600, 250 + i * 120)
        e.set_editor_property("parameter_name", n)
        if goal is not None:
            MAT.connect_material_property(e, "", goal)
        else:
            v = MAT.create_material_expression(m, ue.MaterialExpressionMultiply, -300, 450)
            MAT.connect_material_expressions(color, exit, v, "A")
            MAT.connect_material_expressions(e, "", v, "B")
            MAT.connect_material_property(v, "", P.MP_EMISSIVE_COLOR)
    MAT.recompile_material(m)
    store(m)
    return m


def instance(name, parent, scalars, color=None, tex=None):
    name = NAMES[name]
    path = f"{TARGET}/MI_{name}"
    i = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset(
        f"MI_{name}", TARGET, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    MAT.set_material_instance_parent(i, parent)
    for n, v in scalars.items():
        MAT.set_material_instance_scalar_parameter_value(i, n, v)
    if color:

        MAT.set_material_instance_vector_parameter_value(i, "Cor", linear(color))
    if tex:
        MAT.set_material_instance_texture_parameter_value(i, "Textura", tex)
    MAT.update_material_instance(i)
    store(i)
    return i


def linear(color):
    c = [int(color[j:j + 2], 16) / 255 for j in (0, 2, 4)]
    return ue.LinearColor(*(v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4 for v in c), 1)


def principal():
    textures = {"T_Note": texture(ORIGIN / "Drum/T_Note.png", "T_Note"),
                "T_Coin": texture(ORIGIN / "T_Lookout.png", "T_Coin")}
    texture(ORIGIN / "Drum/T_Shadyport.png", "T_Shadyport", True)
    plain, stamped = base("M_Drum", False), base("M_DrumTexture", True)
    instances = {n: instance(n, plain, {"Rugosidade": r, "Metal": m, "Brilho": .35, "Emissao": e}, color=c) for n, (c, r, m, e) in COLORS.items()}
    instances.update({n: instance(n, stamped, {"Rugosidade": r, "Metal": 0, "Brilho": .06, "Emissao": e}, tex=textures[t])
                for n, (t, r, e) in TEXTURES.items()})

    options = ue.FbxImportUI()
    for k, v in dict(automated_import_should_detect_type=False, mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH,
                     import_materials=False, import_textures=False, import_as_skeletal=False, import_animations=False).items():
        options.set_editor_property(k, v)
    d = options.get_editor_property("static_mesh_import_data")
    for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False,
                     normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        d.set_editor_property(k, v)
    for f in sorted((ORIGIN / "Drum").glob("SM_*.fbx")):
        mesh = bring(f, f.stem, options)
        for i, s in enumerate(mesh.get_editor_property("static_materials")):
            mesh.set_material(i, instances[str(s.get_editor_property("material_slot_name")).split("_")[0]])
        store(mesh)
        b = mesh.get_bounds().box_extent
        ue.log(f"SHADYPORT_DRUM {f.stem} {b.x:.1f} {b.y:.1f} {b.z:.1f} slots={mesh.get_num_sections(0)}")
    ue.log("SHADYPORT_DRUM OK")


principal()
