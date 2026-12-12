"""Generate the three Facetas props. Run blender -b -t 2 -P Tools/facetas.py."""
from pathlib import Path
import json
from math import cos, sin, tau

import bmesh
import bpy
from mathutils import Matrix

DEST = Path(__file__).resolve().parents[1] / "Assets/Facas/Facetas/Modelos/01"
PALETTE = {
    "Estanho": "BCC7CA", "Geada": "E3E4D9", "Petroleo": "17566A",
    "Azulejo": "3F94A0", "Porcelana": "E6D7BC", "Carvao": "172B34",
    "Terracota": "A94A38", "Coral": "E57C5C", "Madeira": "5B3632",
    "Basalto": "394451", "Latao": "C69F60",
    "Musgo": "526451", "Salvia": "9CAF8D",
}

bpy.ops.wm.read_factory_settings(use_empty=True)
MATERIALS = {}


def srgb(code):
    return [int(code[i:i+2], 16) / 255 for i in (0, 2, 4)]


def linear(channel):
    return channel / 12.92 if channel <= 0.04045 else ((channel + 0.055) / 1.055) ** 2.4


for name, code in PALETTE.items():
    material = bpy.data.materials.new(name)
    color = [linear(value) for value in srgb(code)]
    material.diffuse_color = (*color, 1)
    material.roughness = 0.67
    material.use_nodes = True
    shader = material.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Roughness"].default_value = 0.67
    MATERIALS[name] = material


def profile(name, loops, half, color, rim, bevel, offset=0):
    """Make an XZ profile with a matte rim. All dimensions below are prop units."""
    count = len(loops[0])
    assert len(loops) in (1, 2)
    assert all(len(loop) == count for loop in loops)
    points = [p for loop in loops for p in loop]
    size = len(points)
    vertices = [(x, y, z) for y in (offset-half, offset+half) for x, z in points]
    faces = []
    caps = []
    for layer in (0, size):
        if len(loops) == 1:
            caps.append(len(faces))
            faces.append(tuple(range(layer, layer+count)))
        else:
            for i in range(count):
                j = (i+1) % count
                caps.append(len(faces))
                faces.append(tuple(layer+k for k in (i, j, count+j, count+i)))
    for start in range(0, size, count):
        for i in range(count):
            a = start+i
            b = start+(i+1)%count
            faces.append((a, b, b+size, a+size))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(MATERIALS[color])
    mesh.materials.append(MATERIALS[rim])
    for face in mesh.polygons:
        face.material_index = int(face.index not in caps)
        face.use_smooth = True
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    assert all(edge.is_manifold for edge in bm.edges), name
    bm.to_mesh(mesh)
    bm.free()
    chamfer = obj.modifiers.new("Rounded clay edges", "BEVEL")
    chamfer.width = bevel
    chamfer.segments = 3
    chamfer.limit_method = "ANGLE"
    chamfer.material = 1
    chamfer.harden_normals = True
    normals = obj.modifiers.new("Weighted face normals", "WEIGHTED_NORMAL")
    normals.keep_sharp = True
    return obj


def plate(name, points, half, color, rim, bevel=.17, offset=0):
    return profile(name, [points], half, color, rim, bevel, offset)


def oval(x, z, width, height, count=24):
    return [(x+width*cos(tau*i/count), z+height*sin(tau*i/count)) for i in range(count)]


def ring(name, x, z, rx, rz, rxi, rzi, half, color, rim):
    return profile(name, [oval(x,z,rx,rz), oval(x,z,rxi,rzi)], half, color, rim, .15)


def inlay(name, points, depth, color, half=.075):
    return [plate(name, points, half, color, color, .03, side*depth) for side in (-1, 1)]


def scallop(name, x, z, radius, depth, color, count=12):
    return inlay(name, oval(x, z, radius, radius, count), depth, color, .11)


def grip_marks(x_positions, depth, z, color):
    return [mark for x in x_positions for mark in
            inlay("Grip texture", [(x-.4,z-.30),(x+.3,z-.30),(x+.65,z+.30),(x-.05,z+.30)],
                  depth, color)]


