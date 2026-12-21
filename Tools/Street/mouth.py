"""Morph "Mouth" (slightly open mouth) for the street characters, beards and Raven.

blender -b --factory-startup --python-exit-code 1 -P Tools/Street/mouth.py -- <Assets/Characters/Models/Street/fbx> <out> [Raven Fit 12.blend]

For Raven, first run add_mouth.py with SHADYPORT_MOUTH_DUMP=1.

Only computes: writes <mesh>.json with index, rest position and displacement (cm, Unreal axes) of the vertices that move and an
image per face. add_mouth.py adds the morph to the game meshes without reimporting them. The jaw rotates around the axis between the
ears. The weight is solved over the mesh (harmonic), so the lip gap separates them and the cheeks stretch without creasing.
"""
import json
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector
from mathutils.kdtree import KDTree

args = sys.argv[sys.argv.index("--") + 1:]
SRC, OUT = Path(args[0]), Path(args[1])
RAVEN = args[2] if len(args) > 2 else None
OUT.mkdir(parents=True, exist_ok=True)
ANGLE = 9.0  # jaw degrees with the morph at 1
SKIN = 56742  # skin vertices, identical and in the same order across the three heads
SOCKET = (54, 2980)


def coords(obj, key=None):
    data = (obj.data.shape_keys.key_blocks[key].data if key else obj.data.vertices)
    co = np.empty(len(data) * 3)
    data.foreach_get("co", co)
    m = np.array(obj.matrix_world)
    return co.reshape(-1, 3) @ m[:3, :3].T + m[:3, 3]


def edges(obj):
    e = np.empty(len(obj.data.edges) * 2, int)
    obj.data.edges.foreach_get("vertices", e)
    return e.reshape(-1, 2)


def islands(n, e):
    label = np.arange(n)
    while True:
        low = np.minimum(label[e[:, 0]], label[e[:, 1]])
        new = label.copy()
        np.minimum.at(new, e[:, 0], low)
        np.minimum.at(new, e[:, 1], low)
        new = new[new]
        if (new == label).all():
            return label
        label = new


