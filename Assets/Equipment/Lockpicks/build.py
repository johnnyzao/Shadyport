"""Pick, tension wrench and broken pick from Concept.png. blender -b --factory-startup -P build.py -- <render folder>"""
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import layout as L

OUT = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
OUT.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
mat = bpy.data.materials.new("Lockpick")
mat.use_nodes = True
nodes, links = mat.node_tree.nodes, mat.node_tree.links
bsdf = next(n for n in nodes if n.type == "BSDF_PRINCIPLED")


def image(name, data):
    n = nodes.new("ShaderNodeTexImage")
    n.image = bpy.data.images.load(str(HERE / f"T_Lockpick_{name}.png"))
    if data: n.image.colorspace_settings.name = "Non-Color"
    return n


links.new(image("BaseColor", False).outputs[0], bsdf.inputs["Base Color"])
normal = nodes.new("ShaderNodeNormalMap")
links.new(image("Normal", True).outputs[0], normal.inputs["Color"])
links.new(normal.outputs[0], bsdf.inputs["Normal"])
split = nodes.new("ShaderNodeSeparateColor")
links.new(image("ORM", True).outputs[0], split.inputs[0])
links.new(split.outputs[1], bsdf.inputs["Roughness"])
links.new(split.outputs[2], bsdf.inputs["Metallic"])


def rounded(z0, z1, half, corner, steps=5):
    """Outline as (z, y), with the same number of points whatever the size."""
    pts = []
    for cz, cy, a0 in ((z1 - corner, half - corner, 0), (z0 + corner, half - corner, 90), (z0 + corner, corner - half, 180), (z1 - corner, corner - half, 270)):
        for i in range(steps + 1):
            a = math.radians(a0 + 90 * i / steps)
            pts.append((cz + corner * math.cos(a), cy + corner * math.sin(a)))
    return pts


