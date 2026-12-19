"""Seat pictures of the car seat picker: steering wheel, front seat and back bench (Blender 4.5, Cycles).

Run: blender -b --factory-startup -P model_seats.py [-- --samples 96] [--only Wheel,Front,Back]
Writes the transparent T_Seat_*.png and seats.blend beside this file. Same light and worn gloss as the loot cards.
Units are metres, Z up, the front of every object faces -Y.
"""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
SAMPLES = int(ARGS[ARGS.index('--samples') + 1]) if '--samples' in ARGS else 96
ONLY = ARGS[ARGS.index('--only') + 1].split(',') if '--only' in ARGS else ['Wheel', 'Front', 'Back']

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene


def material(name, color, rough, metal=0.0, coat=0.0, grain=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nodes, links = m.node_tree.nodes, m.node_tree.links
    b = nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*color, 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    b.inputs['Coat Weight'].default_value = coat
    b.inputs['Coat Roughness'].default_value = .18
    if grain:
        noise, bump = nodes.new('ShaderNodeTexNoise'), nodes.new('ShaderNodeBump')
        noise.inputs['Scale'].default_value = 190
        bump.inputs['Strength'].default_value = grain
        bump.inputs['Distance'].default_value = .004
        links.new(noise.outputs['Fac'], bump.inputs['Height'])
        links.new(bump.outputs['Normal'], b.inputs['Normal'])
    return m


LEATHER = material('Leather', (.032, .038, .050), .42, coat=.25, grain=.20)
PANEL = material('Panel', (.62, .085, .030), .50, coat=.15, grain=.30)
SHELL = material('Shell', (.012, .014, .018), .25, coat=.8)
METAL = material('Metal', (.62, .64, .68), .27, metal=1)
STITCH = material('Stitch', (.95, .62, .16), .55)


def finish(ob, mat, coll, parent, bevel=0.0, segments=4, smooth=True, subdivide=0):
    for c in list(ob.users_collection):
        c.objects.unlink(ob)
    coll.objects.link(ob)
    ob.parent = parent
    ob.data.materials.clear()
    ob.data.materials.append(mat)
    if bevel:
        mod = ob.modifiers.new('Bevel', 'BEVEL')
        mod.width, mod.segments, mod.limit_method = bevel, segments, 'ANGLE'
    if subdivide:
        mod = ob.modifiers.new('Subdivision', 'SUBSURF')
        mod.levels = mod.render_levels = subdivide
    if smooth and ob.type == 'MESH':
        ob.data.shade_smooth()
    return ob


def slab(coll, parent, outline, y0, y1, mat, bevel, mirror=False):
    """Extrudes an outline drawn in X and Z along Y."""
    if mirror:
        outline = outline + [(-x, z) for x, z in reversed(outline) if x > 1e-4]
    n = len(outline)
    verts = [(x, y0, z) for x, z in outline] + [(x, y1, z) for x, z in outline]
    faces = [tuple(range(n)), tuple(reversed(range(n, 2 * n)))]
    faces += [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)]
    me = bpy.data.meshes.new('slab')
    me.from_pydata(verts, [], faces)
    me.validate()
    ob = bpy.data.objects.new('slab', me)
    scene.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode='OBJECT')
    ob.select_set(False)
    return finish(ob, mat, coll, parent, bevel, 6)


def pad(coll, parent, size, at, mat, rot=(0, 0, 0), crease=.55):
    """Cushion: a box rounded by subdivision."""
    bpy.ops.mesh.primitive_cube_add(size=1, location=at, rotation=rot)
    ob = bpy.context.object
    ob.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    attr = ob.data.attributes.new('crease_edge', 'FLOAT', 'EDGE')
    for item in attr.data:
        item.value = crease
    return finish(ob, mat, coll, parent, subdivide=4)


def tube(coll, parent, points, radius, mat, closed=False):
    cu = bpy.data.curves.new('tube', 'CURVE')
    cu.dimensions, cu.bevel_depth, cu.bevel_resolution, cu.resolution_u = '3D', radius, 6, 16
    sp = cu.splines.new('NURBS')
    sp.points.add(len(points) - 1)
    for p, q in zip(sp.points, points):
        p.co = (*q, 1)
    sp.use_cyclic_u, sp.use_endpoint_u, sp.order_u = closed, not closed, 3
    ob = bpy.data.objects.new('tube', cu)
    scene.collection.objects.link(ob)
    return finish(ob, mat, coll, parent, smooth=False)


def group(name):
    coll = bpy.data.collections.new(name)
    scene.collection.children.link(coll)
    root = bpy.data.objects.new(name, None)
    coll.objects.link(root)
    return coll, root


