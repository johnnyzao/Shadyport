import unreal as u
from pathlib import Path

out = Path(__file__).parent
V, R = u.Vector, u.Rotator
edit = u.get_editor_subsystem(u.EditorActorSubsystem)
w = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()


def spawn(cls, loc=V(), rot=R()):
    return edit.spawn_actor_from_class(cls, loc, rot, True)


def log(*a):
    u.log("ONDA " + " ".join(str(x) for x in a))


def cmd(x):
    u.SystemLibrary.execute_console_command(w, x)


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
    t.destination_path = dest
    t.options = o
    t.automated = True
    t.save = False
    t.replace_existing = persist
    tools.import_asset_tasks([t])
    log(name, t.imported_object_paths)
    m = t.get_objects()[0]
    assert m.get_editor_property("skeleton") == sk
    log(name, m.get_bounds().origin, m.get_bounds().box_extent)
    return m


for pitch, yaw, intensity in [
    (-52, 56, 5.2),
    (-19, -121, 3.8),
    (-6, 165, 1.8),
    (24, -28, 1.5),
]:
    light = spawn(u.DirectionalLight, V(0, 0, 350), R(0, pitch, yaw))
    light.light_component.set_intensity(intensity * 0.78)
    light.light_component.set_cast_shadows(False)
cam = spawn(u.SceneCapture2D)
c = cam.capture_component2d
lib = u.RenderingLibrary
rt = lib.create_render_target2d(w, 640, 640, u.TextureRenderTargetFormat.RTF_RGBA8)
for k, v in dict(
    texture_target=rt,
    capture_every_frame=False,
    capture_on_movement=False,
    fov_angle=31,
    capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,
).items():
    c.set_editor_property(k, v)


def shot(name, y, az, h=135, dist=245):
    import math

    a = math.radians(az)
    pos = V(dist * math.sin(a), y - dist * math.cos(a), h)
    cam.set_actor_location_and_rotation(pos, R(0, 0, 90 + az), False, True)
    c.capture_scene()
    lib.export_render_target(w, rt, str(out), name + ".png")


def actor(m, y, mats):
    a = spawn(u.SkeletalMeshActor, V(0, y, 0))
    comp = a.skeletal_mesh_component
    comp.set_skeletal_mesh_asset(m)
    return comp


persist = (out / "install.flag").is_file()
dest = "/Game/Shadyport/Pessoas/Rua/Clothing/Onda" if persist else "/Game/ProbeOnda01"
libasset = u.EditorAssetLibrary
ed = u.MaterialEditingLibrary


def material(name, col, metal, rough):
    path = dest + "/M_Onda_" + name
    if libasset.does_asset_exist(path):
        return u.load_asset(path)
    mat = tools.create_asset("M_Onda_" + name, dest, u.Material, u.MaterialFactoryNew())
    for usage in [
        u.MaterialUsage.MATUSAGE_SKELETAL_MESH,
        u.MaterialUsage.MATUSAGE_MORPH_TARGETS,
    ]:
        ed.set_material_usage(mat, usage)
    for i, (prop, val) in enumerate(
        [
            (u.MaterialProperty.MP_BASE_COLOR, col),
            (u.MaterialProperty.MP_METALLIC, metal),
            (u.MaterialProperty.MP_ROUGHNESS, rough),
        ]
    ):
        node = ed.create_material_expression(
            mat,
            u.MaterialExpressionConstant3Vector
            if i == 0
            else u.MaterialExpressionConstant,
            -320,
            150 * i,
        )
        node.set_editor_property(
            "constant" if i == 0 else "r", u.LinearColor(*val, 1) if i == 0 else val
        )
        assert ed.connect_material_property(node, "", prop)
    ed.recompile_material(mat)
    return mat


mats = {
    name: material(name, col, m, r)
    for name, col, m, r in [
        ("Patina", (0.32, 0.134, 0.033), 0.64, 0.42),
        ("Gold", (0.9, 0.49, 0.136), 0.77, 0.28),
        ("Indigo", (0.009, 0.015, 0.037), 0.0, 0.76),
    ]
}
assets = []
for s, y in [("F", 0), ("M", 1000)]:
    obj = mesh("SK_Onda_" + s)
    morphs = [t.get_name() for t in obj.get_editor_property("morph_targets")]
    log(s, morphs)
    assert sum("Cara_" in t for t in morphs) == (6 if s == "F" else 7)
    assert sum("Corpo_" in t for t in morphs) == 4
    root = dest + "/"
    slots = list(obj.get_editor_property("materials"))
    for i, slot in enumerate(slots):
        label = str(slot.get_editor_property("material_slot_name"))
        mat = mats[label]
        u.log(
            "ONDA_SLOT "
            + str((i, label, slot.get_editor_property("material_interface"), mat))
        )
        assert mat
        if hasattr(obj, "set_material"):
            obj.set_material(i, mat)
        else:
            new = u.SkeletalMaterial()
            for prop in (
                "material_slot_name",
                "imported_material_slot_name",
                "uv_channel_data",
            ):
                try:
                    new.set_editor_property(prop, slot.get_editor_property(prop))
                except Exception as e:
                    u.log(str(e))
            new.set_editor_property("material_interface", mat)
            slots[i] = new
    if not hasattr(obj, "set_material"):
        obj.set_editor_property("materials", slots)
    for slot in obj.get_editor_property("materials"):
        assert (
            slot.get_editor_property("material_interface")
            == mats[str(slot.get_editor_property("material_slot_name"))]
        )
    assets.append(obj)
    body = actor(u.load_asset("/Game/Shadyport/Pessoas/Rua/SK_Rua_" + s), y, [])
    for i in range(body.get_num_materials()):
        mi = body.create_dynamic_material_instance(
            i, u.load_asset("/Game/Shadyport/Pessoas/Rua/Clothing/M_RuaFit")
        )
        mi.set_vector_parameter_value("Color", u.LinearColor(0.20, 0.24, 0.28, 1))
    part = actor(obj, y, [])
    cmd("AssetCompilingManager.FinishAllCompilation")
    cmd("Editor.AsyncAssetCompilationFinishAll")
    part.set_leader_pose_component(body, True, False)
    for label, anim, frames in [
        ("rest", None, 1),
        ("idle", "Unarmed/MM_Idle", 1),
        ("jog", "Unarmed/Jog/MF_Unarmed_Jog_Fwd", 16),
        ("ads", "Rifle/MF_Rifle_Idle_ADS", 14),
    ]:
        if anim:
            clip = u.load_asset("/Game/Characters/Mannequins/Anims/" + anim)
            body.set_animation(clip)
        for i in range(frames):
            if anim:
                body.set_position(i / 30, False)
                body.override_animation_data(clip, False, False, i / 30, 1.0)
            a = body.get_socket_location("head")
            assert (part.get_socket_location("head") - a).length() < 0.001
            if label == "rest":
                for az in (180, 120, 0):
                    shot(s + "ue" + str(az), y, az, 161 if s == "F" else 170, 54)
            elif i in [0, 8]:
                shot(s + "ue" + label + str(i), y, 180, a.z + 6, 86)
if persist:
    for asset in [*mats.values(), *assets]:
        assert libasset.save_loaded_asset(asset, False)
log("PASS", persist)
