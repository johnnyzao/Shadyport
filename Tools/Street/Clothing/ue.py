import unreal as u
from pathlib import Path

out = Path(__file__).parent
V, R = u.Vector, u.Rotator
edit = u.get_editor_subsystem(u.EditorActorSubsystem)
w = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()


def spawn(cls, loc=V(), rot=R()):
    return edit.spawn_actor_from_class(cls, loc, rot, True)


def log(*a):
    u.log_warning("AXILA22 " + " ".join(str(x) for x in a))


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
    t.destination_path = "/Game/Axila22"
    t.options = o
    t.automated = True
    t.save = False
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
rt = lib.create_render_target2d(w, 960, 960, u.TextureRenderTargetFormat.RTF_RGBA8)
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
    for i in range(comp.get_num_materials()):
        col = {
            "foam": (0.24, 0.30, 0.34),
            "slate": (0.08, 0.105, 0.15),
            "road": (0.04, 0.04, 0.055),
            "rubber": (0.012, 0.012, 0.017),
            "bag": (0.026, 0.028, 0.034),
            "steel": (0.14, 0.155, 0.20),
        }[mats[i % len(mats)]]
        mi = comp.create_dynamic_material_instance(
            i, u.load_asset("/Engine/BasicShapes/BasicShapeMaterial")
        )
        mi.set_vector_parameter_value("Color", u.LinearColor(*col, 1.0))
    return comp


import struct


def tracks(file, slot):
    f = open(out.parents[1] / "Content" / "Shadyport" / "Motion" / file, "rb")

    def take(fmt):
        return struct.unpack("<" + fmt, f.read(struct.calcsize("<" + fmt)))

    magic, ver, n, count, hz = take("4If")
    names = [f.read(take("H")[0]).decode() for i in range(n)]
    for _ in range(count):
        ident, speed, dur, frames = take("iffi")
        rows = [take(str(5 + 4 * n) + "f") for i in range(frames)]
        if ident == slot:
            return names, rows
    raise ValueError(slot)


import sys

sys.path.insert(0, str(out))
from street_clothing import aim_local_rotations as swivel, weights


def custom():
    import math

    # Modify an editor-only in-memory clip for this isolated process. Never save.
    clip = u.load_asset("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Reload")
    idle = u.load_asset("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")
    ext = u.AnimPoseExtensions
    pose = ext.get_anim_pose_at_time(idle, 0, u.AnimPoseEvaluationOptions())
    original = u.load_asset("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS")
    ads = [
        ext.get_anim_pose_at_time(original, i / 30, u.AnimPoseEvaluationOptions())
        for i in range(14)
    ]
    correction = [swivel(rawaim[i]) for i in range(14)]
    crouch, low = tracks("CrouchGASP.bin", 7)
    sprint, fast = tracks("LocomocaoGASP.bin", 3)
    assert crouch == sprint
    ctrl = clip.controller
    ctrl.open_bracket("Temporary outfit poses", False)
    try:
        extra = [
            b
            for b in rawaim[0]
            if b not in crouch
            and (
                b.startswith(("index_", "middle_", "ring_", "pinky_", "thumb_"))
                or "arm_twist" in b
            )
        ]
        for i, b in enumerate(crouch + extra):
            tr = ext.get_bone_pose(pose, b)
            ps = []
            qs = []
            for n in range(54):
                p = tr.translation
                q = tr.rotation
                if n < 17 and b == "head":
                    ang = math.radians((n - 8) * 5) * 0.5
                    q = q * u.Quat(math.sin(ang), 0, 0, math.cos(ang))
                if n >= 17 and i < len(crouch):
                    row = low[0] if n < 20 else fast[(n - 20) % len(fast)]
                    q = u.Quat(*row[5 + i * 4 : 9 + i * 4])
                    if b == "pelvis":
                        p = V(row[1], row[2], row[3] - row[4])
                if n >= 40:
                    ref = ext.get_bone_pose(ads[n - 40], b)
                    p = ref.translation
                    q = ref.rotation
                    if b in ("upperarm_r", "hand_r"):
                        q = u.Quat(*correction[n - 40][b])
                ps.append(p)
                qs.append(q)
            if not ctrl.set_bone_track_keys(b, ps, qs, [V(1, 1, 1)] * 54, False):
                assert ctrl.add_bone_curve(b, False), b
                assert ctrl.set_bone_track_keys(b, ps, qs, [V(1, 1, 1)] * 54, False), b
    finally:
        ctrl.close_bracket(False)
    cmd("AssetCompilingManager.FinishAllCompilation")
    cmd("Editor.AsyncAssetCompilationFinishAll")
    return clip


mat = u.load_asset("/Engine/BasicShapes/BasicShapeMaterial")
for usage in [
    u.MaterialUsage.MATUSAGE_SKELETAL_MESH,
    u.MaterialUsage.MATUSAGE_MORPH_TARGETS,
]:
    u.MaterialEditingLibrary.set_material_usage(mat, usage)
