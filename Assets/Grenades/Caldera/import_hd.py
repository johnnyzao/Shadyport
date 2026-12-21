"""Import the four prepared Caldeira meshes into Unreal 5.9."""
from pathlib import Path
import traceback
import unreal as ue

HERE = Path(__file__).resolve().parent
SRC = HERE.parents[2] / "output" / "caldeira-hd"
FOLDER = "/Game/Shadyport/Caldeira"
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
LIB = ue.EditorAssetLibrary
EDIT = ue.MaterialEditingLibrary


def ingest(file, name, options=None):
    if not file.is_file():
        raise FileNotFoundError(file)
    task = ue.AssetImportTask()
    for key, value in dict(filename=str(file), destination_path=FOLDER,
                           destination_name=name, automated=True, save=False,
                           replace_existing=True, replace_existing_settings=True).items():
        task.set_editor_property(key, value)
    if options:
        task.set_editor_property("options", options)
    TOOLS.import_asset_tasks([task])
    obj = LIB.load_asset(f"{FOLDER}/{name}")
    if not obj:
        raise RuntimeError(f"Import failed: {file}")
    return obj


def save(asset):
    assert LIB.save_loaded_asset(asset, only_if_is_dirty=False), asset.get_path_name()


def texture(stem, label, compression, srgb=False, flip=False):
    key = f"T_{stem}_{label}"
    tex = ingest(SRC / f"{key}.png", key)
    tex.set_editor_property("srgb", srgb)
    tex.set_editor_property("compression_settings", compression)
    tex.set_editor_property("flip_green_channel", flip)
    assert (tex.blueprint_get_size_x(), tex.blueprint_get_size_y()) == (2048, 2048), key
    save(tex)
    return tex


def material(stem):
    tc = ue.TextureCompressionSettings
    key = f"M_{stem}"
    mat = LIB.load_asset(f"{FOLDER}/{key}") if LIB.does_asset_exist(f"{FOLDER}/{key}") else TOOLS.create_asset(
        key, FOLDER, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)

    def sample(tex, kind, y):
        node = EDIT.create_material_expression(mat, ue.MaterialExpressionTextureSample, -580, y)
        node.set_editor_property("texture", tex)
        node.set_editor_property("sampler_type", kind)
        return node

    kind = ue.MaterialSamplerType
    c = sample(texture(stem, "BaseColor", tc.TC_DEFAULT, srgb=True), kind.SAMPLERTYPE_COLOR, -350)
    n = sample(texture(stem, "Normal", tc.TC_NORMALMAP, flip=True), kind.SAMPLERTYPE_NORMAL, 0)
    rm = sample(texture(stem, "RM", tc.TC_MASKS), kind.SAMPLERTYPE_MASKS, 350)
    prop = ue.MaterialProperty
    assert EDIT.connect_material_property(c, "RGB", prop.MP_BASE_COLOR)
    assert EDIT.connect_material_property(n, "RGB", prop.MP_NORMAL)
    for channel, low, high, target, y in (
        ("G", .36, .86, prop.MP_ROUGHNESS, 300),
        ("B", .02, .72, prop.MP_METALLIC, 550),
    ):
        node = EDIT.create_material_expression(mat, ue.MaterialExpressionLinearInterpolate, -230, y)
        node.set_editor_property("const_a", low)
        node.set_editor_property("const_b", high)
        assert EDIT.connect_material_expressions(rm, channel, node, "Alpha")
        assert EDIT.connect_material_property(node, "", target)
    save(mat)
    return mat


def mesh(stem, mat):
    options = ue.FbxImportUI()
    for key in ("automated_import_should_detect_type", "import_materials",
                "import_textures", "import_as_skeletal", "import_animations"):
        options.set_editor_property(key, False)
    options.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_STATIC_MESH)
    data = options.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("build_nanite", True)
    data.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    sm = ingest(SRC / f"{stem}.fbx", stem, options)
    for index in range(len(sm.get_editor_property("static_materials"))):
        sm.set_material(index, mat)
    settings = sm.get_editor_property("nanite_settings")
    if not settings.enabled:
        settings.enabled = True
        sm.set_editor_property("nanite_settings", settings)
    assert sm.get_editor_property("nanite_settings").enabled
    box = sm.get_bounding_box()
    dims = box.max - box.min
    assert 8 < dims.z < 19 and 4 < dims.x < 9 and 4 < dims.y < 9, (stem, dims)
    save(sm)
    ue.log(f"CALDEIRA_HD_MESH {stem} Nanite=1 fallback_triangles={sm.get_num_triangles(0)} dimensions_cm={dims}")


failures = []
for item in ("Nevoa", "Sismo", "Lume", "Alga"):
    stem = f"{item}_HD"
    try:
        mesh(stem, material(stem))
    except Exception:
        failures.append(stem)
        ue.log_error(traceback.format_exc())
if failures:
    raise RuntimeError(f"Caldeira HD import failed for: {', '.join(failures)}")
ue.log("CALDEIRA_HD_IMPORT PASS")
