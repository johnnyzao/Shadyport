"""Pictures of the light files with their atlas, as the game material reads them.

blender -b --factory-startup -P show_light.py -- <car> <fleet folder> <level: 0-3> <out prefix> <views, comma, or x:y:z:x:y:z of eye and target in game cm> [lights] [coat r,g,b] [clay | chrome]
"""
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[3]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "Tools/Atelier/CarBody"))
from fvc import read  # noqa: E402

car, fleet, level, out, views, *rest = sys.argv[sys.argv.index("--") + 1:]
lit, clay, chrome = "lights" in rest, "clay" in rest, "chrome" in rest
coat = next((tuple(map(float, r.split(","))) for r in rest if "," in r), None)
VIEWS = dict(front=((6.2, -5.6, 1.5), (.1, 0, .62)), back=((-6.4, -5.2, 1.9), (-.1, 0, .62)), lamp=((3.9, -1.9, 1.15), (1.85, -.62, .62)), tail=((-4.4, -1.5, 1.15), (-2.15, -.45, .76)),
             wheel=((1.9, -2.9, .65), (1.14, -.85, .37)), rear=((-3.1, -.45, 1.45), (0, -.1, .9)), side=((0, -8.5, 1.2), (0, 0, .6)), cabin=((-.1, -3.3, 1.35), (.15, -.2, .6)), far=((18, -16, 4), (0, 0, .5)), top=((3., -2., 6.), (0, 0, .5)))
bpy.ops.wm.read_factory_settings(use_empty=True)
s = bpy.context.scene


def material(name):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    m.use_backface_culling = True
    return m, m.node_tree.nodes, m.node_tree.links, m.node_tree.nodes["Principled BSDF"]


def body():
    m, N, K, b = material("body")

    def image(kind, linear):
        t = N.new("ShaderNodeTexImage")
        t.image = bpy.data.images.load(str(ROOT / f"Assets/Vehicles/{car.capitalize()}/Atlas/T_{car.capitalize()}_{kind}.png"))
        t.image.colorspace_settings.name = "Non-Color" if linear else "sRGB"
        t.image.alpha_mode = "CHANNEL_PACKED"
        return t
    if clay:
        b.inputs["Base Color"].default_value = (.6, .6, .62, 1)
        return m
    if chrome:
        b.inputs["Base Color"].default_value = (.5, .5, .52, 1)
        b.inputs["Metallic"].default_value = 1
        b.inputs["Roughness"].default_value = .12
        return m
    base, mask, normal = image("Base", False), image("Mask", True), image("Normal", True)
    mix = N.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.inputs[7].default_value = (*(coat or (0, 0, 0)), 1)
    K.new(base.outputs[0], mix.inputs[6])
    if coat:
        K.new(base.outputs[1], mix.inputs[0])
    else:
        mix.inputs[0].default_value = 0
    K.new(mix.outputs[2], b.inputs["Base Color"])
    split = N.new("ShaderNodeSeparateColor")
    K.new(mask.outputs[0], split.inputs[0])
    K.new(split.outputs[1], b.inputs["Roughness"])
    K.new(split.outputs[2], b.inputs["Metallic"])
    K.new(mask.outputs[1], b.inputs["Coat Weight"])
    b.inputs["Coat Roughness"].default_value = .04
    n, inv, back, turn = N.new("ShaderNodeNormalMap"), N.new("ShaderNodeSeparateColor"), N.new("ShaderNodeCombineColor"), N.new("ShaderNodeMath")
    turn.operation = "SUBTRACT"
    turn.inputs[0].default_value = 1
    K.new(normal.outputs[0], inv.inputs[0])
    K.new(inv.outputs[1], turn.inputs[1])
    for i, o in enumerate((inv.outputs[0], turn.outputs[0], inv.outputs[2])):
        K.new(o, back.inputs[i])
    K.new(back.outputs[0], n.inputs["Color"])
    K.new(n.outputs[0], b.inputs["Normal"])
    if lit:
        a = N.new("ShaderNodeAttribute")
        a.attribute_name = "light"
        K.new(a.outputs["Color"], b.inputs["Emission Color"])
        b.inputs["Emission Strength"].default_value = 6
    return m


