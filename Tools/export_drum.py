"""Peças da entrada Tambor. Na raiz do Shadyport: blender -b -P Tools/export_drum.py"""
import json
import math
import random
from pathlib import Path

import bpy
from mathutils import Matrix

FOLDER = Path(__file__).resolve().parents[1] / "Assets/Interface/Menu/Drum"
bpy.ops.wm.read_factory_settings(use_empty=True)
SCENE = bpy.context.scene.collection
MATERIALS = {}


def material(label):
    return MATERIALS.setdefault(label, bpy.data.materials.get(label) or bpy.data.materials.new(label))


def geometry(v, f, m, uv=None, soft=False):
    k = bpy.data.meshes.new("m")
    k.from_pydata(v, [], f)
    k.materials.append(material(m))
    layer = k.uv_layers.new(name="UVMap")
    if uv:
        for l in k.loops:
            layer.data[l.index].uv = uv(k.vertices[l.vertex_index].co)
    for p in k.polygons:
        p.use_smooth = soft
    o = bpy.data.objects.new("o", k)
    SCENE.objects.link(o)
    return o


def lathe(profile, m, n=48):
    """Roda o perfil [(raio, y)] em torno de Y."""
    v = [(r * math.cos(2 * math.pi * i / n), y, r * math.sin(2 * math.pi * i / n)) for r, y in profile for i in range(n)]
    f = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i)
         for j in range(len(profile) - 1) for i in range(n)]
    o = geometry(v, f, m, soft=True)
    e = o.modifiers.new("e", "EDGE_SPLIT")
    e.split_angle = math.radians(40)
    return o


def box(s, m, b):
    x, y, z = (q / 2 for q in s)
    o = geometry([(i * x, j * y, k * z) for i in (-1, 1) for j in (-1, 1) for k in (-1, 1)],
              [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], m, soft=True)
    q = o.modifiers.new("b", "BEVEL")
    q.width, q.segments = b, 3
    o.modifiers.new("w", "WEIGHTED_NORMAL")
    return o


def export(label, parts, normais=False):
    bpy.context.view_layer.update()
    graph = bpy.context.evaluated_depsgraph_get()
    bpy.ops.object.select_all(action="DESELECT")
    joints = []
    for o in parts:
        k = bpy.data.meshes.new_from_object(o.evaluated_get(graph), preserve_all_data_layers=True, depsgraph=graph)
        # Frente para -X, direita para +Y e altura em Z depois da importação no Unreal.
        k.transform(Matrix.Rotation(-math.pi / 2, 4, "Z") @ o.matrix_world)
        if not k.uv_layers:
            k.uv_layers.new(name="UVMap")
        n = bpy.data.objects.new(label, k)
        SCENE.objects.link(n)
        joints.append(n)
    for o in parts:
        bpy.data.objects.remove(o)
    for n in joints:
        n.select_set(True)
    bpy.context.view_layer.objects.active = joints[0]
    if len(joints) > 1:
        bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active
    if normais:
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.mesh.normals_make_consistent(inside=False)
        bpy.ops.object.mode_set(mode="OBJECT")
    o.name = label
    bpy.ops.export_scene.fbx(filepath=str(FOLDER / f"{label}.fbx"), use_selection=True, object_types={"MESH"},
                             mesh_smooth_type="FACE", use_tspace=False, bake_anim=False, use_triangles=True)
    print("FBX", label, len(o.data.polygons), [m.name for m in o.data.materials], [round(x, 2) for x in o.dimensions])
    bpy.data.objects.remove(o)


# Moeda de raio 1
parts = [lathe([(0, .1), (.9, .1), (.93, .13), (1.02, .13), (1.06, .09), (1.06, -.09), (1.02, -.13), (.93, -.13),
                (.91, -.1), (0, -.1)], "ouro", 72)]
for s in (-1, 1):
    v = [(.93 * math.cos(a), s * .105, .93 * math.sin(a)) for a in (2 * math.pi * i / 72 for i in range(72))]
    parts.append(geometry(v, [tuple(range(72)) if s < 0 else tuple(reversed(range(72)))], "cara",
                       lambda c, s=s: (.5 - s * c.x / .93 * .482, .5 + c.z / .93 * .482)))
