"""Build the marks and the rounds, export them and render the review sheet:
blender --background --factory-startup --python build.py -- <review folder>

Centimetres. The wall is the XY plane and +Z leaves it. A round points into the wall, so its base shows.
"""
from pathlib import Path
import json
import math
import random
import sys
import bpy
import bmesh
from mathutils import Euler, Matrix, Vector

HERE = Path(__file__).resolve().parent
OUT = Path(sys.argv[sys.argv.index('--') + 1])
OUT.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
SURFACES, SIZE = ['Stone', 'Metal', 'Glass', 'Wood'], [13., 10., 19., 14.]
COPPER, LEAD, BLACK, GREEN, BRONZE, BRASS, STEEL, SHOT = range(8)
# Rings from inside the wall outwards: height, radius, finish of the band that starts there. The last one closes on the axis.
ROUNDS = {
    'Pistol': [(-1.6, 1.15, COPPER), (1.3, 1.15, COPPER), (1.6, 1.0, COPPER), (1.6, .62, LEAD), (1.45, 0, LEAD)],
    'SMG': [(-1.6, 1.0, BLACK), (.7, 1.0, COPPER), (1.0, 1.0, BLACK), (1.4, .88, BLACK), (1.4, .42, COPPER), (1.3, 0, COPPER)],
    'Rifle': [(-1.8, .95, COPPER), (.95, .95, COPPER), (1.6, .95, COPPER), (2.0, .95, COPPER), (2.7, .8, COPPER), (2.7, .58, COPPER), (2.55, 0, COPPER)],
    'Sniper': [(-2.2, 1.25, BLACK), (1.2, 1.25, BRONZE), (1.8, 1.25, BLACK), (2.8, 1.25, BLACK), (3.9, .98, BRONZE), (3.9, .66, BLACK), (3.7, 0, BLACK)],
    'Shotgun': [(-.7, .34, SHOT), (-.4, .7, SHOT), (0, .84, SHOT), (.4, .73, SHOT), (.7, .43, SHOT), (.84, 0, SHOT)],
}


def finish(name, bm, smooth):
    mesh = bpy.data.meshes.new(name)
    bmesh.ops.triangulate(bm, faces=bm.faces)
    bm.to_mesh(mesh); bm.free()
    for p in mesh.polygons: p.use_smooth = smooth
    if smooth: mesh.set_sharp_from_angle(angle=math.radians(38))
    mesh.materials.append(paint)
    ob = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(ob)
    return ob


def material():
    m = bpy.data.materials.new('M_BulletMarks')
    m.use_nodes = True
    n, l = m.node_tree.nodes, m.node_tree.links
    p = n['Principled BSDF']
    def tex(tag, data):
        t = n.new('ShaderNodeTexImage')
        t.image = bpy.data.images.load(str(HERE / f'T_BulletMarks_{tag}.png'))
        if data: t.image.colorspace_settings.name = 'Non-Color'
        return t
    c, nm, o = tex('BaseColor', 0), tex('Normal', 1), tex('ORM', 1)
    cut = n.new('ShaderNodeMath'); cut.operation = 'GREATER_THAN'; cut.inputs[1].default_value = .4
    split, bump = n.new('ShaderNodeSeparateColor'), n.new('ShaderNodeNormalMap')
    l.new(c.outputs['Color'], p.inputs['Base Color']); l.new(c.outputs['Alpha'], cut.inputs[0]); l.new(cut.outputs[0], p.inputs['Alpha'])
    l.new(o.outputs['Color'], split.inputs[0]); l.new(split.outputs[1], p.inputs['Roughness']); l.new(split.outputs[2], p.inputs['Metallic'])
    l.new(nm.outputs['Color'], bump.inputs['Color']); l.new(bump.outputs[0], p.inputs['Normal'])
    return m