skin = body()
pane, _, _, b = material("window")
b.inputs["Base Color"].default_value = (.02, .03, .035, 1)
b.inputs["Roughness"].default_value = .05
b.inputs["Alpha"].default_value = .35
pane.surface_render_method = "BLENDED"
lens = pane.copy()
lens.node_tree.nodes["Principled BSDF"].inputs["Alpha"].default_value = .08
SHINE = dict(LampRun=(1, .97, .9), LampHead=(1, .95, .8), LampTail=(1, .02, .02), LampBrake=(1, .04, .02), LampReverse=(1, 1, 1))
count = 0
for file in (car, car + "Bay"):
    for name, (pivot, sections) in read(f"{fleet}/{file}{'LOD' + level if level != '0' else ''}.fvc").items():
        v = np.vstack([x for _, x in sections]).astype(float)
        count += len(v) // 3
        # face order as the loader leaves it, turned with the mirrored axis
        me = bpy.data.meshes.new(file + name)
        me.from_pydata((v[:, :3] * [.01, -.01, .01]).tolist(), [], np.arange(len(v)).reshape(-1, 3).tolist())
        for x in (skin, pane, lens):
            me.materials.append(x)
        me.polygons.foreach_set("material_index", np.concatenate([np.full(len(x) // 3, dict(window=1, glass=2).get(k, 0)) for k, x in sections]).astype("i4"))
        me.uv_layers.new(name="UV").data.foreach_set("uv", np.c_[v[:, 6], 1 - v[:, 7]].astype("f4").ravel())
        light = np.concatenate([np.tile([*SHINE.get(k, (0, 0, 0)), 1], (len(x), 1)) for k, x in sections])
        me.color_attributes.new("light", "FLOAT_COLOR", "CORNER").data.foreach_set("color", light.astype("f4").ravel())
        me.polygons.foreach_set("use_smooth", np.ones(len(v) // 3, bool))
        me.normals_split_custom_set((v[:, 3:6] * [1, -1, 1]).tolist())
        o = bpy.data.objects.new(file + name, me)
        o.location = np.array(pivot) * [.01, -.01, .01]
        s.collection.objects.link(o)
        if clay:
            line, _, _, q = material("line")
            q.inputs["Base Color"].default_value = (0, 0, 0, 1)
            me.materials.append(line)
            w = o.modifiers.new("w", "WIREFRAME")
            w.thickness, w.use_replace, w.material_offset, w.use_even_offset = .0022, False, 3, False
g = bpy.data.meshes.new("floor")
g.from_pydata([(-30, -30, 0), (30, -30, 0), (30, 30, 0), (-30, 30, 0)], [], [(0, 1, 2, 3)])
m, _, _, b = material("floor")
b.inputs["Base Color"].default_value = (.2, .2, .21, 1)
b.inputs["Roughness"].default_value = .75
g.materials.append(m)
s.collection.objects.link(bpy.data.objects.new("floor", g))
dim = .12 if lit else 1
s.world = bpy.data.worlds.new("w")
s.world.use_nodes = True
s.world.node_tree.nodes["Background"].inputs[0].default_value = (.42, .5, .6, 1)
s.world.node_tree.nodes["Background"].inputs[1].default_value = .6 * dim
for at, size, power in (((0, 0, 6), (9, .9), 500), ((0, -7, 3.2), (9, .8), 380), ((0, 7, 3.2), (9, .8), 380), ((8, 0, 3.5), (.8, 5), 300), ((-8, 0, 3.5), (.8, 5), 300)):
    q = bpy.data.lights.new("studio", "AREA")
    q.shape = "RECTANGLE"
    q.size, q.size_y = size
    q.energy = power * dim
    o = bpy.data.objects.new("studio", q)
    o.location = at
    o.rotation_euler = (0, 0, 0) if at[0] == at[1] == 0 else (Vector((0, 0, .7)) - Vector(at)).to_track_quat("-Z", "X" if at[1] == 0 else "Y").to_euler()
    s.collection.objects.link(o)
s.render.engine = "BLENDER_EEVEE_NEXT"
s.eevee.taa_render_samples = 16
s.eevee.use_raytracing = True
s.view_settings.view_transform = "AgX"
s.render.resolution_x, s.render.resolution_y = 1100, 640
cam = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
cam.data.lens = 60
s.collection.objects.link(cam)
s.camera = cam
for v in views.split(","):
    if ":" in v:  # eye and target in game centimetres, x:y:z:x:y:z
        c = np.array(v.split(":"), float).reshape(2, 3) * [.01, -.01, .01]
        at, to = Vector(c[0]), Vector(c[1])
    else:
        at, to = map(Vector, VIEWS[v])
    cam.location = at
    cam.rotation_euler = (to - at).to_track_quat("-Z", "Y").to_euler()
    s.render.filepath = f"{out}{v.replace(':', '_')}.png"
    bpy.ops.render.render(write_still=True)
print("SHOW PASS triangles", count)