def front():
    coll, root = group('Front')
    back = bpy.data.objects.new('Backrest', None)
    coll.objects.link(back)
    back.parent = root
    back.location, back.rotation_euler = (0, .20, .20), (math.radians(-13), 0, 0)
    # Shell and padding of a bucket seat with the headrest in one piece.
    shape = [(0, .98), (.105, .97), (.135, .90), (.13, .76), (.235, .68), (.275, .56), (.255, .36), (.27, .14), (.24, -.02), (0, -.02)]
    slab(coll, back, shape, .015, .085, SHELL, .03, True)
    slab(coll, back, [(x * .95, .02 + z * .965) for x, z in shape], -.045, .03, LEATHER, .035, True)
    pad(coll, back, (.20, .075, .155), (0, -.055, .845), LEATHER)
    for k in range(4):
        pad(coll, back, (.285 - .012 * k, .075, .125), (0, -.058, .10 + .135 * k), PANEL, crease=.72)
    for s in (-1, 1):
        pad(coll, back, (.095, .17, .50), (s * .205, -.085, .34), LEATHER, (0, 0, s * math.radians(-18)), .45)
        tube(coll, back, [(s * .165, -.125, .10), (s * .168, -.15, .34), (s * .155, -.115, .60)], .0035, STITCH)
        pad(coll, back, (.055, .03, .022), (s * .085, -.075, .715), SHELL, crease=.8)
    pad(coll, root, (.50, .56, .12), (0, -.09, .12), LEATHER)
    for k in range(3):
        pad(coll, root, (.295, .155, .075), (0, .06 - .155 * k, .185), PANEL, crease=.72)
    for s in (-1, 1):
        pad(coll, root, (.10, .54, .15), (s * .215, -.09, .185), LEATHER, (0, s * math.radians(14), 0), .45)
        tube(coll, root, [(s * .17, -.33, .232), (s * .172, -.10, .243), (s * .17, .12, .232)], .0035, STITCH)
        pad(coll, root, (.035, .56, .03), (s * .17, -.05, .015), METAL, crease=.9)
    return coll


def back():
    coll, root = group('Back')
    rest = bpy.data.objects.new('Backrest', None)
    coll.objects.link(rest)
    rest.parent = root
    rest.location, rest.rotation_euler = (0, .22, .18), (math.radians(-14), 0, 0)
    pad(coll, rest, (1.34, .13, .60), (0, .02, .30), LEATHER, crease=.75)
    pad(coll, root, (1.36, .56, .15), (0, -.08, .12), LEATHER, crease=.75)
    for s in (-1, 1):
        for k in range(3):
            pad(coll, rest, (.42, .08, .155), (s * .37, -.055, .115 + .165 * k), PANEL, crease=.72)
        pad(coll, rest, (.28, .10, .17), (s * .37, 0, .73), LEATHER)
        for d in (-.07, .07):
            tube(coll, rest, [(s * .37 + d, .01, .55), (s * .37 + d, .01, .68)], .009, METAL)
        for k in range(2):
            pad(coll, root, (.42, .22, .08), (s * .37, .03 - .23 * k, .20), PANEL, crease=.72)
        pad(coll, rest, (.11, .17, .52), (s * .625, -.05, .30), LEATHER, crease=.45)
        pad(coll, root, (.11, .54, .13), (s * .635, -.08, .19), LEATHER, crease=.45)
        tube(coll, rest, [(s * .145, -.07, .05), (s * .145, -.085, .30), (s * .145, -.07, .55)], .0035, STITCH)
    pad(coll, rest, (.24, .12, .50), (0, -.03, .30), LEATHER, crease=.65)
    return coll


def wheel():
    coll, root = group('Wheel')
    # Drawn in the X and Z plane, flat at the bottom.
    ring = []
    for k in range(48):
        a = 2 * math.pi * k / 48
        ring.append((.185 * math.cos(a), 0, max(.185 * math.sin(a), -.150)))
    tube(coll, root, ring, .0195, LEATHER, True)
    for s in (-1, 1):
        grip = [(s * .186 * math.cos(math.radians(a)), -.001, .186 * math.sin(math.radians(a))) for a in range(-22, 39, 6)]
        tube(coll, root, grip, .0235, PANEL)
        slab(coll, root, [(s * x, z) for x, z in ((.045, .030), (.172, .022), (.172, -.018), (.045, -.028))], -.006, .010, METAL, .004)
        pad(coll, root, (.042, .014, .026), (s * .085, -.014, .002), SHELL, crease=.8)
    slab(coll, root, [(-.020, -.04), (.020, -.04), (.030, -.146), (-.030, -.146)], -.006, .010, METAL, .004)
    top = [(.187 * math.cos(math.radians(a)), -.001, .187 * math.sin(math.radians(a))) for a in (84, 88, 92, 96)]
    tube(coll, root, top, .0212, STITCH)
    pad(coll, root, (.125, .050, .105), (0, -.012, -.002), LEATHER, crease=.5)
    bpy.ops.mesh.primitive_torus_add(location=(0, -.037, 0), rotation=(math.pi / 2, 0, 0), major_radius=.026, minor_radius=.0035,
                                     major_segments=64, minor_segments=16)
    finish(bpy.context.object, METAL, coll, root)
    tube(coll, root, [(0, .01, 0), (0, .09, -.01)], .030, SHELL)
    root.rotation_euler = (0, math.radians(-14), 0)
    return coll


