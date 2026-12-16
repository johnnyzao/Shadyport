"""Importa a entrada Tambor com o commandlet Python do Unreal."""
from pathlib import Path

import unreal as ue

ORIGEM = Path(__file__).resolve().parents[1] / "Assets/Interface/Menu"
DESTINO = "/Game/Shadyport/Art/Menu/Tambor"
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
MAT = ue.MaterialEditingLibrary
# cor sRGB, rugosidade, metal, emissão
CORES = {
    "sal": ("FFFFFF", .6, 0, .3), "sol": ("FFC01A", .5, 0, .2), "ouro": ("F2AE12", .38, .2, .04),
    "aco": ("3A4A5E", .45, .3, 0), "latao": ("E0A23C", .32, .45, .02), "cobre": ("C4673A", .36, .4, 0),
    "preto": ("0A1019", .8, 0, 0), "parede": ("13243A", .95, 0, 0), "fogo": ("FFE9A0", .5, 0, 14),
}
TEXTURAS = {"cara": ("T_Moeda", .6, .12), "nota": ("T_Nota", .8, .06)}


def guardar(asset):
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Não guardou {asset.get_path_name()}")


def importar(ficheiro, nome, opcoes=None):
    tarefa = ue.AssetImportTask()
    for k, v in dict(filename=str(ficheiro), destination_path=DESTINO, destination_name=nome, automated=True,
                     replace_existing=True, replace_existing_settings=True, save=False).items():
        tarefa.set_editor_property(k, v)
    if opcoes:
        tarefa.set_editor_property("options", opcoes)
    TOOLS.import_asset_tasks([tarefa])
    asset = ASSETS.load_asset(f"{DESTINO}/{nome}")
    if not asset:
        raise RuntimeError(f"Não importou {ficheiro}")
    return asset


def textura(ficheiro, nome, ui=False):
    t = importar(ficheiro, nome)
    t.set_editor_property("srgb", True)
    t.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    if ui:
        t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_EDITOR_ICON)
        t.set_editor_property("filter", ue.TextureFilter.TF_TRILINEAR)
    t.set_editor_property("never_stream", True)
    guardar(t)
    return t


def base(nome, com_textura):
    caminho = f"{DESTINO}/{nome}"
    if ASSETS.does_asset_exist(caminho):
        m = ASSETS.load_asset(caminho)
        MAT.delete_all_material_expressions(m)
    else:
        m = TOOLS.create_asset(nome, DESTINO, ue.Material, ue.MaterialFactoryNew())
    m.set_editor_property("two_sided", com_textura)
    P = ue.MaterialProperty
    if com_textura:
        cor = MAT.create_material_expression(m, ue.MaterialExpressionTextureSampleParameter2D, -600, 0)
        cor.set_editor_property("parameter_name", "Textura")
        cor.set_editor_property("texture", ASSETS.load_asset(f"{DESTINO}/T_Nota"))
        saida = "RGB"
    else:
        cor = MAT.create_material_expression(m, ue.MaterialExpressionVectorParameter, -600, 0)
        cor.set_editor_property("parameter_name", "Cor")
        saida = ""
    MAT.connect_material_property(cor, saida, P.MP_BASE_COLOR)
    for i, (n, alvo) in enumerate((("Rugosidade", P.MP_ROUGHNESS), ("Metal", P.MP_METALLIC), ("Brilho", P.MP_SPECULAR), ("Emissao", None))):
        e = MAT.create_material_expression(m, ue.MaterialExpressionScalarParameter, -600, 250 + i * 120)
        e.set_editor_property("parameter_name", n)
        if alvo is not None:
            MAT.connect_material_property(e, "", alvo)
        else:
            v = MAT.create_material_expression(m, ue.MaterialExpressionMultiply, -300, 450)
            MAT.connect_material_expressions(cor, saida, v, "A")
            MAT.connect_material_expressions(e, "", v, "B")
            MAT.connect_material_property(v, "", P.MP_EMISSIVE_COLOR)
    MAT.recompile_material(m)
    guardar(m)
    return m


def instancia(nome, pai, escalares, cor=None, tex=None):
    caminho = f"{DESTINO}/MI_{nome}"
    i = ASSETS.load_asset(caminho) if ASSETS.does_asset_exist(caminho) else TOOLS.create_asset(
        f"MI_{nome}", DESTINO, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    MAT.set_material_instance_parent(i, pai)
    for n, v in escalares.items():
        MAT.set_material_instance_scalar_parameter_value(i, n, v)
    if cor:

        MAT.set_material_instance_vector_parameter_value(i, "Cor", linear(cor))
    if tex:
        MAT.set_material_instance_texture_parameter_value(i, "Textura", tex)
    MAT.update_material_instance(i)
    guardar(i)
    return i


def linear(cor):
    c = [int(cor[j:j + 2], 16) / 255 for j in (0, 2, 4)]
    return ue.LinearColor(*(v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4 for v in c), 1)


def principal():
    texturas = {"T_Nota": textura(ORIGEM / "Tambor/T_Nota.png", "T_Nota"),
                "T_Moeda": textura(ORIGEM / "T_Lookout.png", "T_Moeda")}
    textura(ORIGEM / "Tambor/T_Shadyport.png", "T_Shadyport", True)
    lisa, estampada = base("M_Tambor", False), base("M_TamborTextura", True)
    mis = {n: instancia(n, lisa, {"Rugosidade": r, "Metal": m, "Brilho": .35, "Emissao": e}, cor=c) for n, (c, r, m, e) in CORES.items()}
    mis.update({n: instancia(n, estampada, {"Rugosidade": r, "Metal": 0, "Brilho": .06, "Emissao": e}, tex=texturas[t])
                for n, (t, r, e) in TEXTURAS.items()})

    opcoes = ue.FbxImportUI()
    for k, v in dict(automated_import_should_detect_type=False, mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH,
                     import_materials=False, import_textures=False, import_as_skeletal=False, import_animations=False).items():
        opcoes.set_editor_property(k, v)
    d = opcoes.get_editor_property("static_mesh_import_data")
    for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False,
                     normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        d.set_editor_property(k, v)
    for f in sorted((ORIGEM / "Tambor").glob("SM_*.fbx")):
        malha = importar(f, f.stem, opcoes)
        for i, s in enumerate(malha.get_editor_property("static_materials")):
            malha.set_material(i, mis[str(s.get_editor_property("material_slot_name")).split("_")[0]])
        guardar(malha)
        b = malha.get_bounds().box_extent
        ue.log(f"SHADYPORT_TAMBOR {f.stem} {b.x:.1f} {b.y:.1f} {b.z:.1f} slots={malha.get_num_sections(0)}")
    ue.log("SHADYPORT_TAMBOR OK")


principal()