def export(name, parts):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in parts:
        bpy.context.view_layer.objects.active = obj
        for modifier in list(obj.modifiers):
            bpy.ops.object.modifier_apply(modifier=modifier.name)
        obj.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = name
    mesh = obj.data
    uv = mesh.uv_layers.new(name="Surface")
    for polygon in mesh.polygons:
        axes = sorted(range(3), key=lambda i: abs(polygon.normal[i]))[:2]
        for i in polygon.loop_indices:
            p = mesh.vertices[mesh.loops[i].vertex_index].co
            uv.data[i].uv = p[axes[0]] / 30, p[axes[1]] / 30
    mesh.transform(Matrix.Scale(.01, 4))
    mesh.update()
    assert not mesh.validate(), name
    bpy.context.view_layer.update()
    print(name, len(mesh.vertices), len(mesh.polygons), list(obj.dimensions * 100))
    bpy.ops.export_scene.fbx(filepath=str(DEST / (name + ".fbx")), use_selection=True,
        object_types={"MESH"}, axis_forward="-Y", axis_up="Z", bake_anim=False,
        mesh_smooth_type="FACE", add_leaf_bones=False)
    bpy.data.objects.remove(obj, do_unlink=True)


DEST.mkdir(parents=True, exist_ok=True)

# Vórtice. Petrol ceramic, a pale compass ring and a broad blue hook.
v = [
    plate("Curved profile", [
        (4,-.9),(5.5,2.1),(8.2,3.8),(11.8,4.0),(15.5,2.8),(18.1,.4),
        (19.9,-2.8),(20.2,-5.7),(19.3,-8.2),(17.65,-9.6),(17.7,-6.8),
        (16.2,-4.0),(13.8,-2.0),(10.7,-.85),(7.7,-1.7)
    ], .59, "Estanho", "Geada", .22),
    plate("Grip frame", [
        (-8,-1.04),(-6.9,-2.0),(-3.8,-1.8),(-1.3,-1.28),(2.0,-1.45),(5,-1.9),
        (7.2,-1.33),(7.65,.85),(6.1,2.15),(2.8,2.65),(-.8,2.65),(-4.3,1.9),(-7.3,1.15)
    ], 1.40, "Petroleo", "Carvao", .31),
    ring("Compass ring",-8.1,-.38,2.7,2.7,1.48,1.48,1.21,"Porcelana","Latao"),
]
v += inlay("Glaze in hook", [
    (7.4,1.74),(9.05,3),(12,3.14),(15.05,1.93),(17.3,-.25),(18.67,-3.32),
    (18.9,-5.5),(18.3,-4.1),(16.32,-1.92),(13.6,-.4),(10.7,.3),(7.5,-.35)
], .594, "Petroleo")
v += inlay("Compass wave", [
    (-6.2,.3),(-4.5,.9),(-2.2,1.2),(.7,1.15),(3.75,.65),(5.7,.26),
    (4.3,-.07),(.75,.35),(-2.1,.43),(-4.5,.15),(-5.65,-.28)
], 1.39, "Azulejo")
v += grip_marks([-4,-2.6,-1.2,.2,1.6,3], 1.401, -.7, "Carvao")
v += scallop("Porcelain raindrop", 5.6, .9, .45, 1.4, "Porcelana")
export("SM_Vortice", v)

# Dueto. The parts share the explicit prop origin. Hinges are at X=6.6 and Z=±1.48.
dueto = [
    plate("Ceramic profile", [
        (4.25,-1.84),(5.9,-1.93),(8.1,-1.64),(12,-1.62),(16.8,-.81),(20.6,1.15),
        (18.22,2.32),(14,2.24),(9.8,1.37),(7.45,1.72),(5.2,1.83),(4.25,1.64)
    ], .62, "Estanho", "Geada", .23),
]
dueto += inlay("Terracotta surge", [
    (7.9,.35),(10,.88),(14,1.8),(17.8,1.86),(18.8,1.26),(17.30,.98),
    (13.7,.62),(11,.16),(9,-.41),(8,-.38)
], .621, "Terracota")
export("SM_Dueto", dueto)

