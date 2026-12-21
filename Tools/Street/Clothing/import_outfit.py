import unreal as u
from pathlib import Path

out = Path(__file__).parent


def log(*args):
    u.log("RUA_OUTFIT " + " ".join(map(str, args)))


def cmd(x):
    u.SystemLibrary.execute_console_command(None, x)


cmd("Interchange.FeatureFlags.Import.FBX 0")
cmd("r.DefaultFeature.AutoExposure 0")
cmd("r.ScreenPercentage 100")
tools = u.AssetToolsHelpers.get_asset_tools()
sk = u.load_asset("/Game/Characters/Mannequins/Meshes/SK_Mannequin")


def mesh(name):
    o = u.FbxImportUI()
    for k, v in dict(
        automated_import_should_detect_type=False,
        mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,
        import_as_skeletal=True,
        import_mesh=True,
        import_materials=False,
        import_textures=False,
        import_animations=False,
        create_physics_asset=False,
        skeleton=sk,
    ).items():
        o.set_editor_property(k, v)
    d = o.get_editor_property("skeletal_mesh_import_data")
    for k, v in dict(
        normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
        update_skeleton_reference_pose=False,
        use_t0_as_ref_pose=False,
        import_morph_targets=True,
    ).items():
        d.set_editor_property(k, v)
    t = u.AssetImportTask()
    t.filename = str(out / (name + ".fbx"))
    t.destination_path = "/Game/Shadyport/Pessoas/Rua/Clothing"
    t.options = o
    t.automated = True
    t.save = False
    t.replace_existing = True
    tools.import_asset_tasks([t])
    log(name, t.imported_object_paths)
    m = t.get_objects()[0]
    assert m.get_editor_property("skeleton") == sk
    log(name, m.get_bounds().origin, m.get_bounds().box_extent)
    return m


library = u.EditorAssetLibrary
dest = "/Game/Shadyport/Pessoas/Rua/Clothing/M_RuaFit"
material = library.load_asset(dest) if library.does_asset_exist(dest) else library.duplicate_asset("/Engine/BasicShapes/BasicShapeMaterial",dest)
assert material and material.get_path_name().startswith(dest)
material.set_editor_property("two_sided", True)
for usage in [u.MaterialUsage.MATUSAGE_SKELETAL_MESH,u.MaterialUsage.MATUSAGE_MORPH_TARGETS]:
    u.MaterialEditingLibrary.set_material_usage(material,usage)
u.MaterialEditingLibrary.recompile_material(material)
u.SystemLibrary.execute_console_command(None,"Editor.AsyncAssetCompilationFinishAll")
assert library.save_loaded_asset(material,False)
u.log('RUA_MATERIAL_PASS')

for sex in "FM":
    for part in ("Jacket", "Mask"):
        obj = mesh("SK_" + part + "_" + sex)
        morphs = [m.get_name() for m in obj.get_editor_property("morph_targets")]
        log(obj.get_name(), morphs)
        assert any("Corpo_" in t for t in morphs)
        if part == "Jacket":
            assert sum("Fit_" in t for t in morphs) == 28
            assert sum("AdjustA_" in t for t in morphs) == 24
            assert sum("AdjustB_" in t for t in morphs) == (34 if sex == "M" else 24)
        assert u.EditorAssetLibrary.save_loaded_asset(obj, False)
log("PASS")
