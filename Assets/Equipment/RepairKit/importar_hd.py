"""Import RepairKit V3 with UnrealEditor-Cmd -run=pythonscript. Use -RepairKitVerify for read-only validation."""
import json
from pathlib import Path
import unreal as ue

HERE = Path(__file__).resolve().parent
SRC = HERE.parents[2] / "output" / "repairkit-ue-v3"
MANIFEST = json.loads((SRC / "manifest.json").read_text(encoding="utf-8"))
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
LIB = ue.EditorAssetLibrary
EDIT = ue.MaterialEditingLibrary
FOLDER = "/Game/Shadyport/Equipment/RepairKit/HD"
VERIFY = "-RepairKitVerify" in ue.SystemLibrary.get_command_line()


def ingest(file, folder, name, options=None):
    if not file.is_file():
        raise FileNotFoundError(file)
    task = ue.AssetImportTask()
    for key, value in dict(filename=str(file), destination_path=folder, destination_name=name, automated=True,
                           save=False, replace_existing=True, replace_existing_settings=True).items():
        task.set_editor_property(key, value)
    if options:
        task.set_editor_property("options", options)
    TOOLS.import_asset_tasks([task])
    obj = LIB.load_asset(f"{folder}/{name}")
    if not obj:
        raise RuntimeError(f"Import failed: {file}")
    return obj


def save(asset):
    assert LIB.save_loaded_asset(asset, only_if_is_dirty=False), asset.get_path_name()


textures = {}


def texture(key, folder):
    if key in textures:
        return textures[key]
    tc = ue.TextureCompressionSettings
    tex = ingest(SRC / f"{key}.png", folder, key)
    if key.endswith("_Normal"):
        # The study maps are OpenGL: flipped once on import for DirectX.
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", tc.TC_NORMALMAP)
        tex.set_editor_property("flip_green_channel", True)
    elif key.endswith("_RM"):
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", tc.TC_MASKS)
    else:
        tex.set_editor_property("srgb", True)
        tex.set_editor_property("compression_settings", tc.TC_DEFAULT)
    size = MANIFEST["textures"][key]["size"]
    assert [tex.blueprint_get_size_x(), tex.blueprint_get_size_y()] == size, key
    save(tex)
    textures[key] = tex
    return tex



def material():
    name = "M_RepairKit_HD"
    path = f"{FOLDER}/{name}"
    if VERIFY:
        mat = LIB.load_asset(path)
        assert mat
        props = ue.MaterialProperty
        used = {EDIT.get_material_property_input_node(mat, prop).get_editor_property("texture").get_name()
                for prop in (props.MP_BASE_COLOR, props.MP_NORMAL, props.MP_AMBIENT_OCCLUSION, props.MP_ROUGHNESS, props.MP_METALLIC)}
        assert used == set(MANIFEST["textures"]), used
        for key in used:
            tex = LIB.load_asset(f"{FOLDER}/{key}")
            assert tex.get_editor_property("srgb") == key.endswith("_BaseColor")
            if key.endswith("_Normal"):
                assert tex.get_editor_property("flip_green_channel")
        return mat
    mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(
        name, FOLDER, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)
    prop, sampler = ue.MaterialProperty, ue.MaterialSamplerType
    for role, kind, y, links in (
        ("BaseColor", sampler.SAMPLERTYPE_COLOR, -420, {"RGB": prop.MP_BASE_COLOR}),
        ("Normal", sampler.SAMPLERTYPE_NORMAL, 0, {"RGB": prop.MP_NORMAL}),
        ("RM", sampler.SAMPLERTYPE_MASKS, 400, {"R": prop.MP_AMBIENT_OCCLUSION, "G": prop.MP_ROUGHNESS, "B": prop.MP_METALLIC}),
    ):
        node = EDIT.create_material_expression(mat, ue.MaterialExpressionTextureSample, -480, y)
        node.set_editor_property("texture", texture(MANIFEST["materials"][name][role], FOLDER))
        node.set_editor_property("sampler_type", kind)
        for channel, target in links.items():
            assert EDIT.connect_material_property(node, channel, target)
    EDIT.recompile_material(mat)
    save(mat)
    return mat


def mesh(name, mat):
    folder, nanite = FOLDER, True
    spec = MANIFEST["meshes"][name]
    if not VERIFY:
        options = ue.FbxImportUI()
        for key in ("automated_import_should_detect_type", "import_materials", "import_textures",
                    "import_as_skeletal", "import_animations"):
            options.set_editor_property(key, False)
        options.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_STATIC_MESH)
        data = options.get_editor_property("static_mesh_import_data")
        data.set_editor_property("combine_meshes", True)
        data.set_editor_property("auto_generate_collision", False)
        data.set_editor_property("generate_lightmap_u_vs", False)
        data.set_editor_property("build_nanite", nanite)
        data.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS)
        sm = ingest(SRC / f"{name}.fbx", folder, name, options)
        assert len(sm.get_editor_property("static_materials")) == 1
        sm.set_material(0, mat)
        settings = sm.get_editor_property("nanite_settings")
        if settings.enabled != nanite:
            settings.enabled = nanite
            sm.set_editor_property("nanite_settings", settings)
        save(sm)
    sm = LIB.load_asset(f"{folder}/{name}")
    assert sm, name
    assert sm.get_editor_property("nanite_settings").enabled == nanite, name
    box = sm.get_bounding_box()
    low, high = spec["bounds_cm"]
    for axis, lo, hi in (("x", low[0], high[0]), ("y", low[1], high[1]), ("z", low[2], high[2])):
        assert abs(getattr(box.min, axis) - lo) < .05 and abs(getattr(box.max, axis) - hi) < .05, (name, axis, box, spec)
    slots = [str(s.get_editor_property("material_interface").get_name()) for s in sm.get_editor_property("static_materials")]
    assert sorted(slots) == sorted(spec["materials"]), (name, slots)
    if VERIFY:
        geometry = sm.get_editor_property("body_setup").get_editor_property("agg_geom")
        assert len(geometry.get_editor_property("box_elems")) == 1, name
    ue.log(f"ESTIVA_MESH {name} Nanite={int(nanite)} triangles_lod0={sm.get_num_triangles(0)} "
           f"bounds_cm={box.min}..{box.max} materials={slots}")



def pictures():
    jobs = [(HERE.parents[1] / "Interface/Inventario/T_Field_13.png", FOLDER, "T_Field_13", False),
            (HERE / "Icons2D/Sombra512.png", FOLDER, "T_Supply_RepairKit_Card", True)]
    for file, folder, name, card in jobs:
        tex = LIB.load_asset(f"{folder}/{name}") if VERIFY else ingest(file, folder, name)
        assert isinstance(tex, ue.Texture2D), name
        if not VERIFY:
            tex.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_EDITOR_ICON)
            tex.set_editor_property("lod_group", ue.TextureGroup.TEXTUREGROUP_UI)
            tex.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE if card
                                    else ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            if card:
                tex.set_editor_property("filter", ue.TextureFilter.TF_TRILINEAR)
            tex.set_editor_property("never_stream", True)
            tex.set_editor_property("srgb", True)
            save(tex)
        assert tex.blueprint_get_size_x() == tex.blueprint_get_size_y() == (512 if card else 256)
        ue.log(f"ESTIVA_PICTURE {folder}/{name} {tex.blueprint_get_size_x()}x{tex.blueprint_get_size_y()}")


ue.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
pictures()
shared = material()
for name in MANIFEST["meshes"]:
    mesh(name, shared)
ue.log("ESTIVA_VERIFY PASS" if VERIFY else "ESTIVA_IMPORT PASS")
