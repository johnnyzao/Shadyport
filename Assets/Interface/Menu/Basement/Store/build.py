"""Light model of the hard case of the STORE page.

blender -b -P build.py [-- code] [-- check]
Writes fbx/, pose.json and, with code, Source/Shadyport/UI/ShadyportStoreSpots.inl. Run textures.py first.
Metres, Blender axes: X right, Y away from the player, Z up. The origin is the hinge line at the level of the bench.
"""
import json
import math
import os
import random
import sys
import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.geometry import tessellate_polygon

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/') + '/'
ROOT = os.path.abspath(HERE + '../../../../..').replace('\\', '/') + '/'
bpy.ops.wm.read_factory_settings(use_empty=True)
D, S, pi = bpy.data, bpy.context.scene, math.pi
rad = math.radians
W, DP, HB, HL, OPEN = 1.12, .42, .115, .05, 105
FZ = HB - .014                          # top of the foam
CUT = json.load(open(HERE + 'cutouts.json'))
LONG, OUTLINE = CUT['long'], CUT['outline']
FINISH = ('MK4A', 'AWX', 'DesertHawk', 'KA47', 'MX7', 'R880')      # order of the finishes of the store
CX, CY = -.112, dict(MK4A=-.198, AWX=-.215, DesertHawk=-.215, KA47=-.20, MX7=-.205, R880=-.215)
SHEET = (2048, 1460)                    # the one picture written by the game
LIDPX = 1900                            # pixels for each metre of the lid

# ---- skin: places of T_StoreSkin.png, in pixels
PX = lambda x, y: (x / 1024, 1 - y / 1024)
PATCH = ('alu', 'steel', 'rubber', 'deep', 'cord', 'paper', 'kraft', 'gold')
def patch(name):
    i = PATCH.index(name)
    return lambda v: PX(336 + i * 72 + 32 + 28 * math.sin(v[0] * 41 + v[2] * 23), 612 + 92 * math.sin(v[1] * 37 + v[0] * 9))
foam = lambda v: PX(min(1023, max(1, (v[0] + W / 2) / W * 1024)), min(391, max(1, -v[1] / W * 1024)))
shell = lambda v: PX((v[0] - v[1] + W / 2 + .1) % 1.12 / 1.12 * 1022 + 1, 398 + min(.12, abs(v[2])) / .1225 * 108)


class Mesh:
    def __init__(s): s.v, s.f, s.uv, s.smooth = [], [], [], []
    def add(s, vs, fs, uv, smooth=False, m=None):
        n = len(s.v); m = m or Matrix(); s.v += [tuple(m @ Vector(v)) for v in vs]
        for f in fs:
            s.f.append([n + i for i in f]); s.smooth.append(smooth); s.uv.append([uv(vs[i]) if callable(uv) else uv for i in f])
    def box(s, c, size, uv, m=None, drop=''):
        x, y, z = (a / 2 for a in size); vs = [(c[0] + i * x, c[1] + j * y, c[2] + k * z) for k in (-1, 1) for j in (-1, 1) for i in (-1, 1)]
        fs = dict(d=(0, 2, 3, 1), u=(4, 5, 7, 6), f=(0, 1, 5, 4), b=(2, 6, 7, 3), l=(0, 4, 6, 2), r=(1, 3, 7, 5)); s.add(vs, [f for k, f in fs.items() if k not in drop], uv, False, m)
    def tube(s, points, r, uv, sides=6):
        n = len(points); pts = [Vector(p) for p in points]; vs = []; side = None
        for i, p in enumerate(pts):
            way = (pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)]).normalized(); side = (side - way * side.dot(way) if side else way.orthogonal()).normalized(); up = way.cross(side)
            vs += [p + (side * math.cos(2 * pi * k / sides) + up * math.sin(2 * pi * k / sides)) * r for k in range(sides)]
        s.add(vs, [(i * sides + k, i * sides + (k + 1) % sides, (i + 1) * sides + (k + 1) % sides, (i + 1) * sides + k) for i in range(n - 1) for k in range(sides)], uv, True)
        s.add(vs[-sides:], [tuple(range(sides))], uv); s.add(vs[:sides], [tuple(reversed(range(sides)))], uv)
    def object(s, name):
        me = D.meshes.new(name); me.from_pydata(s.v, [], s.f); l = me.uv_layers.new(name='UVMap')
        for p, uv, sm in zip(me.polygons, s.uv, s.smooth):
            p.use_smooth = sm
            for i, u in zip(p.loop_indices, uv): l.data[i].uv = u
        bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4]); bm.to_mesh(me); bm.free()
        o = D.objects.new(name, me); S.collection.objects.link(o); return o


