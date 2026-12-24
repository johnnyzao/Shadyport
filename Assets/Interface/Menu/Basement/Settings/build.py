"""Electrical panel of the SETTINGS page, light version of the preview approved on 2026-12-23.  blender -b -P build.py [-- check]

Metres; x to the right, z up, -y towards the player. The origin is the middle of the plate, where the game writes the page.
One unit of the page is half a millimetre. The lid has its origin on the hinge line and lies open to the right; the latch turns on its own middle.
It wears the paint of the key cabinet (Guild/T_GuildSkin.png), so it brings no picture of its own. Writes fbx/ and pose.json.
"""
import bpy, bmesh, json, math, os, sys
from mathutils import Vector, Matrix
HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/') + '/'
bpy.ops.wm.read_factory_settings(use_empty=True)
D, S = bpy.data, bpy.context.scene
U, pi = .0005, math.pi
L, R, T, B = 170, 1750, 92, 1008            # frame, in units of the page
MID = (960, 550)
HINGE = (R + 14, 550, 62)                   # x, y and how far in front of the plate
WIDE, HIGH = R - L + 34, B - T + 30
P = lambda x, y, out=0: ((x - MID[0]) * U, -out * U, (MID[1] - y) * U)
PATCH = ('steel', 'brass', 'gold', 'hook', 'black', 'teal', 'red', 'kraft', 'string', 'dark')


def spot(m):
    i = PATCH.index(m); return lambda v: ((i + .5 + .40 * math.sin(v[0] * 95 + v[1] * 40)) / 16, .03 + .025 * math.sin(v[2] * 55))


paint = lambda v: (.5 + v[0] * 1.16, .56 + v[2] * 1.3 + v[1] * .5)


class Mesh:
    def __init__(s): s.v, s.f, s.uv, s.smooth = [], [], [], []
    def add(s, vs, fs, uv, smooth=False):
        n = len(s.v); s.v += [tuple(v) for v in vs]
        for f in fs: s.f.append([n + i for i in f]); s.smooth.append(smooth); s.uv.append([uv(vs[i]) for i in f])
    def box(s, x, y, w, h, near, far, uv, drop=''):
        """Middle and size on the page; near and far are distances in front of the plate. In drop, f is the face at near and b the one at far."""
        a, b = P(x - w / 2, y + h / 2, far), P(x + w / 2, y - h / 2, near)
        vs = [((a, b)[i][0], (b, a)[j][1], (a, b)[k][2]) for k in (0, 1) for j in (1, 0) for i in (0, 1)]
        fs = dict(d=(0, 2, 3, 1), u=(4, 5, 7, 6), f=(2, 3, 7, 6), b=(0, 4, 5, 1), l=(0, 4, 6, 2), r=(1, 3, 7, 5)); s.add(vs, [f for k, f in fs.items() if k not in drop], uv)
    def tube(s, a, b, r, uv, sides=10, r2=None):
        a, b = Vector(a), Vector(b); way = (b - a).normalized(); side = way.orthogonal().normalized(); up = way.cross(side)
        vs = [p + (side * math.cos(2 * pi * k / sides) + up * math.sin(2 * pi * k / sides)) * q * U for p, q in ((a, r), (b, r2 or r)) for k in range(sides)]
        s.add(vs, [(k, (k + 1) % sides, sides + (k + 1) % sides, sides + k) for k in range(sides)], uv, True); s.add(vs, [tuple(range(sides, 2 * sides)), tuple(reversed(range(sides)))], uv)
    def object(s, name, solid=True):
        me = D.meshes.new(name); me.from_pydata(s.v, [], s.f); l = me.uv_layers.new(name='UVMap')
        for p, uv, sm in zip(me.polygons, s.uv, s.smooth):
            p.use_smooth = sm
            for i, u in zip(p.loop_indices, uv): l.data[i].uv = u
        bm = bmesh.new(); bm.from_mesh(me)
        if solid: bmesh.ops.recalc_face_normals(bm, faces=[f for f in bm.faces if any(len(e.link_faces) > 1 for e in f.edges)])  # a loose face keeps its own side
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4]); bm.to_mesh(me); bm.free()
        o = D.objects.new(name, me); S.collection.objects.link(o); return o


OBJ = {}
b = Mesh()
# Frame: one profile round the plate, with a narrow bevel that catches the lamp.
PROFILE = [(-11, 1), (-11, 12), (-8, 15), (8, 15), (11, 12), (11, -190)]
ring = [P(x, y, out) for t, out in PROFILE for x, y in ((L - t, T - t), (R + t, T - t), (R + t, B + t), (L - t, B + t))]
b.add(ring, [(i * 4 + k, i * 4 + (k + 1) % 4, i * 4 + 4 + (k + 1) % 4, i * 4 + 4 + k) for i in range(len(PROFILE) - 1) for k in range(4)], paint)
for x, r in ((620, 16), (668, 16), (1290, 24)):
    b.tube(P(x, 82, -90), P(x, -1440, -90), r, spot('steel'), 12); e = 2 * (x == 668); b.tube(P(x, 80 - e, -90), P(x, 62 - e, -90), r * 1.7, spot('steel'), 12)