for sign, letter, outer, inner, stroke in (
    (1, "A", "Terracota", "Madeira", "Coral"),
    (-1, "B", "Petroleo", "Carvao", "Azulejo"),
):
    def mirror(points):
        return [(x,sign*z) for x,z in points]
    handle = [plate("Glazed handle", mirror([
        (-8.85,.85),(-8.1,.22),(4.95,.22),(5.35,.14),(6.68,.22),(7.59,.66),
        (7.91,1.6),(7.43,2.48),(6.58,2.72),(5.25,2.35),(-7.85,2.27),(-8.8,1.74)
    ]), 1.43, inner, outer, .23)]
    handle += inlay("C2 colour block", mirror([
        (-8.5,1.07),(-7.86,.52),(-3.9,.52),(-2.1,1.98),(-7.9,1.99),(-8.5,1.63)
    ]), 1.43, outer)
    handle += inlay("Porcelain slash", mirror([
        (-3.82,.52),(-3.15,.52),(-1.35,1.98),(-2.02,1.98)
    ]), 1.434, "Porcelana")
    handle += inlay("Two-tone glaze", mirror([
        (-2.47,.52),(3.86,.52),(4.85,1.51),(4.73,2.0),(-.74,1.98)
    ]), 1.43, stroke)
    for x in (0,1.6,3.2):
        handle += inlay("Inset grip", mirror([
            (x-.24,.72),(x+.21,.72),(x+.63,1.18),(x+.18,1.18)
        ]), 1.59, inner)
    handle += scallop("Pivot ceramic", 6.6, sign*1.48, .71, 1.41, "Latao")
    handle += scallop("Pivot glaze", 6.6, sign*1.48, .36, 1.60, inner, 8)
    export("SM_Dueto"+letter, handle)

# Vazante. Broad exposed voids in sage clay linked by a dark cap rib.
w = [
    plate("Silt facet",[
        (6.72,-1.14),(6.89,-2.14),(11.86,-2.33),(16.5,-1.28),(20.35,.4),
        (18.43,1.49),(15.04,2.39),(12.65,2.25),(7.12,1.45),(6.73,1.18)
    ], .74,"Basalto","Estanho",.23),
    ring("Pommel aperture",-7.7,.25,2.17,2.30,1.26,1.24,1.26,"Musgo","Carvao"),
    profile("Fore grip cutout", [[
        (1.0,1.62),(5.62,1.92),(7.1,1.27),(7.29,-.47),(6.32,-1.77),
        (1.20,-1.87),(.21,-1.26),(.30,.87)
    ],[
        (1.4,.74),(5.32,.93),(6.16,.65),(6.2,-.25),(5.92,-.80),
        (1.52,-.96),(1.05,-.65),(1.08,.38)
    ]],1.27,"Musgo","Carvao",.13),
    profile("Rear grip cutout", [[
        (-6.2,1.60),(-2.0,1.59),(-1.0,.90),(-1.05,-.85),(-2.1,-1.52),
        (-6.4,-1.59),(-6.82,-.98),(-6.82,.98)
    ],[
        (-5.85,.83),(-2.37,.78),(-1.9,.46),(-1.93,-.43),(-2.36,-.79),
        (-5.80,-.77),(-6.06,-.50),(-6.01,.50)
    ]],1.27,"Musgo","Carvao",.12),
    plate("Central rib",[(-2,-.75),(.62,-1.30),(1.1,1.28),(-1.86,1.13)],1.27,"Musgo","Carvao",.16),
]
w += inlay("Silt line",[
    (7.37,-.75),(10.74,-.88),(15.72,-.34),(18.81,.49),(17.03,.59),
    (14.2,.15),(10.6,-.1),(7.4,.05)
], .743, "Salvia")
w += inlay("White tide gauge",[(-1.84,.59),(.87,.86),(.73,.25),(-1.88,-.04)],1.27,"Porcelana")
w += inlay("Oxide tide gauge",[(-1.84,.18),(.77,.42),(.63,-.43),(-1.93,-.7)],1.27,"Terracota")
w += scallop("Ochre marker", -5.95, 1.22, .21, 1.27, "Latao")
w += scallop("Ochre marker", 6.37, 1.19, .23, 1.27, "Latao")
export("SM_Vazante", w)

(DEST / "palette.json").write_text(
    json.dumps({key: srgb(value) for key, value in PALETTE.items()}, indent=2) + "\n",
    encoding="utf-8"
)