OBJ, SPOT = {}, []


# ---- the case and its lid
def half(m, z0, h, up):
    """Shell of black panels with aluminium edges. z0 = low side."""
    m.box((0, -DP / 2, z0 + (.004 if up else h - .004)), (W, DP, .008), shell)
    for y in (-.004, -DP + .004): m.box((0, y, z0 + h / 2), (W, .008, h), shell)
    for x in (-W / 2 + .004, W / 2 - .004): m.box((x, -DP / 2, z0 + h / 2), (.008, DP, h), shell)
    a, s, far = patch('alu'), patch('steel'), z0 if up else z0 + h
    for z in (z0 + .005, z0 + h - .005):
        for y in (0, -DP): m.box((0, y, z), (W, .013, .014), a)
        for x in (-W / 2, W / 2): m.box((x, -DP / 2, z), (.013, DP, .014), a)
    for x in (-W / 2, W / 2):
        for y in (0, -DP):
            m.box((x, y, z0 + h / 2), (.0135, .0135, h), a)
            sx, sy = (-1 if x > 0 else 1), (-1 if y == 0 else 1)
            m.box((x + sx * .012, y + sy * .012, far + (.011 if up else -.011)), (.044, .044, .024), s)


def case():
    m = Mesh(); half(m, 0, HB, True); a, s, r = patch('alu'), patch('steel'), patch('rubber')
    for x in (-.33, .33):
        m.box((x, -DP - .007, HB - .030), (.062, .008, .062), s); m.box((x, -DP - .013, HB - .020), (.044, .010, .040), a); m.box((x, -DP - .019, HB - .034), (.030, .005, .010), s)
        m.box((x, .006, HB), (.09, .010, .05), s)
    for x in (-.085, .085): m.box((x, -DP - .010, .060), (.024, .018, .030), s)
    m.tube([(-.094, -DP - .026, .052), (.094, -DP - .026, .052)], .0115, r, 8)
    OBJ['SM_StoreCase'] = m
    m = Mesh(); half(m, 0, HL, False); m.box((0, -DP / 2, HL / 2 + .006), (W - .02, DP - .02, HL - .014), foam, drop='u'); OBJ['SM_StoreLid'] = m
    m = Mesh(); [m.tube([(x, 0, 0), (x, 0, 1)], .003, s, 6) for x in (-W / 2 + .018, W / 2 - .018)]; OBJ['SM_StoreStruts'] = m


# ---- foam: a flat top with wells
def slab(wells=()):
    """wells: outlines seen from above, counter-clockwise, and their depth."""
    m = Mesh(); x, y0, y1 = W / 2 - .01, -DP + .01, -.01
    rings = [[(-x, y0), (x, y0), (x, y1), (-x, y1)]] + [list(p) for p, _ in wells]
    for r in rings[1:]:
        if sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(r, r[1:] + r[:1])) < 0: r.reverse()
    flat = [(*p, FZ) for r in rings for p in r]
    fs = tessellate_polygon([[Vector((*p, 0)) for p in r] for r in rings])
    up = lambda f: f if (Vector(flat[f[1]]) - Vector(flat[f[0]])).cross(Vector(flat[f[2]]) - Vector(flat[f[0]])).z > 0 else f[::-1]
    m.add(flat, [up(tuple(f)) for f in fs], foam)
    for r, (_, deep) in zip(rings[1:], wells):
        n = len(r); lip = [(*p, FZ) for p in r] + [(*p, FZ - deep) for p in r]
        dark = lambda v: patch('deep')(v) if v[2] < FZ - .001 else foam(v)
        m.add(lip, [(i, n + i, n + (i + 1) % n, (i + 1) % n) for i in range(n)], dark)
        base = lip[n:]; m.add(base, [up2(f, base) for f in tessellate_polygon([[Vector((*p, 0)) for p in r]])], patch('rubber'))
    return m


