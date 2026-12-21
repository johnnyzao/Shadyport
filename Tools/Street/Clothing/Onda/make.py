import bpy, sys, numpy as np
from pathlib import Path
from mathutils import Vector
from mathutils.kdtree import KDTree

D = Path(__file__).parent
src = D.parents[1] / "Assets/Characters/Models/Street/fbx"
for s in "FM":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(src / f"SK_Rua_{s}.fbx"), use_anim=False)
    body = next(x for x in bpy.context.scene.objects if x.type == "MESH")
    rig = body.find_armature()
    data = np.load(D / (s + "plate.npz"))
    name = "SK_Onda_" + s
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(data["p"] / 100, [], data["f"])
    mesh.update()
    o = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(o)
    for label, col, metal, rough in [
        ("Patina", (0.295, 0.125, 0.032, 1), 0.78, 0.41),
        ("Gold", (0.82, 0.435, 0.115, 1), 0.86, 0.28),
        ("Indigo", (0.009, 0.015, 0.037, 1), 0, 0.76),
    ]:
        m = bpy.data.materials.new(label)
        m.diffuse_color = col
        m.metallic = metal
        m.roughness = rough
        m.use_nodes = True
        bs = m.node_tree.nodes.get("Principled BSDF")
        for key, val in [
            ("Base Color", col),
            ("Metallic", metal),
            ("Roughness", rough),
        ]:
            bs.inputs[key].default_value = val
        mesh.materials.append(m)
    uv = mesh.uv_layers.new(name="Local")
    for face, mid in zip(mesh.polygons, data["mat"]):
        face.material_index = int(mid)
        face.use_smooth = True
    tex = data["uv"]
    for i, l in enumerate(mesh.loops):
        uv.data[i].uv = tex[l.vertex_index]
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(
        angle_limit=1.15, island_margin=0.002, scale_to_bounds=True
    )
    bpy.ops.object.mode_set(mode="OBJECT")
    o.parent = rig
    o.matrix_parent_inverse = rig.matrix_world.inverted()
    o.modifiers.new("Rua", "ARMATURE").object = rig
    o.vertex_groups.new(name="head").add(list(range(len(mesh.vertices))), 1, "REPLACE")

    def coords(buf):
        a = np.empty(3 * len(buf), dtype="f")
        buf.foreach_get("co", a)
        return a.reshape(-1, 3).astype(float)

    basis = coords(body.data.vertices)
    mat = np.array(body.matrix_world)
    world = basis @ mat[:3, :3].T + mat[:3, 3]
    tree = KDTree(len(world))
    skin = np.load(D / (s + ".npz"))["mat"]
    for i in np.where((skin == 0) & (world[:, 2] > 1.44))[0]:
        tree.insert(world[i], int(i))
    tree.balance()
    p = data["p"] / 100
    nn = [tree.find_n(x, 24) for x in p]
    idx = np.array([[i for _, i, _ in row] for row in nn])
    dist = np.array([[d for _, _, d in row] for row in nn])
    weights = 1 / (0.00018 + dist**2)
    weights /= weights.sum(1)[:, None]
    o.shape_key_add(name="Basis")
    for key in body.data.shape_keys.key_blocks[1:]:
        if not key.name.startswith(("Corpo_", "Cara_")):
            continue
        delta = (coords(key.data) - basis) @ mat[:3, :3].T
        offset = (delta[idx] * weights[:, :, None]).sum(1)
        if abs(offset).max() < 1e-6:
            continue
        k = o.shape_key_add(name=key.name, from_mix=False)
        k.data.foreach_set("co", np.ascontiguousarray(p + offset, dtype="f").ravel())
    print(
        name,
        len(mesh.polygons),
        [k.name for k in o.data.shape_keys.key_blocks],
        o.dimensions[:],
        flush=True,
    )
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig
    bpy.context.view_layer.update()
    bpy.ops.export_scene.fbx(
        filepath=str(D / (name + ".fbx")),
        use_selection=True,
        object_types={"ARMATURE", "MESH"},
        add_leaf_bones=False,
        bake_anim=False,
        use_mesh_modifiers=False,
        mesh_smooth_type="FACE",
        apply_unit_scale=True,
    )
    for m, c in zip(
        body.data.materials,
        [
            (0.24, 0.19, 0.16, 1),
            (0.8, 0.8, 0.75, 1),
            (0.055, 0.032, 0.019, 1),
            (0.025, 0.01, 0.005, 1),
            (0.8, 0.8, 0.7, 1),
        ],
    ):
        m.diffuse_color = c
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = 560
    scene.render.resolution_y = 620
    scene.render.resolution_percentage = 100
    sh = scene.display.shading
    sh.light = "STUDIO"
    sh.color_type = "MATERIAL"
    sh.show_cavity = True
    sh.cavity_type = "BOTH"
    sh.show_object_outline = False
    sh.show_specular_highlight = True
    scene.display.render_aa = "8"
    cam = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = 0.294
    z = 1.61 if s == "F" else 1.70
    for view, x, y in [("front", 0, -1), ("angle", 0.87, -0.57), ("back", 0.33, 1)]:
        cam.location = (x, y, z)
        cam.rotation_euler = (
            (Vector((0, -0.03, z)) - cam.location).to_track_quat("-Z", "Y").to_euler()
        )
        scene.render.filepath = str(D / (s + view + ".png"))
        bpy.ops.render.render(write_still=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(D / (name + ".blend")))
