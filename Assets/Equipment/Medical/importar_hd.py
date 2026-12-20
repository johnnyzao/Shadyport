"""Import the medical HD meshes prepared by acabamento_hd.py into Unreal 5.9.

Run through Tools/Testar.py with UnrealEditor-Cmd -run=pythonscript (see HANDOFF.md). Reads output/medicos-hd.
Replaces SM_MedicKit_Kit, SM_MedicKit_Lid, SM_Syringe, SM_SyringeBarrel and SM_SyringePlunger in place, so the hand clips keep
their paths, and adds SM_MedicKit_Closed and SM_Pills. Add -MedicalVerify to check the saved assets without importing.
"""
import json
from pathlib import Path
import traceback
import unreal as ue

HERE = Path(__file__).resolve().parent
SRC = HERE.parents[2] / "output" / "medicos-hd"
MANIFEST = json.loads((SRC / "manifest.json").read_text(encoding="utf-8"))
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
LIB = ue.EditorAssetLibrary
EDIT = ue.MaterialEditingLibrary
FOLDERS = {"MedicKit": "/Game/Shadyport/Equipment/MedicKit", "Pills": "/Game/Shadyport/Equipment/Pills",
           "Syringe": "/Game/Shadyport/Equipment/Syringe"}
# Opaque PBR pieces use Nanite; the syringe keeps raster geometry because its glass and serum are translucent.
MESHES = {"SM_MedicKit_Kit": ("MedicKit", True), "SM_MedicKit_Lid": ("MedicKit", True), "SM_MedicKit_Closed": ("MedicKit", True),
          "SM_Pills": ("Pills", True), "SM_Syringe": ("Syringe", False), "SM_SyringeBarrel": ("Syringe", False),
          "SM_SyringePlunger": ("Syringe", False)}
VERIFY = "-MedicalVerify" in ue.SystemLibrary.get_command_line()
# -MedicalPictures imports only the icons: a running game keeps the inventory textures open.
PICTURES_ONLY = "-MedicalPictures" in ue.SystemLibrary.get_command_line()


def folder_of(name):
    return FOLDERS[next(k for k in FOLDERS if f"_{k}" in name or name.startswith(k))]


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


def material(name):
    spec = MANIFEST["materials"][name]
    folder = folder_of(name)
    path = f"{folder}/{name}"
    mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(
        name, folder, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)
    prop = ue.MaterialProperty
    kind = ue.MaterialSamplerType
    translucent = spec["blend"] == "translucent"
    mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT if translucent else ue.BlendMode.BLEND_OPAQUE)
    if translucent:
        # Forward shading keeps the sharp highlights of the glass and the serum; it is a 13 cm prop.
        mat.set_editor_property("translucency_lighting_mode", ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)

    def constant(value, y):
        node = EDIT.create_material_expression(mat, ue.MaterialExpressionConstant, -300, y)
        node.set_editor_property("r", value)
        return node

    def sample(key, sampler, y):
        node = EDIT.create_material_expression(mat, ue.MaterialExpressionTextureSample, -620, y)
        node.set_editor_property("texture", texture(key, folder))
        node.set_editor_property("sampler_type", sampler)
        return node

    if "BaseColor" in spec:
        colour = sample(spec["BaseColor"], kind.SAMPLERTYPE_COLOR, -400)
        assert EDIT.connect_material_property(colour, "RGB", prop.MP_BASE_COLOR)
    else:
        colour = None
        node = EDIT.create_material_expression(mat, ue.MaterialExpressionConstant3Vector, -300, -400)
        node.set_editor_property("constant", ue.LinearColor(*spec["base"], 1))
        assert EDIT.connect_material_property(node, "", prop.MP_BASE_COLOR)
    if "Normal" in spec:
        normal = sample(spec["Normal"], kind.SAMPLERTYPE_NORMAL, 0)
        assert EDIT.connect_material_property(normal, "RGB", prop.MP_NORMAL)
    if "RM" in spec:
        # RM is linear: G roughness, B metallic, exactly as the Blender study reads it.
        rm = sample(spec["RM"], kind.SAMPLERTYPE_MASKS, 350)
        assert EDIT.connect_material_property(rm, "G", prop.MP_ROUGHNESS)
        assert EDIT.connect_material_property(rm, "B", prop.MP_METALLIC)
    else:
        assert EDIT.connect_material_property(constant(spec["roughness"], 300), "", prop.MP_ROUGHNESS)
        assert EDIT.connect_material_property(constant(spec["metallic"], 400), "", prop.MP_METALLIC)
    if translucent:
        if spec.get("opacity_from_alpha"):
            times = EDIT.create_material_expression(mat, ue.MaterialExpressionMultiply, -300, 600)
            times.set_editor_property("const_b", spec["opacity"])
            assert EDIT.connect_material_expressions(colour, "A", times, "A")
            assert EDIT.connect_material_property(times, "", prop.MP_OPACITY)
        else:
            assert EDIT.connect_material_property(constant(spec["opacity"], 600), "", prop.MP_OPACITY)
    # Saving compiles the material; recompile_material needs a renderer the commandlet does not have.
    save(mat)
    return mat


