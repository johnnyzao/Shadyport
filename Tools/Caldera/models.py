"""Build the seven fictional Shadyport props using Blender 4.5.

blender --background --python-exit-code 1 --python Tools/Caldera/models.py
Optional argument after -- selects one prop by its ASCII identifier.
"""
import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector

OUT = Path(__file__).resolve().parents[2] / "Assets/Grenades/Caldera/Models"
PALETTE = {
    "Basalto": "#222B30", "Alcatrao": "#101C22", "Marfim": "#F3E2C2",
    "Aco": "#869A9D", "Cobre": "#BF8155", "Ouro": "#F2BC57",
    "Petroleo": "#277889", "Menta": "#A1E7D7", "Coral": "#D45C46",
    "Tijolo": "#7D3028", "Agata": "#9B5940", "Mel": "#D48D38",
    "Pano": "#D4B591", "Vermelho": "#B82D40", "Rosa": "#F39186",
    "Lima": "#B8D459", "Pinhal": "#4D6538", "Violeta": "#635187",
    "Lilas": "#CCA6F1",
}
MATERIALS = {}


def linear(channel):
    channel = channel / 255
    return channel / 12.92 if channel < .04045 else ((channel + .055) / 1.055) ** 2.4


def make_materials():
    for name, value in PALETTE.items():
        color = tuple(linear(int(value[i:i + 2], 16)) for i in (1, 3, 5)) + (1,)
        mat = bpy.data.materials.new(name)
        mat.use_nodes = True
        mat.diffuse_color = color
        bsdf = mat.node_tree.nodes.get("Principled BSDF")
        bsdf.inputs["Base Color"].default_value = color
        bsdf.inputs["Roughness"].default_value = .43 if name in {"Aco", "Cobre", "Ouro"} else .68
        MATERIALS[name] = mat