class Mesh:
    def __init__(s):
        s.bm = bmesh.new()
        s.uv = s.bm.loops.layers.uv.new("UVMap")
    def ring(s, pts, x): return [s.bm.verts.new((x / 100, y / 100, z / 100)) for z, y in pts]
    def face(s, vs, uvs):
        # Some rings meet in one point.
        f = s.bm.faces.new(vs)
        for l, t in zip(f.loops, uvs): l[s.uv].uv = t
    def flat(s, area):
        # The other side is mirrored in Y so both read the same way.
        return lambda v, side: L.uv(area, v.co.z * 100, v.co.y * 100 * side)
    def bridge(s, a, b, at):
        for i in range(len(a)):
            j = (i + 1) % len(a)
            vs = [a[i], a[j], b[j], b[i]]
            s.face(vs, [at(v) for v in vs])
    def wall(s, a, b, box):
        """The side, unrolled into a strip in two halves."""
        left, top, width, tall = box
        n = len(a)
        steps = [0]
        for i in range(n): steps.append(steps[-1] + (a[(i + 1) % n].co - a[i].co).length)
        u = lambda d: (left + width * abs((d / steps[-1] * 2) - (1 if d / steps[-1] * 2 > 1.0001 else 0))) / L.SIZE
        for i in range(n):
            j = (i + 1) % n
            half = 1 if steps[i] / steps[-1] >= .4999 else 0
            t = [(left + width * min(max(d / steps[-1] * 2 - half, 0), 1)) / L.SIZE for d in (steps[i], steps[i + 1])]
            lo, hi = 1 - (top + tall) / L.SIZE, 1 - top / L.SIZE
            s.face([a[i], a[j], b[j], b[i]], [(t[0], lo), (t[1], lo), (t[1], hi), (t[0], hi)])

    def handle(s):
        outer, inner = rounded(L.Z0, L.Z1, L.HALF, L.CORNER), rounded(L.Z0 + L.BEVEL, L.Z1 - L.BEVEL, L.HALF - L.BEVEL, L.CORNER - L.BEVEL)
        z0, z1, half, corner, deep = L.PANEL
        sides = {}
        for side, area in ((1, "front"), (-1, "back")):
            at = lambda v, side=side, area=area: L.uv(area, v.co.z * 100, v.co.y * 100 * side)
            # Two steps make the bevel round.
            k = L.BEVEL * .29
            rings = [s.ring(outer, side * (L.THICK - L.BEVEL)), s.ring(rounded(L.Z0 + k, L.Z1 - k, L.HALF - k, L.CORNER - k), side * (L.THICK - k)), s.ring(inner, side * L.THICK),
                     s.ring(rounded(z0, z1, half, corner), side * L.THICK), s.ring(rounded(z0 + .03, z1 - .03, half - .03, corner - .03), side * (L.THICK - deep))]
            for a, b in zip(rings, rings[1:]): s.bridge(a, b, at)
            s.face(rings[-1], [at(v) for v in rings[-1]])
            sides[side] = rings[0]
            for z in L.RIVETS:
                cx, cy, r = L.RIVET
                last = None
                for q, h in ((1, -.02), (1, .35), (.86, .72), (.5, .95)):
                    pts = [(z + L.RIVET_R * q * math.cos(a), L.RIVET_R * q * math.sin(a)) for a in (2 * math.pi * i / 14 for i in range(14))]
                    now = s.ring(pts, side * (L.THICK + L.RIVET_H * h))
                    to = lambda v, z=z: ((cx + r * .98 * (v.co.z * 100 - z) / L.RIVET_R) / L.SIZE, 1 - (cy - r * .98 * side * v.co.y * 100 / L.RIVET_R) / L.SIZE)
                    if last: s.bridge(last, now, to)
                    last = now
                s.face(last, [to(v) for v in last])
        s.wall(sides[-1], sides[1], L.STRIP)

    def blade(s, line, area, broken=False):
        """line: (z, y, half width) from the handle to the tip."""
        left, right = [], []
        for i, (z, y, w) in enumerate(line):
            a, b = line[max(i - 1, 0)], line[min(i + 1, len(line) - 1)]
            d = Vector((b[0] - a[0], b[1] - a[1])).normalized()
            left.append((z - d.y * w, y + d.x * w)); right.append((z + d.y * w, y - d.x * w))
        if broken:
            # Snapped steel: a slanted, uneven end.
            left[-1] = (left[-1][0] + .16, left[-1][1]); right[-1] = (right[-1][0] - .10, right[-1][1])
        # The flats are a little narrower than the middle, so the edge catches the light.
        k = .82
        sides = {}
        for side in (1, -1):
            pts = [[((a[0] + b[0]) / 2 + (p[0] - (a[0] + b[0]) / 2) * k, (a[1] + b[1]) / 2 + (p[1] - (a[1] + b[1]) / 2) * k) for p in (a, b)] for a, b in zip(left, right)]
            top = [s.ring(p, side * L.BLADE) for p in pts]
            rim = [s.ring(p, side * L.BLADE * .55) for p in zip(left, right)]
            at = lambda v: L.uv(area, v.co.z * 100, v.co.y * 100)
            for i in range(len(line) - 1):
                s.face([top[i][0], top[i][1], top[i + 1][1], top[i + 1][0]], [at(v) for v in (top[i][0], top[i][1], top[i + 1][1], top[i + 1][0])])
                for e in (0, 1):
                    vs = [top[i][e], rim[i][e], rim[i + 1][e], top[i + 1][e]]
                    s.face(vs, [at(v) for v in vs])
            for i in (0, len(line) - 1):
                vs = [top[i][0], top[i][1], rim[i][1], rim[i][0]]
                s.face(vs, [at(v) for v in vs])
            sides[side] = [r[0] for r in rim] + [r[1] for r in reversed(rim)]
        s.wall(sides[-1], sides[1], L.EDGE)

    def done(s, name):
        bmesh.ops.recalc_face_normals(s.bm, faces=s.bm.faces)
        bmesh.ops.triangulate(s.bm, faces=s.bm.faces)
        me = bpy.data.meshes.new(name)
        s.bm.to_mesh(me)
        me.materials.append(mat)
        me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
        me.set_sharp_from_angle(angle=math.radians(42))
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        print("LOCKPICK", name, "triangles", len(me.polygons), "size", [round(x * 100, 2) for x in ob.dimensions])
        return ob


def bend(points, count):
    """Even points on a Catmull-Rom curve through (z, y, half width)."""
    P = [Vector(p) for p in points]
    P = [2 * P[0] - P[1], *P, 2 * P[-1] - P[-2]]
    out = []
    for i in range(count):
        t = i / (count - 1) * (len(P) - 3)
        j = min(int(t), len(P) - 4)
        t -= j
        a, b, c, d = P[j:j + 4]
        out.append(tuple(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)))
    return out