def mesh(name, family, nanite):
    folder = FOLDERS[family]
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
        path = f"{folder}/{name}"
        if LIB.does_asset_exist(path):
            # A reimport keeps the old material slots; the old meshes are loaded by path from code only.
            users = [u for u in LIB.find_package_referencers_for_asset(path, False) if u != path.rsplit(".", 1)[0]]
            assert not users, (name, users)
            assert LIB.delete_asset(path), path
        sm = ingest(SRC / f"{name}.fbx", folder, name, options)
        slots = sm.get_editor_property("static_materials")
        for index, slot in enumerate(slots):
            slot_name = str(slot.get_editor_property("material_slot_name"))
            named = [m for m in spec["materials"] if slot_name.startswith(m)]
            # The FBX keeps the Blender slot order when the importer renames a slot.
            key = max(named, key=len) if named else spec["materials"][index]
            ue.log(f"MEDICOS_HD_SLOT {name} {index} {slot_name} -> {key}")
            sm.set_material(index, material(key))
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
    ue.log(f"MEDICOS_HD_MESH {name} Nanite={int(nanite)} triangles_lod0={sm.get_num_triangles(0)} "
           f"bounds_cm={box.min}..{box.max} materials={slots}")


def pictures():
    """Field icons (transparent, drawn over the slot) and the neutral Sombra cards for the K menu and the shop."""
    icons = HERE / "Icons2D"
    inventory = HERE.parents[1] / "Interface" / "Inventario"
    jobs = [(inventory / f"T_Field_{n}.png", "/Game/Shadyport/Art/Barro/HUD/Inventario", f"T_Field_{n}", False)
            for n in (20,)]
    jobs.append((inventory / "T_Field_21.png", "/Game/Shadyport/Equipment/Pills/Icons2D", "T_Supply_Painkillers", False))
    jobs.append((inventory / "T_Field_17.png", "/Game/Shadyport/Equipment/MedicKit/Icons2D", "T_Supply_MedicKit", False))
    jobs += [(icons / "cards/shadow" / f"{item.lower()}_q256.png", "/Game/Shadyport/Equipment/Medical/Icons2D",
              f"T_Supply_{item}_Card", True) for item in ("MedicKit", "Syringe", "Pills")]
    failed = []
    for file, folder, name, card in jobs:
        try:
            picture(file, folder, name, card)
        except Exception:
            failed.append(name)
            ue.log_error(traceback.format_exc())
    assert not failed, failed


def picture(file, folder, name, card):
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
        ue.log(f"MEDICOS_HD_PICTURE {folder}/{name} {tex.blueprint_get_size_x()}x{tex.blueprint_get_size_y()}")


ue.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
failures = []
try:
    pictures()
except Exception:
    failures.append("pictures")
    ue.log_error(traceback.format_exc())
for name, (family, nanite) in ({} if PICTURES_ONLY else MESHES).items():
    try:
        mesh(name, family, nanite)
    except Exception:
        failures.append(name)
        ue.log_error(traceback.format_exc())
if failures:
    raise RuntimeError(f"Medical HD import failed for: {', '.join(failures)}")
ue.log("MEDICOS_HD_VERIFY PASS" if VERIFY else "MEDICOS_HD_IMPORT PASS")
