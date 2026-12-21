"""Blender background only. Bake a fixed Humanoit appearance onto the Rua rig."""

import json
import re
import sys
from pathlib import Path

import bpy
from mathutils import Matrix

root = Path(__file__).resolve().parents[4]
if not bpy.app.background or not bpy.data.filepath:
    raise RuntimeError("Open a working .blend in background mode")
job = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
if not job.is_relative_to((root / "output").resolve()):
    raise ValueError("Expected project output job")
config = json.loads((job / "job.json").read_text(encoding="utf-8-sig"))
name = config["id"]
rig_id = config["rig"]
if not re.fullmatch("[A-Za-z][A-Za-z0-9_]{0,47}", name) or rig_id not in ("F", "M"):
    raise ValueError("Invalid id or rig")
target = job / ("SK_" + name + ".fbx")
if target.exists():
    raise FileExistsError(target)
bpy.context.scene.frame_set(1)
src = bpy.data.objects["Skeleton"]
before = set(bpy.data.objects)
bpy.ops.import_scene.fbx(
    filepath=str(root / f"Assets/Characters/Models/Street/fbx/SK_Rua_{rig_id}.fbx")
)
(rig,) = [o for o in bpy.data.objects if o not in before and o.type == "ARMATURE"]
if rig.name != "root" or "head" not in rig.data.bones or "head" not in src.data.bones:
    raise ValueError("Unexpected armature or root name collision")
bones = rig.data.bones
bone_names = list(bones.keys())  # Iterating bpy collections yields objects, not names.
parts = []


def space(arm, n):
    m = arm.matrix_world @ arm.data.bones[n].matrix_local
    return Matrix.LocRotScale(m.translation, m.to_quaternion(), None)


def resolve(n):
    b = src.data.bones.get(n)
    while b and b.name not in bones:
        b = b.parent
    return b.name if b else None


dg = bpy.context.evaluated_depsgraph_get()
bpy.ops.object.select_all(action="DESELECT")
for key, mat in [
    ("Fitted body", "Skin"),
    ("Right eye", "Eye_R"),
    ("Left eye", "Eye_L"),
    ("Individual brow hairs", "Brows"),
    ("Articulated lashes", "Lashes"),
    ("Teeth", "Teeth"),
]:
    o = bpy.data.objects[key]
    ev = o.evaluated_get(dg)
    m = bpy.data.meshes.new_from_object(ev, preserve_all_data_layers=True, depsgraph=dg)
    m.transform(ev.matrix_world)
    mapping = [resolve(g.name) for g in o.vertex_groups]
    trans = {
        n: space(rig, n) @ space(src, n).inverted()
        for n in bone_names
        if n in src.data.bones
    }
    weights = []
    for v in m.vertices:
        w = {}
        if mat == "Skin":
            for g in v.groups:
                if g.weight > 0.0001:
                    n = mapping[g.group]
                    if not n:
                        continue
                    w[n] = w.get(n, 0) + g.weight
        if not w and mat == "Skin":
            raise ValueError(f"No mapped weights at {key} vertex {v.index}")
        if not w:
            w = {"head": 1}
        w = dict(sorted(w.items(), key=lambda x: -x[1])[:8])
        total = sum(w.values())
        w = {k: x / total for k, x in w.items()}
        v.co = sum(((trans[n] @ v.co) * p for n, p in w.items()), v.co * 0)
        weights.append(w)
    m.materials.clear()
    m.materials.append(bpy.data.materials.new("UE_" + mat))
    p = bpy.data.objects.new("Fit_" + mat, m)
    bpy.context.scene.collection.objects.link(p)
    p.vertex_groups.clear()
    groups = {n: p.vertex_groups.new(name=n) for n in bone_names}
    for i, w in enumerate(weights):
        for n, x in w.items():
            groups[n].add([i], x, "REPLACE")
    p.select_set(True)
    parts.append(p)
bpy.context.view_layer.objects.active = parts[0]
bpy.ops.object.join()
obj = parts[0]
obj.name = target.stem
obj.data.name = obj.name
obj.modifiers.new("Armature", "ARMATURE").object = rig
obj.parent = rig
obj.matrix_parent_inverse = rig.matrix_world.inverted()
rig.select_set(True)
bpy.context.view_layer.update()
print(
    "FIT",
    obj.dimensions,
    len(obj.data.vertices),
    len(obj.vertex_groups),
    sum(not v.groups for v in obj.data.vertices),
)
print("Head", space(src, "head"), space(rig, "head"))
slots = [m.name for m in obj.data.materials]
if (
    set(slots)
    != {"UE_Skin", "UE_Eye_R", "UE_Eye_L", "UE_Brows", "UE_Lashes", "UE_Teeth"}
    or not obj.data.uv_layers
):
    raise ValueError(f"Check UVs and material names: {slots}")
result = bpy.ops.export_scene.fbx(
    filepath=str(target),
    use_selection=True,
    apply_unit_scale=True,
    axis_forward="-Y",
    axis_up="Z",
    object_types={"ARMATURE", "MESH"},
    use_mesh_modifiers=False,
    mesh_smooth_type="FACE",
    bake_anim=False,
    path_mode="STRIP",
    colors_type="LINEAR",
    use_triangles=True,
    add_leaf_bones=False,
)

if "FINISHED" not in result or not target.stat().st_size:
    raise RuntimeError("FBX export failed")
report = {
    "vertices": len(obj.data.vertices),
    "bones": len(bones),
    "slots": slots,
    "dimensions": list(obj.dimensions),
    "source_head": list(space(src, "head").translation),
    "target_head": list(space(rig, "head").translation),
    "unweighted": sum(not v.groups for v in obj.data.vertices),
}
target.with_suffix(".json").write_text(json.dumps(report, indent=2))