for x in (644, 1290): b.box(x, -20, 134 if x == 644 else 86, 16, -60, -190, spot('steel'), 'b')
for y in (210, 890): b.tube(P(HINGE[0], y - 38, HINGE[2] - 14), P(HINGE[0], y + 38, HINGE[2] - 14), 13, spot('steel'), 10); b.box(HINGE[0] - 8, y, 14, 70, HINGE[2] - 16, 10, spot('steel'))
OBJ['SM_PanelBody'] = b

d = Mesh(); X = lambda x: MID[0] + x                  # the lid: x runs away from the hinge, its outside is the far side
d.box(X(WIDE / 2), 550, WIDE, HIGH, 8, 0, paint)
for s in (-1, 1): d.box(X(WIDE / 2), 550 + s * (HIGH / 2 - 6), WIDE, 12, 44, 8, paint, 'b')
for x in (6, WIDE - 6): d.box(X(x), 550, 12, HIGH - 24, 44, 8, paint, 'b')
d.box(X(60), 550, 16, HIGH - 60, 24, 8, paint, 'b')
for g in (-1, 1):
    for k in range(6):
        y = 550 + g * (HIGH / 2 - 150) - g * k * 20
        d.box(X(WIDE / 2), y, WIDE * .34, 6, 0, -8, paint, 'f'); d.box(X(WIDE / 2), y + 7, WIDE * .34, 7, 0, -1, spot('black'), 'fudlr')
bolt = [(14, -62), (-30, 10), (-3, 10), (-14, 62), (30, -12), (3, -12)]
d.add([P(X(WIDE / 2) - x * 1.15, 550 + y * 1.15, -1.5) for x, y in bolt], [(5, 2, 1, 0), (4, 3, 2, 5)], spot('kraft'))
d.tube(P(X(WIDE - 74), 550, 0), P(X(WIDE - 74), 550, -10), 40, spot('steel'), 24)
OBJ['SM_PanelLid'] = d
h = Mesh(); h.tube(P(960, 550, -8), P(960, 550, -16), 13, spot('black'), 12); h.box(960, 550, 24, 128, -14, -34, spot('black')); OBJ['SM_PanelLatch'] = h
f = Mesh(); f.add([P(L, B, 1.5), P(R, B, 1.5), P(R, T, 1.5), P(L, T, 1.5)], [(0, 1, 2, 3)], lambda v: ((v[0] / U + MID[0] - L) / (R - L), (v[2] / U + B - MID[1]) / (B - T))); OBJ['SM_PanelPage'] = f

os.makedirs(HERE + 'fbx', exist_ok=True); tris, made = {}, {}
for name, m in OBJ.items():
    o = made[name] = m.object(name, name != 'SM_PanelPage'); o.data.materials.append(D.materials.get('m') or D.materials.new('m')); tris[name] = sum(len(p.vertices) - 2 for p in o.data.polygons)
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=HERE + f'fbx/{name}.fbx', use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_mesh_modifiers=True, bake_anim=False, add_leaf_bones=False)
ue = lambda v: [round(v[1] * 100, 3), round(v[0] * 100, 3), round(v[2] * 100, 3)]       # X away from the player, Y right, centimetres
json.dump(dict(triangles=tris, total=sum(tris.values()), unit=U * 100, hinge=ue(P(*HINGE)), latch=ue(P(X(WIDE - 74), 550, 0)), open=16), open(HERE + 'pose.json', 'w'), indent=1)
print('PANEL', tris, sum(tris.values()))

if 'check' in sys.argv:
    sys.path[:0] = [HERE + '../../../../../output/wardrobe-01']
    from lib import setup, room, light, look, shoot
    m = D.materials['m']; m.use_nodes = True; t = m.node_tree; i = t.nodes.new('ShaderNodeTexImage'); i.image = D.images.load(HERE + '../Guild/T_GuildSkin.png'); i.image.alpha_mode = 'CHANNEL_PACKED'; q = t.nodes['Principled BSDF']; q.inputs['Roughness'].default_value = .5
    t.links.new(i.outputs[0], q.inputs['Base Color']); t.links.new(i.outputs[1], q.inputs['Metallic'])
    e = D.materials.new('page'); e.use_nodes = True; t = e.node_tree; i = t.nodes.new('ShaderNodeTexImage'); i.image = D.images.load(HERE + 'T_PanelPlate.png'); q = t.nodes.new('ShaderNodeEmission'); t.links.new(i.outputs[0], q.inputs[0]); t.links.new(q.outputs[0], t.nodes['Material Output'].inputs[0])
    made['SM_PanelPage'].data.materials[0] = e; cam = setup(960, 540, 32); room(); at = Matrix.Translation((0, 3.985, 1.55))
    light('SPOT', (-1.15, 2.6, 2.55), (0, 4, 1.55), (1, .82, .62), 178, .012, None, 34, .85)
    for n, a in (('shut', 180), ('half', 100), ('open', 16)):
        lid = at @ Matrix.Translation(P(*HINGE)) @ Matrix.Rotation(math.radians(-a), 4, 'Z')
        for name, o in made.items(): o.matrix_world = lid if 'Lid' in name else lid @ Matrix.Translation(P(X(WIDE - 74), 550, 0)) @ Matrix.Rotation(pi / 2 * (a < 180), 4, 'Y') if 'Latch' in name else at
        look(cam, (-.17, 3.985 - (1.4 if n == 'open' else 2.6), 1.59), (0, 3.98, 1.55), 50, (0, 3.98, 1.55), 16); shoot(HERE + f'../../../../../output/settings-menu-01/prova/check-{n}.png')
