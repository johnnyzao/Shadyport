"""Import the fixed syringe body and plunger from SyringeParts.py.

Run via Tools/RunTest.py with UnrealEditor-Cmd.exe and the project's Python
commandlet. Reuse the material instances from the original assembled syringe.
"""
from pathlib import Path

import unreal as ue


ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
SOURCE = ROOT / "output/syringe-gasp/pistao"
DEST = "/Game/Shadyport/Equipment/Syringe"
NAMES = ("SM_SyringeBarrel", "SM_SyringePlunger")
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()


def set_props(obj, **props):
    for key, value in props.items():
        obj.set_editor_property(key, value)
    return obj


def import_mesh(name):
    file = SOURCE / f"{name}.fbx"
    if not file.is_file():
        raise FileNotFoundError(file)
    options = set_props(
        ue.FbxImportUI(), automated_import_should_detect_type=False,
        mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH,
        import_as_skeletal=False, import_materials=False,
        import_textures=False, import_animations=False,
    )
    set_props(
        options.get_editor_property("static_mesh_import_data"), combine_meshes=True,
        auto_generate_collision=False, generate_lightmap_u_vs=False,
        normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
    )
    task = set_props(
        ue.AssetImportTask(), filename=str(file), destination_path=DEST,
        automated=True, save=False, replace_existing=True, replace_existing_settings=True,
        options=options,
    )
    TOOLS.import_asset_tasks([task])
    mesh = ASSETS.load_asset(f"{DEST}/{name}")
    assert isinstance(mesh, ue.StaticMesh), name
    for i, slot in enumerate(mesh.get_editor_property("static_materials")):
        key = str(slot.get_editor_property("material_slot_name")).split(".")[0].split("_")[0]
        material = ASSETS.load_asset(f"{DEST}/MI_Equip_{key}")
        assert material, key
        mesh.set_material(i, material)
    return mesh


def main():
    ue.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    original = ASSETS.load_asset(f"{DEST}/SM_Syringe")
    assert original
    body, plunger = [import_mesh(name) for name in NAMES]
    original_bounds, body_bounds, plunger_bounds = [mesh.get_bounds() for mesh in (original, body, plunger)]
    for axis in ("x", "y", "z"):
        def limits(bounds):
            origin = getattr(bounds.origin, axis)
            extent = getattr(bounds.box_extent, axis)
            return origin - extent, origin + extent

        lo, hi = limits(original_bounds)
        body_lo, body_hi = limits(body_bounds)
        plunger_lo, plunger_hi = limits(plunger_bounds)
        assert abs(min(body_lo, plunger_lo) - lo) < .02, (axis, lo, body_lo, plunger_lo)
        assert abs(max(body_hi, plunger_hi) - hi) < .02, (axis, hi, body_hi, plunger_hi)
        if axis == "x":
            # The plunger stays within the rear once pressed, and the needle
            # remains the frontmost point throughout the 11 mm stroke.
            assert abs(plunger_lo - lo) < .02 and abs(body_hi - hi) < .02
            assert plunger_hi + 1.1 < body_hi
    for mesh in (body, plunger):
        assert ASSETS.save_loaded_asset(mesh, False), mesh.get_name()
        names = [str(slot.material_interface.get_name()) for slot in mesh.static_materials]
        ue.log(f"SERINGA_PART {mesh.get_name()} centre={mesh.get_bounds().origin} "
               f"extent={mesh.get_bounds().box_extent} materials={names}")
    ue.log(f"SERINGA_PARTS PASS original length={original_bounds.box_extent.x * 2:.3f} cm")


if __name__ == "__main__":
    main()
