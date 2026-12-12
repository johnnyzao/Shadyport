"""Run with the Unreal Python commandlet after Blender's facetas.py."""
import json
from pathlib import Path
import unreal as ue

src = Path(__file__).resolve().parents[1] / "Assets/Facas/Facetas/Modelos/01"
folder = "/Game/Fuga/Facetas"
tools = ue.AssetToolsHelpers.get_asset_tools()
lib = ue.EditorAssetLibrary
edit = ue.MaterialEditingLibrary
base = lib.load_asset("/Game/Fuga/Art/Palette/M_Clay")
assert base
materials = {}

def linear(x):
    return x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4

for key, rgb in json.loads((src / "palette.json").read_text()).items():
    path = folder + "/MI_" + key
    mat = lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(
        "MI_" + key, folder, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    edit.set_material_instance_parent(mat, base)
    tint = ue.LinearColor(*map(linear, rgb), 1)
    assert edit.set_material_instance_vector_parameter_value(mat, "Tint", tint)
    edit.update_material_instance(mat)
    assert lib.save_loaded_asset(mat, False)
    materials[key] = mat

for name in ("Vortice", "Dueto", "DuetoA", "DuetoB", "Vazante"):
    file = src / ("SM_" + name + ".fbx")
    task = ue.AssetImportTask()
    for k, v in dict(filename=str(file), destination_path=folder, automated=True, save=True,
                     replace_existing=True, replace_existing_settings=True).items():
        task.set_editor_property(k, v)
    settings = ue.FbxImportUI()
    settings.set_editor_property("automated_import_should_detect_type", False)
    settings.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_STATIC_MESH)
    for k in ("import_materials", "import_textures", "import_as_skeletal", "import_animations"):
        settings.set_editor_property(k, False)
    data = settings.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    task.set_editor_property("options", settings)
    tools.import_asset_tasks([task])
    mesh = lib.load_asset(folder + "/" + file.stem)
    assert mesh and task.get_objects()
    for i, slot in enumerate(mesh.get_editor_property("static_materials")):
        key = str(slot.get_editor_property("material_slot_name")).split(".")[0]
        mesh.set_material(i, materials[key])
    assert lib.save_loaded_asset(mesh, False)
    box = mesh.get_bounding_box()
    ue.log(f"FACETAS_OK {name} {box.min} {box.max}")
    assert 7 < box.max.x < 22 and 2 < box.max.y - box.min.y < 4 or (
        name == "Dueto" and 20 < box.max.x < 22)