paint = material()
parts = {}
for row, surface in enumerate(SURFACES):
    for col in range(3):
        bm = bmesh.new()
        uv = bm.loops.layers.uv.new('UVMap')
        s = SIZE[row] / 2
        f = bm.faces.new([bm.verts.new((x * s, y * s, 0)) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
        for loop, (x, y) in zip(f.loops, ((0, 0), (1, 0), (1, 1), (0, 1))):
            loop[uv].uv = ((col + x) / 4, 1 - (row + 1 - y) / 4)
        parts[f'SM_Mark_{surface}{col}'] = finish(f'SM_Mark_{surface}{col}', bm, False)
SIDES = 12
for name, rings in ROUNDS.items():
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new('UVMap')
    rows = [[bm.verts.new((r * math.cos(k * math.tau / SIDES), r * math.sin(k * math.tau / SIDES), z)) for k in range(SIDES)] if r
            else [bm.verts.new((0, 0, z))] for z, r, _ in rings]
    for i in range(len(rows) - 1):
        a, b, band = rows[i], rows[i + 1], rings[i][2]
        for k in range(SIDES):
            q = (k + 1) % SIDES
            face = bm.faces.new((a[k], a[q], b[q], b[k]) if len(b) > 1 else (a[k], a[q], b[0]))
            spots = [(k, 0), (k + 1, 0), (k + 1, 1), (k, 1)] if len(b) > 1 else [(k, 0), (k + 1, 0), (k + .5, 1)]
            for loop, (u, v) in zip(face.loops, spots):
                loop[uv].uv = (.78 + .19 * u / SIDES, 1 - (band + .3 + .4 * v) / 8)
    bm.normal_update()
    parts[f'SM_Round_{name}'] = finish(f'SM_Round_{name}', bm, True)

triangles = {}
for name, ob in parts.items():
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True); bpy.context.view_layer.objects.active = ob
    triangles[name] = len(ob.data.polygons)
    scene.unit_settings.scale_length = .01
    bpy.ops.export_scene.fbx(filepath=str(HERE / f'fbx/{name}.fbx'), use_selection=True, object_types={'MESH'}, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_NONE', axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', use_tspace=True,
                             bake_anim=False, add_leaf_bones=False)
    ob.hide_render = True
(HERE / 'fbx/triangles.json').write_text(json.dumps(triangles, indent=1) + '\n', newline='\n')

# Review sheet: every calibre on every surface, then the wall from the shoulder camera of the game.
AMMO = {'Pistol': 1., 'SMG': .86, 'Rifle': 1.04, 'Sniper': 1.42, 'Shotgun': .58}
dice = random.Random(4)
scene.collection.objects.link(root := bpy.data.objects.new('Review', None))


def flat(name, colour, rough, metal=0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    p = m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = (*colour, 1); p.inputs['Roughness'].default_value = rough; p.inputs['Metallic'].default_value = metal
    return m


def slab(x0, x1, y0, y1, mat):
    me = bpy.data.meshes.new('wall'); me.from_pydata([(x0, y0, 0), (x1, y0, 0), (x1, y1, 0), (x0, y1, 0)], [], [(0, 1, 2, 3)])
    me.materials.append(mat); scene.collection.objects.link(bpy.data.objects.new('wall', me))


def put(name, matrix):
    ob = bpy.data.objects.new(name, parts[name].data); ob.matrix_world = matrix; scene.collection.objects.link(ob)


def mark(row, ammo, x, y, lift=.25):
    turn = dice.uniform(-.17, .17) if SURFACES[row] == 'Wood' else dice.uniform(0, math.tau)
    k = AMMO[ammo] * dice.uniform(.92, 1.1)
    put(f'SM_Mark_{SURFACES[row]}{dice.randrange(3)}', Matrix.Translation((x, y, lift)) @ Matrix.Rotation(turn, 4, 'Z') @ Matrix.Scale(k, 4))
    if SURFACES[row] == 'Glass': return
    lean, way = math.radians(dice.uniform(8, 24)), dice.uniform(0, math.tau)
    put(f'SM_Round_{ammo}', Matrix.Translation((x, y, lift)) @ Matrix.Rotation(lean, 4, Vector((math.cos(way), math.sin(way), 0))))


walls = [flat('render', (.72, .44, .20), .9), flat('door', (.05, .13, .25), .5, .3), flat('pane', (.03, .06, .08), .1), flat('oak', (.20, .095, .04), .6)]
for row in range(4):
    top = -row * 24
    slab(-62, 62, top - 11.8, top + 11.8, walls[row])
    for i, ammo in enumerate(AMMO):
        x = -48 + i * 24
        if ammo == 'Shotgun':
            for k in range(8):
                a = k * math.tau / 7
                mark(row, ammo, x + (6.8 * math.cos(a) if k < 7 else 0), top + (6.8 * math.sin(a) if k < 7 else 0), .25 + k * .01)
        else: mark(row, ammo, x, top)
# The wall of the shot, away from the sheet.
slab(700, 1500, -300, 300, walls[0])
for i, ammo in enumerate(('Rifle', 'Rifle', 'Rifle', 'Rifle', 'Rifle', 'Pistol', 'Pistol', 'Sniper', 'SMG', 'SMG')):
    mark(0, ammo, 1040 + (i % 4) * 26 + dice.uniform(-7, 7), 20 - (i // 4) * 26 + dice.uniform(-7, 7), .25 + i * .01)
for k in range(8):
    a = k * math.tau / 7
    mark(0, 'Shotgun', 1190 + (15 * math.cos(a) if k < 7 else 0), -5 + (15 * math.sin(a) if k < 7 else 0), .25 + k * .01)

sun = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN')); sun.data.energy = 3.4; sun.data.angle = .02
sun.rotation_euler = Euler((math.radians(-48), math.radians(-30), 0)); scene.collection.objects.link(sun)
world = bpy.data.worlds.new('sky'); scene.world = world; world.use_nodes = True
world.node_tree.nodes['Background'].inputs[0].default_value = (.55, .68, .85, 1); world.node_tree.nodes['Background'].inputs[1].default_value = .75
scene.render.engine = 'CYCLES'; scene.cycles.samples = 20; scene.cycles.use_denoising = False; scene.cycles.transparent_max_bounces = 16
scene.view_settings.view_transform = 'Standard'


def shoot(name, at, target, fov, w, h):
    cam = bpy.data.objects.new(name, bpy.data.cameras.new(name)); scene.collection.objects.link(cam)
    cam.data.angle = math.radians(fov); cam.data.clip_end = 5000; cam.location = at
    cam.rotation_euler = (Vector(target) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
    scene.camera = cam; scene.render.resolution_x, scene.render.resolution_y = w, h
    scene.render.filepath = str(OUT / f'{name}.png'); bpy.ops.render.render(write_still=True)


shoot('sheet', (0, -62, 175), (0, -37, 0), 42, 1500, 1200)
shoot('game', (1100, 0, 330), (1100, 0, 0), 34, 1280, 720)
