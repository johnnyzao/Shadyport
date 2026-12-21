"""Blender background step. Add Rua physique and face deltas without editing fit sources."""

from pathlib import Path
import bpy
import numpy as np
from mathutils.kdtree import KDTree
import sys

src, dest = map(lambda x: Path(x).resolve(), sys.argv[sys.argv.index("--") + 1 :])


def read(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path), use_anim=False)
    return next(o for o in bpy.data.objects if o.type == "MESH")


def coords(data):
    a = np.empty(3 * len(data), dtype="f")
    data.foreach_get("co", a)
    return a.reshape(-1, 3).astype(float)


for sex in "FM":
    body = read(src / f"SK_Rua_{sex}.fbx")
    basis = coords(body.data.vertices)
    transform = np.asarray(body.matrix_world)
    world = basis @ transform[:3, :3].T + transform[:3, 3]
    tree = KDTree(len(world))
    for i, x in enumerate(world):
        tree.insert(x, i)
    tree.balance()
    shapes = {
        key.name: (coords(key.data) - basis) @ transform[:3, :3].T
        for key in body.data.shape_keys.key_blocks[1:]
    }
    for piece in ("Jacket", "Mask"):
        name = f"SK_{piece}_{sex}"
        obj = read(src / "Clothing" / (name + ".fbx"))
        p = coords(obj.data.vertices)
        mat = np.asarray(obj.matrix_world)
        q = p @ mat[:3, :3].T + mat[:3, 3]
        nn = [tree.find_n(x, 24) for x in q]
        ids = np.array([[i for _, i, _ in row] for row in nn])
        dist = np.array([[d for _, _, d in row] for row in nn])
        weights = 1 / (0.0001 + dist * dist)
        weights /= weights.sum(1)[:, None]
        print(
            "FIT_TRANSFER",
            name,
            len(p),
            np.percentile(dist[:, 0], [50, 99, 100]),
            flush=True,
        )
        if not obj.data.shape_keys:
            obj.shape_key_add(name="Basis")
        for label, delta in shapes.items():
            if piece == "Jacket" and label.startswith("Cara_"):
                continue
            move = (delta[ids] * weights[:, :, None]).sum(1) @ np.linalg.inv(
                mat[:3, :3]
            ).T
            if np.max(np.abs(move)) < 1e-7:
                continue
            key = obj.shape_key_add(name=label, from_mix=False)
            key.data.foreach_set(
                "co", np.ascontiguousarray(p + move, dtype="f").ravel()
            )
        if piece == "Jacket":
            # Pose-specific residuals for the last two physique options.
            types = ("strong", "curvy") if sex == "F" else ("bulky", "heavy")
            for tag, kind in zip(("AdjustA_", "AdjustB_"), types):
                table = np.load(src / "Clothing" / (sex + kind + ".npz"))
                assert np.allclose(q * [100, -100, 100], table["p"], atol=0.001)
                for pose in table.files:
                    if pose == "p":
                        continue
                    move = (table[pose] * [0.01, -0.01, 0.01]) @ np.linalg.inv(
                        mat[:3, :3]
                    ).T
                    key = obj.shape_key_add(name=tag + pose, from_mix=False)
                    key.data.foreach_set(
                        "co", np.ascontiguousarray(p + move, dtype="f").ravel()
                    )
        assert obj.data.uv_layers.active
        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        obj.find_armature().select_set(True)
        bpy.context.view_layer.objects.active = obj.find_armature()
        bpy.context.view_layer.update()
        assert "FINISHED" in bpy.ops.export_scene.fbx(
            filepath=str(dest / (name + ".fbx")),
            use_selection=True,
            object_types={"ARMATURE", "MESH"},
            add_leaf_bones=False,
            bake_anim=False,
            use_mesh_modifiers=False,
            mesh_smooth_type="FACE",
            apply_unit_scale=True,
        )