def load(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    return next(o for o in bpy.data.objects if o.type == "MESH")


def solve(co, e):
    """Jaw weight per vertex of the base man's skin (0 head, 1 jaw)."""
    e = e[(e < SKIN).all(1)]
    # UV seams: vertices at the same position are the same point.
    _, weld = np.unique(np.round(co[:SKIN], 6), axis=0, return_inverse=True)
    weld = weld.reshape(-1)
    count = weld.max() + 1
    point = np.zeros((count, 3))
    point[weld] = co[:SKIN]
    label = islands(SKIN, e)
    inside = np.zeros(count, bool)
    for root in SOCKET:
        inside[weld[label == label[root]]] = True
    pair = np.unique(np.sort(weld[e], 1), axis=0)
    pair = pair[pair[:, 0] != pair[:, 1]]
    x, y, z = point.T
    ax = np.abs(x)
    fixed = np.full(count, np.nan)
    out = ~inside
    # Line descending from the corner of the mouth (z 1.638) to the ear: above it stays with the head.
    rise = 1.638 + np.clip((ax - .027) / .045, 0, 1) * .030
    fixed[out & (z > rise + .016)] = 0
    fixed[out & (ax < .020) & (z > 1.6415) & (y < -.105)] = 0
    # Neck and nape.
    fixed[out & (z < 1.572)] = 0
    fixed[out & (y > -.030)] = 0
    # Chin and base of the lower lip.
    fixed[out & (y < -.085) & (ax < .034) & (z < 1.628) & (z > 1.594)] = 1
    # Mouth lining: palate with the head, floor with the jaw, throat fixed.
    fixed[inside & (z > 1.655)] = 0
    fixed[inside & (z < 1.627) & (y < -.075)] = 1
    fixed[inside & (y > -.052)] = 0
    free = np.isnan(fixed)
    near = free.copy()
    near[pair[free[pair[:, 0]], 1]] = near[pair[free[pair[:, 1]], 0]] = True
    pair = pair[near[pair].all(1) & free[pair].any(1)]
    length = np.linalg.norm(point[pair[:, 0]] - point[pair[:, 1]], axis=1)
    k = 1 / np.maximum(length, 1e-4)
    w = np.where(free, .5, fixed)
    total = np.zeros(count)
    np.add.at(total, pair[:, 0], k)
    np.add.at(total, pair[:, 1], k)
    total = np.maximum(total, 1e-12)
    # Conjugate gradient with diagonal preconditioner.
    def lap(v):
        r = total * v
        np.subtract.at(r, pair[:, 0], k * v[pair[:, 1]])
        np.subtract.at(r, pair[:, 1], k * v[pair[:, 0]])
        return np.where(free, r, 0)
    r = -lap(w)
    d = q = r / total
    rq = r @ q
    for _ in range(3000):
        a = lap(d)
        step = rq / (d @ a)
        w = w + step * d
        r = r - step * a
        q = r / total
        new = r @ q
        if new < 1e-14:
            break
        d, rq = q + new / rq * d, new
    w = np.clip(w, 0, 1)
    w = w * w * (3 - 2 * w)
    return w[weld]


def open_mouth(co, w, axis, degrees=ANGLE):
    a = np.radians(degrees) * w
    y, z = co[:, 1] - axis[0], co[:, 2] - axis[1]
    # +X towards the left of the face: the chin (negative y) drops and recedes.
    out = co.copy()
    out[:, 1] = axis[0] + y * np.cos(a) - z * np.sin(a)
    out[:, 2] = axis[1] + y * np.sin(a) + z * np.cos(a)
    return out


def teeth_weight(co, label, mouth_z, back):
    """Teeth: each part follows its arch. The tongue loosens towards the throat."""
    w = np.zeros(len(co))
    for root in np.unique(label):
        s = label == root
        p = co[s]
        if p[:, 2].min() < mouth_z - .024:  # tongue and throat
            w[s] = np.clip((back - p[:, 1]) / .022, 0, 1)
        elif p[:, 2].mean() < mouth_z:
            w[s] = 1
    return w


def save(name, rest, opened):
    d = opened - rest
    keep = np.linalg.norm(d, axis=1) > 1e-5
    flip = np.array([100, -100, 100])
    (OUT / f"{name}.json").write_text(json.dumps(dict(
        count=len(rest), index=np.flatnonzero(keep).tolist(), rest=(rest[keep] * flip).round(4).tolist(), delta=(d[keep] * flip).round(4).tolist())))
    print("MOUTH", name, int(keep.sum()), "max_cm", round(float(np.linalg.norm(d, axis=1).max()) * 100, 2))


def picture(obj, positions, name, z):
    inv = np.linalg.inv(np.array(obj.matrix_world))
    if obj.data.shape_keys:
        obj.shape_key_clear()
    obj.data.vertices.foreach_set("co", (positions @ inv[:3, :3].T + inv[:3, 3]).reshape(-1))
    obj.data.update()
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_WORKBENCH"
    sc.display.shading.show_cavity = True
    sc.display.shading.color_type = "MATERIAL"
    for m in obj.data.materials:
        m.diffuse_color = {"Dentes": (.9, .85, .75, 1), "Olhos": (.9, .9, .9, 1)}.get(m.name, (.55, .36, .27, 1))
    sc.render.resolution_x = sc.render.resolution_y = 420
    if not sc.camera:
        sc.camera = bpy.data.objects.new("c", bpy.data.cameras.new("c"))
        sc.collection.objects.link(sc.camera)
        sc.camera.data.lens, sc.camera.data.clip_start = 85, .01
    for i, (x, y) in enumerate(((0, -.6), (.42, -.42))):
        sc.camera.location = (x, y, z + .02)
        sc.camera.rotation_euler = (Vector((0, -.08, z)) - sc.camera.location).to_track_quat("-Z", "Y").to_euler()
        sc.render.filepath = str(OUT / f"{name}_{i}.png")
        bpy.ops.render.render(write_still=True)


man = load(SRC / "SK_Street_M.fbx")
base = coords(man)
weight = solve(base, edges(man))
# Reference vertices on the man's mesh, to find the same points on the other faces.
def pick(p):
    return int(np.argmin(np.linalg.norm(base[:SKIN] - np.array(p), axis=1)))
HINGE = pick((.075, -.018, 1.680))
LIP = pick((0, -.137, 1.636))
print("REF hinge", base[HINGE].round(4), "lip", base[LIP].round(4))


def head(name, obj, skin_co, all_co, e, faces=()):
    axis = (skin_co[HINGE, 1], skin_co[HINGE, 2])
    lip = skin_co[LIP, 2]
    w = np.zeros(len(all_co))
    w[:SKIN] = weight
    if len(all_co) > SKIN:
        label = islands(len(all_co), e)
        tail = np.arange(len(all_co)) >= SKIN
        slot = np.zeros(len(all_co), bool)
        index = [m.name for m in obj.data.materials].index("Dentes")
        for f in obj.data.polygons:
            if f.material_index == index:
                slot[list(f.vertices)] = True
        slot &= tail
        w[slot] = teeth_weight(all_co[slot], label[slot], lip + .002, skin_co[LIP, 1] + .078)
    opened = open_mouth(all_co, w, axis)
    save(name, all_co, opened)
    delta = opened - all_co
    shapes = [(k, coords(obj, k) - all_co) for k in faces]
    picture(obj, opened, name, lip)
    for k, d in shapes:
        picture(obj, all_co + d + delta, f"{name}_{k}", lip)
    return axis


axis = head("SK_Street_M", man, base, base, edges(man),
            [k.name for k in man.data.shape_keys.key_blocks if k.name.startswith("Cara_")])
tree = KDTree(SKIN)
outer = islands(SKIN, edges(man)[(edges(man) < SKIN).all(1)])
for i in np.flatnonzero((outer == outer[0]) & (base[:SKIN, 2] > 1.5)):
    tree.insert(Vector(base[i]), int(i))
tree.balance()
for path in sorted(SRC.glob("SK_Beard_*.fbx")):
    beard = load(path)
    co = coords(beard)
    w = np.zeros(len(co))
    for i, p in enumerate(co):
        hit = tree.find_n(Vector(p), 4)
        k = np.array([1 / (h[2] + 1e-5) for h in hit])
        w[i] = (k * weight[[h[1] for h in hit]]).sum() / k.sum()
    save(path.stem, co, open_mouth(co, w, axis))

if RAVEN:
    # Read-only: body and teeth at rest, on frame 1.
    bpy.ops.wm.open_mainfile(filepath=RAVEN)
    bpy.context.scene.frame_set(1)
    body, teeth = bpy.data.objects["Fitted body"], bpy.data.objects["Teeth"]
    co = coords(body)
    assert len(co) == SKIN
    axis = (co[HINGE, 1], co[HINGE, 2])
    ivory = coords(teeth)
    # The Unreal mesh sits 3 cm above Blender. add_mouth.py writes the real positions, in the same order.
    middle = np.empty((0, 3))  # eyes, eyebrows and eyelashes, between the skin and the teeth
    real = OUT / "SK_Fit12.rest"
    if real.is_file():
        points = np.fromfile(real, "<f4").reshape(-1, 3) * [.01, -.01, .01]
        lift = points[-1] - ivory[-1]
        assert np.abs(points[-len(ivory):] - ivory - lift).max() < 1e-4
        co, middle, ivory = points[:SKIN], points[SKIN:-len(ivory)], points[-len(ivory):]
        axis = (co[HINGE, 1], co[HINGE, 2])
    w = teeth_weight(ivory, islands(len(ivory), edges(teeth)), co[LIP, 2] + .002, co[LIP, 1] + .078)
    rest, w = np.concatenate([co, middle, ivory]), np.concatenate([weight, np.zeros(len(middle)), w])
    save("SK_Fit12", rest, open_mouth(rest, w, axis))
    print("REF raven hinge", co[HINGE].round(4), "lip", co[LIP].round(4), "z", co[:, 2].min().round(3), co[:, 2].max().round(3))
    for o in bpy.data.objects:
        o.hide_render = o not in (body, teeth)
    for m in body.modifiers:
        m.show_render = False
    bpy.context.scene.camera = None
    inv = np.linalg.inv(np.array(teeth.matrix_world))
    q = open_mouth(ivory, w[-len(ivory):], axis)
    teeth.data.vertices.foreach_set("co", (q @ inv[:3, :3].T + inv[:3, 3]).reshape(-1))
    teeth.data.update()
    picture(body, open_mouth(co, weight, axis), "Raven", co[LIP, 2])
