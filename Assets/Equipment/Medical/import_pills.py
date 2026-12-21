"""Imports the parts from export_pills.py into /Game/Shadyport/Equipment/Pills (Unreal 5.9, pythonscript commandlet).

Runs through Tools/RunTest.py like import_hd.py (see HANDOFF.md). Reads output/pills-open. Only creates SM_Pills_* and the missing materials.
"""
import json
from pathlib import Path
import unreal as ue

SRC = Path(__file__).resolve().parents[3] / "output" / "pills-open"
MANIFEST = json.loads((SRC / "manifest.json").read_text(encoding="utf-8"))
FOLDER = "/Game/Shadyport/Equipment/Pills"
TOOLS, LIB, EDIT = ue.AssetToolsHelpers.get_asset_tools(), ue.EditorAssetLibrary, ue.MaterialEditingLibrary


def save(asset):
    assert LIB.save_loaded_asset(asset, only_if_is_dirty=False), asset.get_path_name()


def material(name):
    spec = MANIFEST["materials"][name]
    if "base" not in spec:
        found = LIB.load_asset(spec["path"])
        assert found, spec["path"]
        return found
    mat = LIB.load_asset(spec["path"]) if LIB.does_asset_exist(spec["path"]) else TOOLS.create_asset(
        name, FOLDER, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)
    colour = EDIT.create_material_expression(mat, ue.MaterialExpressionConstant3Vector, -300, -200)
    colour.set_editor_property("constant", ue.LinearColor(*spec["base"], 1))
    assert EDIT.connect_material_property(colour, "", ue.MaterialProperty.MP_BASE_COLOR)
    for key, prop, y in (("roughness", ue.MaterialProperty.MP_ROUGHNESS, 0), ("metallic", ue.MaterialProperty.MP_METALLIC, 200)):
        node = EDIT.create_material_expression(mat, ue.MaterialExpressionConstant, -300, y)
        node.set_editor_property("r", spec[key])
        assert EDIT.connect_material_property(node, "", prop)
    save(mat)
    return mat


ue.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
for name, spec in MANIFEST["meshes"].items():
    path = f"{FOLDER}/{name}"
    if LIB.does_asset_exist(path):
        assert LIB.delete_asset(path), path
    options = ue.FbxImportUI()
    for key in ("automated_import_should_detect_type", "import_materials", "import_textures", "import_as_skeletal", "import_animations"):
        options.set_editor_property(key, False)
    options.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_STATIC_MESH)
    data = options.get_editor_property("static_mesh_import_data")
    for key, value in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, build_nanite=True,
                           normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS).items():
        data.set_editor_property(key, value)
    task = ue.AssetImportTask()
    for key, value in dict(filename=str(SRC / f"{name}.fbx"), destination_path=FOLDER, destination_name=name, automated=True,
                           save=False, replace_existing=True, options=options).items():
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    mesh = LIB.load_asset(path)
    assert mesh, name
    slots = mesh.get_editor_property("static_materials")
    assert len(slots) == len(spec["materials"]), (name, len(slots))
    for index, slot in enumerate(slots):
        label = str(slot.get_editor_property("material_slot_name"))
        mesh.set_material(index, material(label if label in spec["materials"] else spec["materials"][index]))
    settings = mesh.get_editor_property("nanite_settings")
    settings.enabled = True
    mesh.set_editor_property("nanite_settings", settings)
    save(mesh)
    box = mesh.get_bounding_box()
    for i, axis in enumerate("xyz"):
        assert abs(getattr(box.min, axis) - spec["bounds_cm"][0][i]) < .05 and abs(getattr(box.max, axis) - spec["bounds_cm"][1][i]) < .05, (name, box, spec)
    ue.log(f"PILLS_OPEN_MESH {name} {box.min}..{box.max}")
ue.log("PILLS_OPEN_IMPORT PASS")