def up2(f, vs): return tuple(f) if (Vector(vs[f[1]]) - Vector(vs[f[0]])).cross(Vector(vs[f[2]]) - Vector(vs[f[0]])).z > 0 else tuple(f[::-1])
rect = lambda x0, x1, y0, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def cord(m, b, c):
    """String from the hole of the tag, over the foam."""
    a = Vector((.425, -.168, FZ + .056)); b, c = Vector(b), Vector(c)
    m.tube([a * (1 - t) ** 2 + b * 2 * t * (1 - t) + c * t * t for t in (i / 9 for i in range(10))], .0014, patch('cord'), 4)


CR, CT = .0265, .0033
def face_uv(x, y): return PX(128 + x / CR * 126, 640 - y / CR * 126)


def coin(m, at, turn, sides=16):
    ring = [(CR * math.cos(2 * pi * k / sides), CR * math.sin(2 * pi * k / sides)) for k in range(sides)]; k = Matrix.Translation(at) @ turn
    m.add([(*p, CT / 2) for p in ring], [tuple(range(sides))], lambda v: face_uv(v[0], v[1]), False, k)
    m.add([(*p, z) for z in (-CT / 2, CT / 2) for p in ring], [(i, (i + 1) % sides, sides + (i + 1) % sides, sides + i) for i in range(sides)], patch('gold'), True, k)


def roll(m, x, y, n, lean=22, sides=20):
    """Coins on their edge, leaning back: the first one shows its face."""
    up = Vector((0, math.sin(rad(lean)), math.cos(rad(lean)))); long = n * (CT + .0001); at = Vector((x, y, FZ + .012))
    ring = [(CR * math.cos(2 * pi * k / sides), CR * math.sin(2 * pi * k / sides)) for k in range(sides)]
    place = lambda p, d: at + Vector((p[0], d, 0)) + up * p[1]
    uv = {}
    front = [place(p, 0) for p in ring]; n0 = len(m.v)
    m.v += [tuple(v) for v in front]; m.f.append([n0 + i for i in range(sides)]); m.smooth.append(False); m.uv.append([face_uv(*p) for p in ring])
    n0 = len(m.v); m.v += [tuple(place(p, d)) for d in (0, long) for p in ring]; far = 512 + n / 60 * 512
    for i in range(sides):
        j = (i + 1) % sides; m.f.append([n0 + j, n0 + i, n0 + sides + i, n0 + sides + j]); m.smooth.append(True)
        a, b = 266 + 60 * i / sides, 266 + 60 * (i + 1) / sides; m.uv.append([PX(b, 513), PX(a, 513), PX(a, min(1022, far)), PX(b, min(1022, far))])