export("SM_Moeda", parts)

# Tambor de oito câmaras
N, RT = 8, 1.28
parts = [lathe([(.62, .5), (1.82, .5), (1.9, .42), (1.9, -.12), (1.82, -.2), (.95, -.2), (.9, -.14), (.62, -.14)],
               "aco", 96)]
for i in range(N):
    a = math.pi / 2 - 2 * math.pi * i / N
    for profile, m in (([(0, -.205), (.31, -.205)], "preto"),
                      ([(.3, -.2), (.31, -.225), (.35, -.225), (.36, -.2)], "latao")):
        o = lathe(profile, m, 32)
        o.location = (RT * math.cos(a), 0, RT * math.sin(a))
        parts.append(o)
    o = box((.16, .5, .3), "preto", .05)
    o.location = (1.86 * math.cos(a + math.pi / N), .14, 1.86 * math.sin(a + math.pi / N))
    o.rotation_euler = (0, -(a + math.pi / N), 0)
    parts.append(o)
export("SM_Tambor", parts, True)

export("SM_Bala", [
    lathe([(0, 0), (.2, 0), (.22, .02), (.22, .06), (.18, .08), (.18, .12), (.21, .15), (.21, .95), (.2, 1)], "latao", 28),
    lathe([(.2, .98), (.2, 1.1), (.17, 1.3), (.1, 1.46), (0, 1.53)], "cobre", 28)], True)

for i, curve in enumerate((-.3, .12, .34)):
    s, h, n = .5, .5 * .449, 12
    v = []
    for j in range(n + 1):
        x = j / n - .5
        base = curve * s * (x * x * 4 - .4)
        v += [(x * s, base + curve * .25 * s * math.sin(x * 9), -h / 2),
              (x * s, base + curve * .25 * s * math.sin(x * 9 + .8), h / 2)]
    export(f"SM_Nota{i}", [geometry(v, [(2 * j, 2 * j + 2, 2 * j + 3, 2 * j + 1) for j in range(n)], "nota",
                                   lambda c: (c.x / s + .5, c.z / h + .5), True)])

fate = random.Random(4)
v = [(0, 0, 0)]
for i in range(18):
    a, q = 2 * math.pi * i / 18, (1 if i % 2 else .34) * (.7 + .5 * fate.random())
    v.append((q * math.cos(a), 0, q * math.sin(a)))
export("SM_Clarao", [geometry(v, [(0, i, i % 18 + 1) for i in range(1, 19)], "fogo")])
export("SM_Fundo", [geometry([(-40, 5, -25), (40, 5, -25), (40, 5, 25), (-40, 5, 25)], [(0, 1, 2, 3)], "parede")])

record = json.loads((FOLDER / "letters.json").read_text())
K = 5.28 / record["w"]
for i, letter in enumerate(record["letras"]):
    xs = [p[0] for c in letter[0][1] for p in c]
    cx, parts = (min(xs) + max(xs)) / 2, []
    for paper, outlines in letter:
        cu = bpy.data.curves.new("c", "CURVE")
        cu.dimensions, cu.fill_mode = "2D", "BOTH"
        ink = paper == "ink"
        cu.extrude, cu.bevel_depth, cu.offset = (.1, .008, -.008) if ink else (.085, 0, 0)
        cu.bevel_resolution = 2
        for c in outlines:
            s = cu.splines.new("POLY")
            s.points.add(len(c) - 1)
            s.use_cyclic_u = True
            for q, p in zip(s.points, c):
                q.co = ((p[0] - cx) * K, (344 - p[1]) * K, 0, 1)
        cu.materials.append(material("sal" if ink else "sol"))
        o = bpy.data.objects.new("l", cu)
        SCENE.objects.link(o)
        o.rotation_euler = (math.pi / 2, 0, 0)
        o.location = (0, .11 if ink else .085, 0)
        parts.append(o)
    export(f"SM_Letra{i}", parts)
