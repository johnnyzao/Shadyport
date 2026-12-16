"""Import the original Maré GT and case via Unreal Editor's -ExecutePythonScript."""
from pathlib import Path

import unreal as ue


SOURCE = Path(__file__).resolve().parents[1] / "Assets/Veiculos/Modelos/Mare"
DESTINATION = "/Game/Shadyport/Art/Mare"
PALETTE = "/Game/Shadyport/Art/Palette"
MODELS = {
    "SM_MareBody": ((449, 211, 133), {"Clay", "rubber", "slate", "glass", "paving", "foam", "red", "steel"}),
    "SM_MareWheel": ((77, 33, 77), {"rubber", "slate", "paving", "steel"}),
    "SM_MareLid": ((53, 128, 8), {"Clay", "rubber", "slate", "steel"}),
    "SM_MareBag": ((32, 68, 54), {"bag", "ochre", "rubber", "slate"}),
}


def import_models():
    library = ue.EditorAssetLibrary
    tasks = []
    materials = {}
    for name, (_, slots) in MODELS.items():
        path = SOURCE / (name + ".fbx")
        if not path.is_file():
            raise RuntimeError(f"Missing Maré source mesh: {path}")
        for color in sorted(slots - materials.keys()):
            material = library.load_asset(f"{PALETTE}/M_{color}")
            if not material:
                raise RuntimeError(f"Missing Maré palette material: M_{color}")
            materials[color] = material

        settings = ue.FbxImportUI()
        settings.set_editor_property("automated_import_should_detect_type", False)
        settings.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_STATIC_MESH)
        for option in ("import_materials", "import_textures", "import_as_skeletal", "import_animations"):
            settings.set_editor_property(option, False)
        data = settings.get_editor_property("static_mesh_import_data")
        data.set_editor_property("combine_meshes", True)
        data.set_editor_property("auto_generate_collision", False)
        data.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)

        task = ue.AssetImportTask()
        for key, value in dict(filename=str(path), destination_path=DESTINATION, automated=True,
                               save=False, replace_existing=True, replace_existing_settings=True,
                               options=settings).items():
            task.set_editor_property(key, value)
        tasks.append(task)

    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for task, (name, (expected_size, expected_slots)) in zip(tasks, MODELS.items()):
        mesh = next((obj for obj in task.get_objects() if isinstance(obj, ue.StaticMesh)), None)
        if not mesh:
            raise RuntimeError(f"Failed to import {name}")
        bounds = mesh.get_bounding_box()
        size = bounds.max - bounds.min
        if any(abs(actual - expected) > 2 for actual, expected in zip((size.x, size.y, size.z), expected_size)):
            raise RuntimeError(f"Unexpected dimensions for {name}: {size}")
        slots = [str(slot.get_editor_property("material_slot_name"))
                 for slot in mesh.get_editor_property("static_materials")]
        if set(slots) != expected_slots:
            raise RuntimeError(f"Unexpected material slots for {name}: {slots}")
        for index, slot in enumerate(slots):
            mesh.set_material(index, materials[slot])
        if not library.save_loaded_asset(mesh):
            raise RuntimeError(f"Failed to save {name}")
        ue.log(f"MARE_IMPORT {name} {size}")


import_models()