def activate(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj


def finish(obj, material, bevel=0, smooth=True):
    activate(obj)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(MATERIALS[material])
    if bevel:
        rounding = obj.modifiers.new("Arestas arredondadas", "BEVEL")
        rounding.width = bevel
        rounding.segments = 3
        bpy.ops.object.modifier_apply(modifier=rounding.name)
    if smooth:
        for poly in obj.data.polygons:
            poly.use_smooth = True
        normals = obj.modifiers.new("Normais", "WEIGHTED_NORMAL")
        normals.keep_sharp = True
        bpy.ops.object.modifier_apply(modifier=normals.name)
    return obj


def box(name, loc, size, material, bevel=1.5, rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc, rotation=rotation)
    obj = bpy.context.object
    obj.name = name
    obj.scale = size
    return finish(obj, material, bevel)


def disc(name, loc, radius, depth, material, bevel=1, sides=48, rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_cylinder_add(vertices=sides, radius=radius, depth=depth, location=loc, rotation=rotation)
    bpy.context.object.name = name
    return finish(bpy.context.object, material, bevel)


def profile(name, rings, material, *, sides=64, exponent=1, depth=1, angle=0):
    """Horizontal profile rings in millimetres, ordered from bottom to top."""
    verts = []
    for z, radius in rings:
        for i in range(sides):
            theta = math.tau*i/sides + angle
            x, y = math.cos(theta), math.sin(theta)
            verts.append((radius*math.copysign(abs(x)**exponent, x),
                          depth*radius*math.copysign(abs(y)**exponent, y), z))
    faces = [tuple(reversed(range(sides)))]
    for base in range(0, len(verts) - sides, sides):
        for i in range(sides):
            a, b = base + i, base + (i + 1) % sides
            faces.append((a, b, b + sides, a + sides))
    faces.append(tuple(range(len(verts) - sides, len(verts))))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return finish(obj, material)


def text(label, x, y, z, size, material):
    curve = bpy.data.curves.new(label, "FONT")
    curve.body = label
    curve.align_x = "CENTER"
    curve.align_y = "CENTER"
    curve.size = size
    curve.extrude = .11
    curve.bevel_depth = .07
    curve.resolution_u = 5
    obj = bpy.data.objects.new(label, curve)
    bpy.context.collection.objects.link(obj)
    obj.location = (x, y, z)
    obj.rotation_euler.x = math.pi / 2
    activate(obj)
    bpy.ops.object.convert(target="MESH")
    return finish(bpy.context.object, material, smooth=False)


def wave(x, y, z, material, *, scale=1):
    for line in range(3):
        curve = bpy.data.curves.new("Wave", "CURVE")
        curve.dimensions = "3D"
        curve.bevel_depth = .9 * scale
        curve.bevel_resolution = 2
        spline = curve.splines.new("POLY")
        spline.points.add(20)
        for i, point in enumerate(spline.points):
            u = i/20
            point.co = (x + (u - .5)*21*scale, y, z + (line*4 + 1.4*math.sin(math.tau*u))*scale, 1)
        obj = bpy.data.objects.new(curve.name, curve)
        bpy.context.collection.objects.link(obj)
        activate(obj)
        bpy.ops.object.convert(target="MESH")
        finish(bpy.context.object, material)


def badge(title, number, y, z, color, *, width=59, height=57, base="Alcatrao"):
    box("Medalhão", (0, y, z), (width, 5, height), base, 2.3)
    y -= 2.55
    text(title, 0, y, z + height*.28, min(11, width*.18), color)
    text(number, 0, y, z, min(24, height*.42), "Marfim")
    wave(0, y, z - height*.37, color, scale=.68)


def mist():
    profile("Corpo cerâmico", [(-67, 29), (-64, 34), (-58, 38), (54, 38),
            (61, 35), (65, 30)], "Petroleo", exponent=.62, depth=.83)
    profile("Base", [(-80, 29), (-78, 35), (-73, 38), (-60, 38), (-57, 35)],
            "Basalto", exponent=.62, depth=.85)
    profile("Linha menta", [(-54, 38.3), (-50, 38.3)], "Menta", exponent=.62, depth=.835)
    profile("Coroa externa", [(51, 35), (55, 39), (63, 39), (74, 34), (77, 29)],
            "Basalto", exponent=.62, depth=.85)
    disc("Medalha superior", (0, 0, 77), 25, 4, "Petroleo")
    disc("Ponto de cor", (0, 0, 80), 12, 4, "Menta", sides=12)
    for side in (-1, 1):
        for z in (-25, -11, 3, 17, 31):
            box("Friso lateral", (side*36, 0, z), (6, 34, 6), "Basalto", 2.5)
            box("Inserto de cor", (side*39, -7, z), (1.5, 11, 2.5), "Menta", .6)
    badge("NEVOA", "01", -31.4, 2, "Menta")



def tremor():
    profile("Casco", [(-65, 24), (-61, 34), (-50, 41), (-25, 50),
            (27, 50), (46, 44), (58, 31), (60, 25)], "Tijolo",
            sides=32, exponent=.78, depth=.88)
    for i in range(8):
        theta = math.tau*i/8
        pos = (45*math.sin(theta), -40*math.cos(theta), 2)
        box("Segmento coral", pos, (31, 12, 72), "Coral", 5,
            rotation=(0, 0, theta))
    profile("Cinto", [(-42, 42), (-38, 48), (-31, 49), (-28, 48)],
            "Basalto", sides=32, exponent=.78, depth=.91)
    disc("Medalha", (0, 0, 59), 25, 11, "Basalto", sides=12, bevel=2)
    disc("Inserto cobre", (0, 0, 65), 15, 5, "Cobre", sides=8)
    badge("SISMO", "02", -46, 5, "Coral", width=39, height=57)


def glare():
    profile("Corpo marfim", [(-67, 24), (-64, 32), (-56, 35), (62, 35),
            (70, 32), (74, 27)], "Marfim", exponent=.52, depth=.77)
    box("Espinha traseira", (0, 25, 1), (44, 13, 118), "Basalto", 6)
    for side in (-1, 1):
        for z in (-38, -19, 0, 19, 38):
            box("Friso", (side*34, 0, z), (3, 38, 6), "Ouro", 1.4)
    disc("Medalha frontal", (0, -27, 36), 21, 6, "Basalto",
         rotation=(math.pi/2, 0, 0))
    disc("Facetado", (0, -30, 36), 15, 4, "Ouro", sides=12,
         rotation=(math.pi/2, 0, 0))
    disc("Centro", (0, -33, 36), 8, 3, "Marfim", sides=12,
         rotation=(math.pi/2, 0, 0))
    badge("LUME", "03", -27.2, -15, "Ouro", width=49, height=47)


def pitch():
    profile("Garrafa de ágata", [(-88, 30), (-86, 35), (-79, 38), (20, 38),
            (38, 33), (54, 18), (62, 14), (80, 14), (84, 16), (90, 15)],
            "Agata", exponent=.63, depth=.8)
    profile("Verniz mel", [(-70, 38.2), (-66, 38.5), (-42, 38.5), (-40, 38.2)],
            "Mel", exponent=.63, depth=.805)
    profile("Esmalte do gargalo", [(58, 15.1), (63, 16.4), (77, 16.4), (81, 15.1)],
            "Mel", exponent=.82)
    disc("Cabeça cerâmica", (0, 0, 90), 13, 10, "Tijolo", bevel=2)
    points = [(0, 0, 93), (7, 1, 100), (16, -2, 101),
              (23, -8, 94), (30, -10, 78), (35, -14, 70)]
    verts = [(x, y + delta*(9-k*.5), z + delta*1.5)
             for k, (x, y, z) in enumerate(points) for delta in (-1, 1)]
    mesh = bpy.data.meshes.new("Pano")
    mesh.from_pydata(verts, [], [(i, i+1, i+3, i+2) for i in range(0, len(verts)-2, 2)])
    cloth = bpy.data.objects.new("Fita de pano", mesh)
    bpy.context.collection.objects.link(cloth)
    activate(cloth)
    subdiv = cloth.modifiers.new("Dobras", "SUBSURF")
    subdiv.levels = 2
    bpy.ops.object.modifier_apply(modifier=subdiv.name)
    solid = cloth.modifiers.new("Espessura", "SOLIDIFY")
    solid.thickness = 2.8
    bpy.ops.object.modifier_apply(modifier=solid.name)
    finish(cloth, "Pano", .5)
    badge("BREU", "04", -30.2, -16, "Mel", width=48, height=62, base="Tijolo")


def lighthouse():
    profile("Pega cónica", [(-102, 14), (-101, 18), (-95, 22), (-80, 22),
            (-76, 19), (36, 20), (44, 24)], "Vermelho")
    for z in (-82, -66, -50, -34):
        disc("Anel", (0, 0, z), 22, 7, "Tijolo", 1.7)
    profile("Cabeça", [(40, 22), (55, 33), (76, 33), (82, 29)],
            "Basalto", sides=32, exponent=.74)
    disc("Cúpula", (0, 0, 82), 24, 11, "Rosa", bevel=4, sides=32)
    disc("Travessa", (0, 0, 50), 28, 5, "Cobre", bevel=1.5, sides=32)
    for i in range(8):
        theta = math.tau*i/8
        x, y = 31*math.sin(theta), -31*math.cos(theta)
        box("Janela colorida", (x, y, 65), (7, 3, 12), "Rosa", 1.4,
            rotation=(0, 0, theta))
    badge("FAROL", "05", -19.1, 7, "Rosa", width=30, height=46)


def alga():
    box("Carcaça", (0, 0, 1), (92, 63, 105), "Pinhal", 12)
    box("Base", (0, 0, -49), (96, 65, 24), "Basalto", 8)
    for side in (-1, 1):
        capsule = profile("Boia lateral", [(-47, 11), (-43, 16), (-32, 18),
                          (21, 18), (35, 16), (43, 11), (46, 7)], "Lima", depth=1.15)
        capsule.location.x = side*36
        box("Faixa de contraste", (side*42, -18, -28), (21, 7, 9), "Pinhal", 2)
    for x in (-19, 0, 19):
        disc("Inserto na coroa", (x, 0, 54), 6, 6, "Lima", 2, sides=12)
    badge("ALGA", "06", -31, -1, "Lima", width=44, height=55)


def eco():
    profile("Caixa", [(-36, 43), (-34, 52), (-28, 58), (24, 58), (30, 52), (33, 47)],
            "Violeta", sides=48, exponent=.64, depth=.65)
    profile("Banda escura", [(-16, 57), (-14, 60), (13, 60), (15, 58)],
            "Basalto", sides=48, exponent=.64, depth=.66)
    disc("Disco superior", (0, 0, 34), 33, 5, "Alcatrao", sides=48)
    disc("Friso circular", (0, 0, 37), 25, 3, "Lilas", sides=48)
    disc("Centro", (0, 0, 39), 19, 3, "Violeta", sides=48)
    for x in (-18, 0, 18):
        box("Pulso", (x, 0, 41), (4.5, 15 if x else 26, 3), "Lilas", 1.2)
    for side in (-1, 1):
        for x in (-35, -21, 21, 35):
            box("Aresta de cor", (x, side*38.1, 21), (6.5, 3, 5), "Lilas", 1.2)
    badge("ECO", "07", -39.5, -2, "Lilas", width=38, height=35)


def export(name):
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = next(iter(bpy.context.selected_objects))
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = obj.data.name = name
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    low = Vector(tuple(min(v.co[i] for v in obj.data.vertices) for i in range(3)))
    high = Vector(tuple(max(v.co[i] for v in obj.data.vertices) for i in range(3)))
    center = (low + high)*.5
    for v in obj.data.vertices:
        v.co = (v.co - center)*.001
    obj.data.update()
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.ops.export_scene.gltf(filepath=str(OUT / (name + ".glb")), export_format="GLB",
                              export_texcoords=False, use_selection=True)
    bpy.ops.export_scene.fbx(filepath=str(OUT / (name + ".fbx")), use_selection=True,
                             object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
                             apply_scale_options="FBX_SCALE_UNITS", add_leaf_bones=False,
                             mesh_smooth_type="FACE")
    print(f"{name}: {len(obj.data.vertices)} vertices, dims {tuple(round(v*.001, 4) for v in high-low)} m")


def main():
    models = {"Mist": mist, "Tremor": tremor, "Glare": glare, "Pitch": pitch,
              "Beacon": lighthouse, "Kelp": alga, "Echo": eco}
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    selected = args or models.keys()
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "paleta.json").write_text(json.dumps(PALETTE, indent=2) + "\n", encoding="utf-8")
    for name in selected:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        make_materials()
        models[name]()
        export(name)


if __name__ == "__main__":
    main()