def foams():
    for i, n in enumerate(FINISH):
        out = [(x + CX, y + CY[n]) for x, y in OUTLINE[n]]; m = slab([(out, .05)]); r = CX + LONG[n] / 2 - .02
        cord(m, (.40, -.10, FZ + .11), ((r + .36) / 2 + .02 if n != 'MK4A' else .262, -.11 if n != 'MK4A' else -.16, FZ + .004)); OBJ[f'SM_StoreFoam{i}'] = m
    q = random.Random(4)
    for i, n in enumerate((0, 10, 15)):
        cx = -.20; wells = [(rect(cx - .18, cx + .18, -.355, -.10), .03)] + [(rect(.03, .285, -.345 + k * .10, -.265 + k * .10), .022) for k in range((n + 9) // 10)]
        m = slab(wells); m.box((cx, -.19, FZ - .003), (.30, .12, .05), foam)
        for k in range(n):
            c = k % 10; coin(m, (.062 + c * .0212, -.305 + k // 10 * .10 + q.uniform(-.002, .002), FZ - .004 + (.004 if c else 0)), Matrix.Rotation(rad(-9 if c else 0), 4, 'Y') @ Matrix.Rotation(rad(14), 4, 'X') @ Matrix.Rotation(q.uniform(-.25, .25), 4, 'Z'))
        cord(m, (.36, -.06, FZ + .11), (-.03, -.13, FZ + .09)); OBJ[f'SM_StoreOffer{i}'] = m
    xs = [(i - 2.5) * .172 - (.012 if i < 5 else 0) for i in range(6)]; count = (2, 5, 10, 22, 57, 120)
    lanes = [(x + d, min(n, 60)) for x, n in zip(xs, count) for d in ((-.0285, .0285) if n > 60 else (0,))]
    m = slab([(rect(x - .0278, x + .0278, -.268, -.040), .020) for x, _ in lanes]); [roll(m, x, -.254, n) for x, n in lanes]; OBJ['SM_StoreRolls'] = m
    m = slab([(rect(-.27, .27, -.37, -.06), .02)]); q = random.Random(7)
    for x in (-.40, .40):
        m.box((x, -.21, FZ + .006), (.10, .10, .012), patch('steel')); m.tube([(x, -.21, FZ), (x, -.21, FZ + .12)], .0022, patch('steel'), 5)
        for k in range(9 if x < 0 else 5):
            m.box((0, 0, 0), (.12, .085, .0008), patch('paper' if k % 3 else 'kraft'), Matrix.Translation((x + q.uniform(-.006, .006), -.21 + q.uniform(-.006, .006), FZ + .018 + k * .006)) @ Matrix.Rotation(q.uniform(-.5, .5), 4, 'Z') @ Matrix.Rotation(q.uniform(-.09, .09), 4, 'X'), 'd')
    OBJ['SM_StoreSpikes'] = m; OBJ['SM_StoreBlank'] = slab()


# ---- what the game prints
LID = Matrix.Translation((0, 0, HB)) @ Matrix.Rotation(rad(-OPEN), 4, 'X')
FACE = Matrix.Translation((0, -DP / 2, -.0005)) @ Matrix.Rotation(pi, 4, 'X')
STEEL = (2040, 4)                       # small patch of the picture that is always grey
uvp = lambda x, y: (x / SHEET[0], 1 - y / SHEET[1])


def note(name, frame, w, h, area, raised=0):
    """Remember where a sheet lies with the case open: middle, half of its width, half of its height."""
    a, r, u = frame @ Vector((0, 0, raised)), frame.to_3x3() @ Vector((w / 2, 0, 0)), frame.to_3x3() @ Vector((0, h / 2, 0))
    SPOT.append((name, a, r, u, [round(v) for v in area]))


def sheet(m, place, w, h, area, thick, cut=0):
    """Flat print with its edges. area: pixels of the picture."""
    x, y, pw, ph = area; pts = [(-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, h / 2 - cut), (w / 2 - cut, h / 2), (-w / 2 + cut, h / 2), (-w / 2, h / 2 - cut)] if cut else [(-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, h / 2), (-w / 2, h / 2)]
    uv = lambda v: uvp(x + min(max(v[0] / w + .5, .004), .996) * pw, y + min(max(.5 - v[1] / h, .004), .996) * ph); n = len(pts)
    m.add([(*p, 0) for p in pts], [tuple(range(n))], uv, False, place)
    m.add([(*p, z) for z in (0, -thick) for p in pts], [(i, n + i, n + (i + 1) % n, (i + 1) % n) for i in range(n)], uv, False, place)


def on_lid(m, name, x, y, w, h, clips=0):
    area = ((x - w / 2 + .5350) * LIDPX, (.1935 - y - h / 2) * LIDPX, w * LIDPX, h * LIDPX); at = FACE @ Matrix.Translation((x, y, .0056))
    sheet(m, at, w, h, area, .005); note(name, LID @ at, w, h, area)
    for c in range(clips): m.box(((c - (clips - 1) / 2) * .4, h / 2 - .003, .004), (.05, .014, .008), uvp(*STEEL), at)


def prints():
    m = Mesh(); [on_lid(m, f'Tab{i}', (i - 2) * .186, .176, .166, .0304) for i in range(5)]; OBJ['SM_StorePrintTabs'] = m
    m = Mesh(); [on_lid(m, f'Plate{i}', (i % 3 - 1) * .345, .078 - i // 3 * .166, .322, .1454) for i in range(6)]; OBJ['SM_StorePrintFinishes'] = m
    m = Mesh(); [on_lid(m, f'Offer{i}', (i - 1) * .345, -.012, .322, .2934) for i in range(3)]; OBJ['SM_StorePrintOffers'] = m
    m = Mesh(); on_lid(m, 'Want', -.345, -.012, .322, .1454); on_lid(m, 'Exact', 0, -.018, .300, .2734, 1); OBJ['SM_StorePrintWant'] = m
    m = Mesh(); on_lid(m, 'Origins', .345, -.018, .300, .2734, 1); OBJ['SM_StorePrintOrigins'] = m
    m = Mesh(); [on_lid(m, f'Mini{i}', -.414 + i % 2 * .243, .092 - i // 2 * .115, .232, .10476) for i in range(6)]; on_lid(m, 'Sets', .262, -.020, .51, .340, 2); OBJ['SM_StorePrintCollection'] = m
    m = Mesh(); on_lid(m, 'List', 0, -.020, 1.0, .340, 2); OBJ['SM_StorePrintList'] = m
    low = 742
    m = Mesh(); w = .175; h = w * 1380 / 1020; area = (2, low, 525, 710); sheet(m, Matrix(), w, h, area, .0012, w * 160 / 1020); OBJ['SM_StorePrintTag'] = m
    note('Tag', Matrix.Translation((.425, -.262, FZ + .034)) @ Matrix.Rotation(rad(3), 4, 'Z') @ Matrix.Rotation(rad(15), 4, 'X'), w, h, area)
    m = Mesh(); at = Matrix.Translation((-.20, -.225, FZ + .045)) @ Matrix.Rotation(rad(1.5), 4, 'Z') @ Matrix.Rotation(rad(24), 4, 'X'); area = (532, low, 1130, 710); sheet(m, at, .340, .2139, area, .004); note('Card', at, .340, .2139, area); OBJ['SM_StorePrintCard'] = m
    m = Mesh(); q = random.Random(5)
    for i in range(6):
        x = (i - 2.5) * .172 - (.012 if i < 5 else 0); a = rad(20); at = Matrix.Translation((x, -.350, FZ + .0887 / 2 * math.sin(a) + .002)) @ Matrix.Rotation(rad(q.uniform(-1, 1)), 4, 'Z') @ Matrix.Rotation(a, 4, 'X')
        area = (532 + i % 3 * 504, low + i // 3 * 344, 500, 336); sheet(m, at, .132, .0887, area, .001); note(f'Pack{i}', at, .132, .0887, area)
    OBJ['SM_StorePrintPacks'] = m
    m = Mesh(); at = Matrix.Translation((0, -.215, FZ + .036)) @ Matrix.Rotation(rad(-.8), 4, 'Z') @ Matrix.Rotation(rad(17), 4, 'X'); area = (532, low, 1230, 701); sheet(m, at, .50, .285, area, .001); note('Slip', at, .50, .285, area); OBJ['SM_StorePrintSlip'] = m


case(); foams(); prints()
os.makedirs(HERE + 'fbx', exist_ok=True); tris, made = {}, {}
for name, m in OBJ.items():
    o = made[name] = m.object(name); o.data.materials.append(D.materials.get('m') or D.materials.new('m')); tris[name] = sum(len(p.vertices) - 2 for p in o.data.polygons)
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=HERE + f'fbx/{name}.fbx', use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_mesh_modifiers=True, bake_anim=False, add_leaf_bones=False)
t = lambda *names: sum(tris['SM_Store' + n] for n in names)
always = t('Case', 'Lid', 'Struts', 'PrintTabs')
page = dict(finishes=always + t('PrintFinishes', 'PrintTag') + max(t(f'Foam{i}') for i in range(6)), offers=always + t('PrintOffers', 'PrintTag', 'PrintCard') + max(t(f'Offer{i}') for i in range(3)),
            credits=always + t('PrintWant', 'PrintOrigins', 'PrintPacks', 'Rolls'), collection=always + t('PrintCollection', 'PrintTag') + max(t(f'Foam{i}') for i in range(6)), receipts=always + t('PrintList', 'PrintSlip', 'Spikes'))
ue = lambda v: [round(v[1] * 100, 3), round(v[0] * 100, 3), round(v[2] * 100, 3)]         # X away from the player, Y right, centimetres
json.dump(dict(triangles=tris, page=page, sheet=SHEET, open=OPEN, lid=ue((0, 0, HB)), tag=ue((.425, -.262, FZ + .034)), strut=[ue((0, -.16, HB - .004)), ue((0, -.1307, -.0143))],
               weapon=[[*ue((CX, CY[n], FZ - .012)), LONG[n] * 100] for n in FINISH]), open(HERE + 'pose.json', 'w'), indent=1)
if 'code' in sys.argv:
    row = lambda s: 'STORE_SPOT(%s, %s, %s)' % (s[0], ', '.join(','.join('%g' % c for c in ue(v)) for v in s[1:4]), ','.join(map(str, s[4])))
    ink = json.load(open(HERE + 'ink.json', encoding='utf-8'))
    open(ROOT + 'Source/Shadyport/UI/ShadyportStoreSpots.inl', 'w', newline='\n', encoding='utf-8').write('''// Written by Assets/Interface/Menu/Basement/Store/build.py. Centimetres from the hinge line on the bench, with the case open:
// X away from the player, Y to the right, Z up.
#ifdef STORE_SPOT
// Sheets: name, middle, half of the width, half of the height, and where the sheet is on the written picture, in pixels.
''' + '\n'.join(row(s) for s in SPOT) + '\n#endif\n#ifdef STORE_INK\n// Words of the pencil on T_StoreArt: left, top and width in pixels.\n' +
        '\n'.join('STORE_INK(TEXT("%s"), %d,%d,%d)' % (w.encode('ascii', 'backslashreplace').decode().replace('\\xe3', '\\x00e3').replace('\\xe1', '\\x00e1').replace('\\xed', '\\x00ed') if w.isascii() else ''.join(c if c.isascii() else '\\u%04x' % ord(c) for c in w), *v) for w, v in ink['words'].items()) + '\n#endif\n')
print('STORE', tris); print('PAGE', page)

if 'check' in sys.argv:
    sys.path[:0] = [ROOT + 'output/wardrobe-01']
    from lib import setup, room, table, light, look, shoot
    def mat(name, file, metal):
        m = D.materials.new(name); m.use_nodes = True; t = m.node_tree; b = t.nodes['Principled BSDF']; i = t.nodes.new('ShaderNodeTexImage'); i.image = D.images.load(file); b.inputs['Roughness'].default_value = .5
        t.links.new(i.outputs[0], b.inputs['Base Color'])
        if metal: i.image.alpha_mode = 'CHANNEL_PACKED'; t.links.new(i.outputs[1], b.inputs['Metallic'])
        return m
    skin, ink = mat('skin', HERE + 'T_StoreSkin.png', True), mat('print', sys.argv[-1], False)
    cam = setup(1280, 720, 24); room(); TZ = .785
    for x in (-1.56, 0, 1.56): table(x, 3.65)
    base = Matrix.Translation((0, 3.87, TZ)) @ Matrix.Rotation(rad(-2.2), 4, 'Z')
    for name, o in made.items():
        o.data.materials.clear(); o.data.materials.append(ink if 'Print' in name else skin); lid = name in ('SM_StoreLid', 'SM_StorePrintTabs', 'SM_StorePrintFinishes', 'SM_StorePrintOffers', 'SM_StorePrintWant', 'SM_StorePrintOrigins', 'SM_StorePrintCollection', 'SM_StorePrintList')
        o.matrix_world = base @ (LID if lid else Matrix())
        if name == 'SM_StorePrintTag': o.matrix_world = base @ Matrix.Translation((.425, -.262, FZ + .034)) @ Matrix.Rotation(rad(3), 4, 'Z') @ Matrix.Rotation(rad(15), 4, 'X')
        if name == 'SM_StoreStruts':
            a, b = Vector((0, -.16, HB - .004)), LID @ Vector((0, -.1307, -.0143)); o.matrix_world = base @ Matrix.Translation(a) @ (b - a).to_track_quat('Z', 'X').to_matrix().to_4x4() @ Matrix.Diagonal((1, 1, (b - a).length, 1))
            o.matrix_world = base @ Matrix.Translation(a) @ Matrix.Rotation(-math.atan2((b - a).y, (b - a).z), 4, 'X') @ Matrix.Diagonal((1, 1, (b - a).length, 1))
    light('SPOT', (.62, 2.72, 2.35), (.02, 3.66, TZ + .13), (1, .83, .64), 165, .025, None, 42, .55); light('SPOT', (-.45, 2.55, 1.85), (.0, 3.88, TZ + .32), (1, .87, .72), 60, .05, None, 38, .8); light('AREA', (-1.5, 2.9, 1.9), (0, 3.7, .9), (.45, .64, 1), 12, .7)
    look(cam, (0, 2.13, 1.99), (0, 3.70, 1.025), 41.5, (0, 3.62, .92), 8); S.view_settings.exposure = .1
    keep = ('Case', 'Lid', 'Struts', 'PrintTabs')
    for shot, names in dict(finishes=('PrintFinishes', 'PrintTag', 'Foam0'), offers=('PrintOffers', 'PrintTag', 'PrintCard', 'Offer2'), credits=('PrintWant', 'PrintOrigins', 'PrintPacks', 'Rolls'), receipts=('PrintList', 'PrintSlip', 'Spikes')).items():
        for name, o in made.items(): o.hide_render = name[8:] not in keep + names
        shoot(ROOT + f'output/loja-menu-02/check-{shot}.png')