ROOT = [(4.7, 0, .34), (4.2, 0, .32), (3.0, .02, .24), (1.6, .03, .165)]
SHANK = bend([(4.2, 0, .32), (3.0, .02, .235), (1.6, .03, .165), (.5, .01, .13), (0, .02, .12)], 13)
PICK = ROOT[:1] + SHANK[:-2] + bend([(.25, .0, .122), (-.1, .10, .11), (-.38, .20, .105), (-.78, -.05, .10), (-1.17, .20, .095), (-1.56, -.05, .09), (-1.95, .18, .085), (-2.35, -.04, .08),
                                     (-2.7, .06, .07), (-2.92, .27, .035)], 42)
HOOK = ROOT[:1] + SHANK[:-1] + bend([(0, .02, .12), (-1.0, .05, .12), (-1.9, .09, .12), (-2.5, .06, .115), (-2.84, -.14, .11), (-2.88, -.5, .10), (-2.74, -.88, .085), (-2.60, -1.08, .04)], 26)
STUB = ROOT[:3] + [(2.55, .025, .215), (2.15, .03, .195)]
objects = []
for name, line, area in (("SM_Lockpick", PICK, "pick"), ("SM_Lockpick_Wrench", HOOK, "hook"), ("SM_Lockpick_Stub", STUB, "pick")):
    m = Mesh()
    m.handle()
    m.blade(line, area, name.endswith("Stub"))
    objects.append(m.done(name))

for ob in objects:
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=str(HERE / (ob.name + ".fbx")), use_selection=True, axis_forward="-Y", axis_up="Z", object_types={"MESH"},
                             mesh_smooth_type="FACE", use_triangles=True, use_tspace=True, bake_anim=False, path_mode="STRIP")
bpy.ops.object.select_all(action="SELECT")
bpy.ops.export_scene.gltf(filepath=str(HERE / "Lockpicks.glb"), export_format="GLB", use_selection=True, export_tangents=True)
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(HERE / "Lockpicks.blend"), compress=True)

# Pictures: the view of the concept, the back, the profile, a macro in grazing light and the neutral mesh.
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 32
scene.cycles.use_denoising = True
scene.view_settings.view_transform = "Standard"
scene.world = bpy.data.worlds.new("W")
scene.world.use_nodes = True
scene.world.node_tree.nodes["Background"].inputs[0].default_value = (.42, .42, .44, 1)
cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam"))
cam.data.type = "ORTHO"
cam.data.clip_start = .001
scene.collection.objects.link(cam)
scene.camera = cam
lamp = bpy.data.objects.new("Key", bpy.data.lights.new("Key", "AREA"))
lamp.data.size = .12
scene.collection.objects.link(lamp)
aim = lambda ob, at: setattr(ob, "rotation_euler", (Vector(at) - ob.location).to_track_quat("-Z", "Y").to_euler())
grey = bpy.data.materials.new("Grey")


def shot(name, eye, at, wide, size, light, power, flip=0, neutral=False):
    for i, ob in enumerate(objects):
        ob.location = (0, (i - 1) * -.026, 0)
        ob.rotation_euler = (0, 0, flip)
        if neutral: ob.data.materials[0] = grey
    cam.location = eye
    # Z of the tools runs to the left, as in the turned concept.
    d = (Vector(at) - cam.location).normalized()
    side = Vector((0, 0, -1))
    up = side.cross(d)
    from mathutils import Matrix
    cam.matrix_world = Matrix.Translation(cam.location) @ Matrix((side, up, -d)).transposed().to_4x4()
    cam.data.ortho_scale = wide
    lamp.location, lamp.data.energy = light, power
    aim(lamp, at)
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.filepath = str(OUT / name)
    bpy.ops.render.render(write_still=True)
    if neutral:
        for ob in objects: ob.data.materials[0] = mat


mid = (0, 0, .042)
shot("front.png", (.4, 0, .042), mid, .155, (1400, 780), (.25, .12, .10), .9)
shot("back.png", (.4, 0, .042), mid, .155, (1400, 780), (.25, .12, .10), .9, math.pi)
shot("macro.png", (.4, .012, .052), (0, .012, .052), .062, (1400, 900), (.08, .16, .09), .7)
shot("tips.png", (.36, .10, -.005), (0, .0, .002), .085, (1400, 900), (.12, .16, -.05), .7)
shot("mesh.png", (.4, 0, .042), mid, .155, (1400, 780), (.12, .16, .10), .7, 0, True)
