"""Import the Doca 07 artwork with the Unreal Python commandlet."""

import json
import math
import os
from pathlib import Path

import unreal as ue


SOURCE = Path(__file__).resolve().parents[1] / "Assets/Weapons/Shipyard/Art" / "Accessories"
DESTINATION = "/Game/Shadyport/Shipyard/Accessories"
PALETTE_BASE = "/Game/Shadyport/Art/Palette/M_Clay"
MESHES = {
    "buoy": "Buoy",
    "lighthouse-keeper": "LighthouseKeeper",
    "astrolabe": "Astrolabe",
    "dockside-wrap": "DocksideWrap",
    "double-stow": "DoubleStow",
    "sunset": "Sunset",
    "seashell": "Seashell",
    "backwash": "Backwash",
    "low-mist": "LowMist",
}
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
MATERIAL_EDIT = ue.MaterialEditingLibrary


def load_asset(path, asset_type):
    asset = ASSETS.load_asset(path)
    if not isinstance(asset, asset_type):
        raise RuntimeError(f"Expected {asset_type.__name__} at {path}")
    return asset


def save_asset(asset):
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Failed to save {asset.get_path_name()}")


def import_mesh(slug, name):
    options = ue.FbxImportUI()
    for key, value in {
        "automated_import_should_detect_type": False,
        "mesh_type_to_import": ue.FBXImportType.FBXIT_STATIC_MESH,
        "import_materials": False,
        "import_textures": False,
        "import_as_skeletal": False,
        "import_animations": False,
    }.items():
        options.set_editor_property(key, value)

    mesh_options = options.get_editor_property("static_mesh_import_data")
    for key, value in {
        "combine_meshes": True,
        "auto_generate_collision": False,
        "normal_import_method": ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
        "generate_lightmap_u_vs": False,
    }.items():
        mesh_options.set_editor_property(key, value)

    task = ue.AssetImportTask()
    for key, value in {
        "filename": str(SOURCE / f"SM_{slug}.fbx"),
        "destination_path": DESTINATION,
        "destination_name": name,
        "automated": True,
        "save": False,
        "replace_existing": True,
        "replace_existing_settings": True,
        "options": options,
    }.items():
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    expected_path = f"{DESTINATION}/{name}.{name}"
    if expected_path not in task.get_editor_property("imported_object_paths"):
        raise RuntimeError(f"FBX import did not produce {expected_path}")
    return load_asset(f"{DESTINATION}/{name}", ue.StaticMesh)


def material_for(key, palette, parent):
    name = f"MI_{key}"
    path = f"{DESTINATION}/{name}"
    if ASSETS.does_asset_exist(path):
        instance = load_asset(path, ue.MaterialInstanceConstant)
    else:
        instance = TOOLS.create_asset(
            name, DESTINATION, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew()
        )
    MATERIAL_EDIT.set_material_instance_parent(instance, parent)
    if not MATERIAL_EDIT.set_material_instance_vector_parameter_value(
        instance, "Tint", ue.LinearColor(*palette[key], 1)
    ):
        raise RuntimeError(f"Failed to apply the gallery tint to {path}")
    MATERIAL_EDIT.update_material_instance(instance)
    save_asset(instance)
    return instance


def validate_material(material, key, palette, parent):
    expected = f"{DESTINATION}/MI_{key}.MI_{key}"
    if not isinstance(material, ue.MaterialInstanceConstant) or material.get_path_name() != expected:
        raise RuntimeError(f"Unexpected material in slot {key}: {material}")
    if material.get_editor_property("parent") != parent:
        raise RuntimeError(f"Unexpected parent material for {expected}")
    tint = MATERIAL_EDIT.get_material_instance_vector_parameter_value(material, "Tint")
    if not all(math.isclose(channel, value, abs_tol=1e-6)
               for channel, value in zip((tint.r, tint.g, tint.b, tint.a), (*palette[key], 1))):
        raise RuntimeError(f"Tint mismatch for {expected}")


def run():
    verify_only = os.environ.get("SHADYPORT_ACESSORIOS_VERIFY") == "1"
    palette = json.loads((SOURCE / "paleta.json").read_text(encoding="utf-8"))
    parent = load_asset(PALETTE_BASE, ue.Material)
    report = {}
    materials = {}
    for slug, suffix in MESHES.items():
        name = f"SM_{suffix}"
        path = f"{DESTINATION}/{name}"
        mesh = load_asset(path, ue.StaticMesh) if verify_only else import_mesh(slug, name)
        bounds = mesh.get_bounding_box()
        size = bounds.max - bounds.min
        if min(size.x, size.y, size.z) <= 0:
            raise RuntimeError(f"Empty bounds for {path}")

        slots = mesh.get_editor_property("static_materials")
        if not slots:
            raise RuntimeError(f"No material slots on {path}")
        keys = []
        for index, slot in enumerate(slots):
            key = str(slot.get_editor_property("material_slot_name")).split(".")[0].split("_")[0]
            if not verify_only:
                if key not in materials:
                    materials[key] = material_for(key, palette, parent)
                mesh.set_material(index, materials[key])
            validate_material(mesh.get_material(index), key, palette, parent)
            keys.append(key)

        component = ue.StaticMeshComponent()
        component.set_static_mesh(mesh)
        sockets = [str(socket) for socket in component.get_all_socket_names()]
        if not verify_only:
            save_asset(mesh)
        report[slug] = {
            "path": mesh.get_path_name(),
            "size_uu": [size.x, size.y, size.z],
            "origin_uu": [(bounds.min.x + bounds.max.x) / 2,
                          (bounds.min.y + bounds.max.y) / 2,
                          (bounds.min.z + bounds.max.z) / 2],
            "sockets": sockets,
            "material_slots": keys,
        }
        ue.log(f"SHIPYARD_ACCESSORY {name} {report[slug]}")

    if report_path := os.environ.get("SHADYPORT_ACESSORIOS_REPORT"):
        Path(report_path).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    ue.log(f"SHIPYARD_ACCESSORIES_OK count={len(report)} verify_only={verify_only}")


run()