def area(name, at, size, power, color):
    lamp = bpy.data.lights.new(name, 'AREA')
    lamp.size, lamp.energy, lamp.color = size, power, color
    ob = bpy.data.objects.new(name, lamp)
    scene.collection.objects.link(ob)
    ob.location = at
    ob.rotation_euler = (-Vector(at)).to_track_quat('-Z', 'Y').to_euler()


# Each object is scaled to the same size for the lights.
area('Key', (-2.2, -2.8, 3.2), 1.6, 330, (1, .95, .88))
area('Fill', (3.0, -2.6, .8), 2.4, 110, (.72, .86, 1))
area('Rim', (1.6, 2.8, 2.6), 1.2, 420, (.80, .92, 1))
area('Edge', (-2.6, 2.0, 1.0), 1.0, 200, (1, .84, .62))
world = bpy.data.worlds.new('World')
world.use_nodes = True
world.node_tree.nodes['Background'].inputs[0].default_value = (.35, .42, .52, 1)
world.node_tree.nodes['Background'].inputs[1].default_value = .55
scene.world = world

camera = bpy.data.objects.new('Camera', bpy.data.cameras.new('Camera'))
scene.collection.objects.link(camera)
scene.camera = camera
camera.data.lens = 85

scene.render.engine = 'CYCLES'
scene.cycles.samples = SAMPLES
scene.cycles.use_denoising = True
scene.render.film_transparent = True
scene.render.image_settings.file_format = 'PNG'
scene.render.image_settings.color_mode = 'RGBA'
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - High Contrast'
scene.view_settings.exposure = -.15

# Object, size on screen, picture size and where the camera stands.
SHOTS = {'Wheel': (wheel, 5.0, (512, 512), (-1.6, -5.2, 1.4)),
         'Front': (front, 1.9, (512, 512), (-2.2, -4.8, 1.8)),
         'Back': (back, 1.5, (1024, 512), (-1.5, -5.2, 2.0))}
made = {}
for name, (build, scale, _, _) in SHOTS.items():
    made[name] = build()
    made[name].objects[name].scale = (scale,) * 3
bpy.context.view_layer.update()


def frame(coll, at):
    """Points the camera at the visible mesh and moves back until it fits with a small margin."""
    deps = bpy.context.evaluated_depsgraph_get()
    points = []
    for ob in coll.objects:
        if ob.type in {'MESH', 'CURVE'}:
            ev = ob.evaluated_get(deps)
            me = ev.to_mesh()
            step = max(1, len(me.vertices) // 400)
            points += [ob.matrix_world @ v.co for v in list(me.vertices)[::step]]
            ev.to_mesh_clear()
    low = Vector(map(min, *points))
    high = Vector(map(max, *points))
    mid, away = (low + high) / 2, Vector(at).normalized()
    camera.rotation_euler = away.to_track_quat('Z', 'Y').to_euler()
    turn = camera.rotation_euler.to_matrix().inverted()
    x, y = scene.render.resolution_x, scene.render.resolution_y
    half = camera.data.sensor_width / 2 / camera.data.lens
    tx, ty = half * min(1, x / y), half * min(1, y / x)
    for _ in range(4):
        local = [turn @ (p - mid) for p in points]
        span = max(max(abs(p.x) / tx, abs(p.y) / ty) + p.z for p in local) * 1.04
        shift = Vector(((max(p.x / (span - p.z) for p in local) + min(p.x / (span - p.z) for p in local)) / 2 * span,
                        (max(p.y / (span - p.z) for p in local) + min(p.y / (span - p.z) for p in local)) / 2 * span, 0))
        mid = mid + turn.inverted() @ shift
    camera.location = mid + away * span


for name in ONLY:
    _, _, (x, y), at = SHOTS[name]
    scene.render.resolution_x, scene.render.resolution_y = x, y
    for other, coll in made.items():
        coll.hide_render = other != name
    frame(made[name], at)
    scene.render.filepath = str(HERE / f'T_Seat_{name}.png')
    bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=str(HERE / 'seats.blend'), compress=True)