u.MaterialEditingLibrary.recompile_material(mat)
cmd("Editor.AsyncAssetCompilationFinishAll")
for sex, y in [("F", 0), ("M", 1000)]:
    body = actor(u.load_asset("/Game/Shadyport/Pessoas/Rua/SK_Rua_" + sex), y, ["foam"])
    jacket = mesh("SK_Jacket_" + sex)
    coat = actor(jacket, y, ["slate"])
    mask = actor(mesh("SK_Mask_" + sex), y, ["road", "rubber", "slate", "steel", "bag"])
    cmd("AssetCompilingManager.FinishAllCompilation")
    cmd("Editor.AsyncAssetCompilationFinishAll")
    for m in [body, coat, mask]:
        log(
            sex,
            m.get_num_bones(),
            m.get_socket_location("head"),
            m.get_socket_location("hand_l"),
        )
    for m in [coat, mask]:
        m.set_leader_pose_component(body, True, False)

    import json

    poses = {}
    driver = json.loads((out / (sex + "driver.json")).read_text())
    names = [x.get_name() for x in jacket.get_editor_property("morph_targets")]
    log("MORPHS", len(names), names)
    assert set(names) == {"Fit_" + key for key in driver if key != "rest"}, names

    def apply(tr):
        result = weights(tr, driver)
        for label in names:
            k = label.split("Fit_")[-1]
            coat.set_morph_target(label, result.get(k, 0.0))
        coat.set_leader_pose_component(body, True, False)
        return result

    blends = {}
    rawaim = {}

    def snapshot(key):
        tr = {}
        for k in range(body.get_num_bones()):
            bone = body.get_bone_name(k)
            x = body.get_socket_transform(bone, u.RelativeTransformSpace.RTS_COMPONENT)
            tr[str(bone)] = [
                x.translation.to_tuple(),
                x.rotation.to_tuple(),
                x.scale3d.to_tuple(),
            ]
        for m, bone in [
            (mask, "head"),
            (coat, "hand_l"),
            (coat, "hand_r"),
            (coat, "spine_03"),
        ]:
            assert (
                m.get_socket_location(bone) - body.get_socket_location(bone)
            ).length() < 0.001
        if key in ["aim0", "idle0", "jog5", "low18", "fast24"]:
            for label in names:
                coat.set_morph_target(label, 0.0)
            coat.set_leader_pose_component(body, True, False)
            shot(sex + key + "raw", y, 180, 118 if key == "low18" else 135)
        blends[key] = apply(tr)
        if key.startswith("baseline"):
            rawaim[int(key[8:])] = tr
            if key == "baseline0":
                (out / (sex + "baseline.json")).write_text(json.dumps(tr))
            del blends[key]
        else:
            poses[key] = tr
        log(sex, key, tr["head"])

    def save():
        (out / (sex + "poses.json")).write_text(json.dumps(poses))
        (out / (sex + "blends.json")).write_text(json.dumps(blends))

    snapshot("rest")
    shot(sex + "front", y, 180)
    shot(sex + "profile", y, 100, 155 if sex == "F" else 164, 90)
    for name, anim, times in [
        ("idle", "Unarmed/MM_Idle", [0]),
        ("jog", "Unarmed/Jog/MF_Unarmed_Jog_Fwd", [i / 30 for i in range(16)]),
        ("half", "Unarmed/Jog/MF_Unarmed_Jog_Fwd", [(i + 0.5) / 30 for i in range(15)]),
        (
            "quarter",
            "Unarmed/Jog/MF_Unarmed_Jog_Fwd",
            [(i + 0.25) / 30 for i in range(3)] + [(i + 0.75) / 30 for i in range(3)],
        ),
        ("baseline", "Rifle/MF_Rifle_Idle_ADS", [i / 30 for i in range(14)]),
        ("runADS", "Rifle/Jog/MF_Rifle_Jog_Fwd", [0, 0.15, 0.3]),
    ]:
        clip = u.load_asset("/Game/Characters/Mannequins/Anims/" + anim)
        body.set_animation(clip)
        for n, t in enumerate(times):
            body.set_position(t, False)
            body.override_animation_data(clip, False, False, t, 1.0)
            key = name + str(n)
            snapshot(key)
            if n in [0, 5, 10, 15]:
                shot(sex + key, y, 180)
                shot(sex + key + "side", y, 120)
    save()
    test = custom()
    body.set_animation(test)
    for n in list(range(17)) + [18, 20, 24, 28, 32, 36]:
        key = ("turn" if n < 17 else "low" if n == 18 else "fast") + str(n)
        t = n / 30
        body.set_position(t, False)
        body.override_animation_data(test, False, False, t, 1.0)
        snapshot(key)
        if n in [0, 8, 16, 18, 20, 24, 28, 36]:
            shot(
                sex + key,
                y,
                180,
                158 if n < 17 else 94 if n == 18 else 126,
                93 if n < 17 else 240,
            )
            shot(
                sex + key + "side",
                y,
                110,
                150 if n < 17 else 94 if n == 18 else 126,
                125 if n < 17 else 240,
            )
    t = 40 / 30
    body.set_position(t, False)
    body.override_animation_data(test, False, False, t, 1.0)
    snapshot("aim0")
    shot(sex + "aim0", y, 180)
    shot(sex + "aim0side", y, 120)
    for i in range(1, 14):
        t = (40 + i) / 30
        body.set_position(t, False)
        body.override_animation_data(test, False, False, t, 1.0)
        snapshot("aim" + str(i))
    (out / (sex + "rawaim.json")).write_text(json.dumps(rawaim))
    save()
log("DONE")
