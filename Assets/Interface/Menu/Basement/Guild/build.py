"""Key cabinet of the GUILD page, light version of the preview approved on 2026-12-23.  blender -b -P build.py [-- code] [skip] [check sheet.png]

Metres; x to the right, z up, -y towards the player. The origin is the wall, under the hinge. The door pieces have their
origin on the hinge line and lie flat to the left; the menu turns them. Keys hang from their own hole.
Writes fbx/, T_GuildSkin.png, T_GuildGrain.png and pose.json. code = also Source/Shadyport/UI/ShadyportGuildSpots.inl, with the place
of every printed piece on the cabinet and on the picture that the game writes. skip = keep the pictures.
"""
import bpy, bmesh, json, math, os, random, sys
from mathutils import Vector, Matrix, Euler, noise
HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/') + '/'
ROOT = os.path.abspath(HERE + '../../../../..').replace('\\', '/') + '/'
bpy.ops.wm.read_factory_settings(use_empty=True)
D, S = bpy.data, bpy.context.scene
S.render.engine = 'CYCLES'
pi = math.pi
W, H, DP, T = .65, .66, .078, .0032
HINGE = Vector((0, -DP - .0185, 0))
OPEN = 13                                   # degrees the open door still keeps from the wall
CX = lambda c: .094 + c * .119
HZ = (.578, .438, .298, .158)
RAIL = lambda k: -.565 + k * .124
SHEET = (2048, 1536)
DENSE = 2000                                # pixels for each metre of tape or paper

# ---- printed pieces: name, group, frame (0 cabinet, 1 door, 2 hand), x, y, z, wide, high, turn, density
P = []


def put(name, group, frame, x, y, z, w, h, turn=0, dense=DENSE):
    P.append(dict(name=name, group=group, frame=frame, x=x, y=y, z=z, w=w, h=h, turn=turn, dense=dense))


rnd = random.Random(7)
rim, back, face = -DP - .0012, -.0082, -.0012
put('Paint', 'Paint', 1, -W / 2 - .006, -.0005, .485, .615, .3075, 0, 1700)
put('Card', 'Card', 1, -W / 2 - .006, -.0050, .478, .560, .300, -.8, 1700)
put('Hand', 'Hand', 2, .0126, 0, 0, .1062, .1274, -1.2, 7380)
put('HeadL', 'Panel', 0, .148, rim, H - .019, .24, .026)
put('Notice', 'Panel', 0, .392, rim, H - .019, .232, .026)
put('HeadR', 'Panel', 0, W - .066, rim, H - .019, .10, .026)
for i in range(20): put(f'M{i}', 'Panel', 0, CX(i % 5), back, HZ[i // 5] - .092, .108, .0309, rnd.uniform(-.8, .8))
for k in range(3): put(f'Leaf{k}', 'Panel', 0, W + .0115, -DP - .0025 + k * .004, H - .075 - k * .05, .022, .029)
put('Invite', 'Hub', 1, -.405, face, .208, .078, .024, .6)
put('Squad', 'Hub', 1, -.494, face, .150, .24, .024)
for k in range(3): put(f'S{k}', 'Hub', 1, RAIL(k), face, .030, .112, .026)
put('Note', 'Hub', 1, -.545, face, .262, .150, .108, -1.6)
put('Sent', 'Hub', 1, -.292, -.022, .222, .082, .0735, 3)
put('Env', 'Hub', 1, -.125, face, .253, .165, .105, 1.2)
put('Blocked', 'Hub', 1, -.105, face, .105, .130, .130, -1.2)
put('Start', 'None', 1, -W / 2 - .006, face, .305, .17, .030, .5)
put('NoteN', 'None', 1, -.520, face, .170, .190, .1175, -1.4)
put('EnvN', 'None', 1, -.258, face, .172, .165, .105, 1.2)
put('BlockedN', 'None', 1, -.096, face, .160, .112, .112, -1.2)
FOB = .0395
for i in range(20): put(f'F{i}', 'None', 0, CX(i % 5), -.0072 - .018 - .0024, HZ[i // 5] - .0015 - FOB, .0556, .0556)
for i in range(8): put(f'E{i}', 'Edit', 1, -.548 + (i % 4) * .1435, face, .283 - (i // 4) * .052, .136, .040, (.3, -.4, .2, -.2, .4, -.3, .1, .3)[i])
put('Go', 'Edit', 1, -.476, face, .178, .28, .036, .2)
put('Bad', 'Edit', 1, -.189, face, .178, .28, .036, -.2)
FRONT = -DP - .0185 - .0031 - .0010
put('Service', 'Shut', 0, W / 2, FRONT, .470, .46, .050, .3)
for i in range(4): put(f'X{i}', 'Shut', 0, W / 2, FRONT, .380 - i * .058, .40, .042, (-.3, .2, -.2, .3)[i])


def pack():
    """Best short side fit. Paint, Card, Hand and Panel are always there; the other groups take turns in what is left."""
    def split(free, r):
        out = []
        for f in free:
            if r[0] >= f[0] + f[2] or r[0] + r[2] <= f[0] or r[1] >= f[1] + f[3] or r[1] + r[3] <= f[1]: out.append(f); continue
            if r[0] > f[0]: out.append((f[0], f[1], r[0] - f[0], f[3]))
            if r[0] + r[2] < f[0] + f[2]: out.append((r[0] + r[2], f[1], f[0] + f[2] - r[0] - r[2], f[3]))
            if r[1] > f[1]: out.append((f[0], f[1], f[2], r[1] - f[1]))
            if r[1] + r[3] < f[1] + f[3]: out.append((f[0], r[1] + r[3], f[2], f[1] + f[3] - r[1] - r[3]))
        inside = lambda a, b: a != b and a[0] >= b[0] and a[1] >= b[1] and a[0] + a[2] <= b[0] + b[2] and a[1] + a[3] <= b[1] + b[3]
        out = list(dict.fromkeys(out)); return [f for f in out if not any(inside(f, g) for g in out)]
    def fill(free, items):
        for p in sorted(items, key=lambda p: -p['w'] * p['h'] * p['dense'] ** 2):
            p['pw'], p['ph'] = round(p['w'] * p['dense'] / 2) * 2, round(p['h'] * p['dense'] / 2) * 2
            a, b = p['pw'] + 4, p['ph'] + 4
            fit = [(min(f[2] - a, f[3] - b), f[1], f[0]) for f in free if f[2] >= a and f[3] >= b]
            assert fit, ('no room for', p['name'])
            _, y, x = min(fit); p['px'], p['py'] = x + 2, y + 2; free = split(free, (x, y, a, b))
        return free
    kept = ('Paint', 'Card', 'Hand', 'Panel'); free = fill([(0, 0, *SHEET)], [p for p in P if p['group'] in kept])
    for g in ('Hub', 'None', 'Edit', 'Shut'): fill(list(free), [p for p in P if p['group'] == g])


pack()

# ---- one picture for every solid piece: worn paint above, plain patches below. Alpha = how much of it is metal
PATCH = dict(steel=(.56, .56, .57, .62), brass=(.74, .47, .18, .62), gold=(.95, .62, .18, .62), hook=(.62, .46, .24, .55), black=(.016, .016, .018, 0),
             teal=(.045, .36, .42, 0), red=(.42, .03, .02, 0), kraft=(.62, .56, .42, 0), string=(.50, .40, .24, 0), dark=(.030, .046, .038, 0))


def spot(m):
    """A soft walk inside the patch, so that a small piece shows its handling marks."""
    i = list(PATCH).index(m); return lambda v: ((i + .5 + .42 * math.sin(v[0] * 95 + v[1] * 40)) / 16, .03 + .025 * math.sin(v[2] * 55))


inside = lambda a: min(max(a, 0), W)
skin = lambda x, z: (.02 + inside(x) / .70 * .98, .075 + z / .70 * .97)


def picture():
    m = D.materials.new('paint'); m.use_nodes = True; t = m.node_tree; N, L = t.nodes.new, t.links.new; b = t.nodes['Principled BSDF']
    tc = N('ShaderNodeTexCoord'); a = N('ShaderNodeTexNoise'); a.inputs['Scale'].default_value = 5; a.inputs['Detail'].default_value = 11; a.inputs['Roughness'].default_value = .68; L(tc.outputs['Object'], a.inputs[0])
    r = N('ShaderNodeMapRange'); [setattr(r.inputs[i], 'default_value', v) for i, v in ((1, .32), (2, .7), (3, 1.18), (4, .58))]; L(a.outputs[0], r.inputs[0])
    n = N('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = 9; n.inputs['Detail'].default_value = 12; n.inputs['Roughness'].default_value = .72; L(tc.outputs['Object'], n.inputs[0])
    chip = N('ShaderNodeMapRange'); chip.inputs[1].default_value, chip.inputs[2].default_value = .665, .70; L(n.outputs[0], chip.inputs[0])
    mix = N('ShaderNodeMix'); mix.data_type = 'RGBA'; mix.inputs[6].default_value = (.062, .100, .082, 1); mix.inputs[7].default_value = (.20, .17, .14, 1); L(chip.outputs[0], mix.inputs[0])
    v = N('ShaderNodeVectorMath'); v.operation = 'SCALE'; L(mix.outputs[2], v.inputs[0]); L(r.outputs[0], v.inputs['Scale'])
    e = N('ShaderNodeEmission'); L(v.outputs[0], e.inputs[0]); L(e.outputs[0], t.nodes['Material Output'].inputs[0])
    bpy.ops.mesh.primitive_plane_add(size=.714); o = bpy.context.object; o.data.materials.append(m)
    img = D.images.new('T_GuildSkin', 1024, 1024, alpha=True); q = N('ShaderNodeTexImage'); q.image = img; t.nodes.active = q; S.cycles.samples = 4
    bpy.ops.object.bake(type='EMIT', margin=0)
    import numpy as np
    px = np.array(img.pixels[:]).reshape(1024, 1024, 4); px[..., 3] = 0
    srgb = lambda c: c * 12.92 if c <= .0031308 else 1.055 * c ** (1 / 2.4) - .055
    rng = np.random.default_rng(5)
    for i, c in enumerate(PATCH.values()):
        k = sum(np.kron(rng.random((-(-62 // s_), 64 // s_)), np.ones((s_, s_)))[:62] * a for s_, a in ((8, .5), (4, .3), (2, .2))); k = (k + np.roll(k, 1, 0) + np.roll(k, 1, 1) + np.roll(k, 2, 0)) / 4
        px[:62, i * 64:(i + 1) * 64, :3] = np.stack([np.vectorize(srgb)(x * (.45 + .75 * k)) for x in c[:3]], -1); px[:62, i * 64:(i + 1) * 64, 3] = c[3]
    img.alpha_mode = 'CHANNEL_PACKED'; img.pixels[:] = px.ravel(); img.filepath_raw = HERE + 'T_GuildSkin.png'; img.file_format = 'PNG'; img.save(); D.objects.remove(o)
    # Red: grain of the paper. Green: where the sprayed paint survived, in the frame of Paint.
    worn = D.images.load(HERE + 'wear.png') if os.path.exists(HERE + 'wear.png') else None
    if worn:
        g = np.empty((512, 1024, 3), 'float32'); w_ = np.array(worn.pixels[:]).reshape(worn.size[1], worn.size[0], 4)
        yy, xx = np.mgrid[0:512, 0:1024]; g[..., 1] = w_[(yy * worn.size[1] // 512), (xx * worn.size[0] // 1024), 0]
        rng = np.random.default_rng(3); k = np.zeros((512, 1024))
        for cell, power in ((64, .9), (16, .7), (4, .5), (1, .45)):
            a_ = rng.random((512 // cell, 1024 // cell)); f = np.kron(a_, np.ones((cell, cell)))
            for ax in (0, 1):
                c_ = np.cumsum(np.concatenate([f] * 3, ax), ax); f_ = np.roll(c_, -(cell // 2), ax) - np.roll(c_, cell - cell // 2, ax); f = np.take(f_, range(f.shape[ax], 2 * f.shape[ax]), ax) / cell
            k += (f - .5) * power
        g[..., 0] = np.clip(.62 + k * .34, 0, 1); g[..., 2] = 0
        im = D.images.new('T_GuildGrain', 1024, 512); q = np.ones((512, 1024, 4)); q[..., :3] = g; im.pixels[:] = q.ravel(); im.filepath_raw = HERE + 'T_GuildGrain.png'; im.file_format = 'PNG'; im.save()


# ---- meshes: lists of (vertices, faces, uv of each corner)
class Mesh:
    def __init__(s): s.v, s.f, s.uv, s.smooth = [], [], [], []
    def add(s, vs, fs, uv, smooth=False, m=None):
        n = len(s.v); m = m or Matrix(); s.v += [tuple(m @ Vector(v)) for v in vs]
        for f in fs:
            s.f.append([n + i for i in f]); s.smooth.append(smooth); s.uv.append([uv(vs[i]) if callable(uv) else uv for i in f])
    def box(s, c, size, uv, m=None, drop=''):
        x, y, z = (a / 2 for a in size); vs = [(c[0] + i * x, c[1] + j * y, c[2] + k * z) for k in (-1, 1) for j in (-1, 1) for i in (-1, 1)]
        fs = dict(d=(0, 2, 3, 1), u=(4, 5, 7, 6), f=(0, 1, 5, 4), b=(2, 6, 7, 3), l=(0, 4, 6, 2), r=(1, 3, 7, 5)); s.add(vs, [f for k, f in fs.items() if k not in drop], uv, False, m)
    def tube(s, points, radius, uv, sides=6, cap=True, m=None):
        """Round bar through the points; radius may change at each one."""
        n = len(points); pts = [Vector(p) for p in points]; rs = radius if hasattr(radius, '__len__') else [radius] * n; vs = []; side = None
        for i, p in enumerate(pts):
            way = (pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)]).normalized(); side = (side - way * side.dot(way) if side else way.orthogonal()).normalized(); up = way.cross(side)
            vs += [p + (side * math.cos(2 * pi * k / sides) + up * math.sin(2 * pi * k / sides)) * rs[i] for k in range(sides)]
        s.add(vs, [(i * sides + k, i * sides + (k + 1) % sides, (i + 1) * sides + (k + 1) % sides, (i + 1) * sides + k) for i in range(n - 1) for k in range(sides)], uv, True, m)
        if cap: s.add(vs[-sides:], [tuple(range(sides))], uv, False, m); s.add(vs[:sides], [tuple(reversed(range(sides)))], uv, False, m)
    def torus(s, at, big, small, uv, a=14, b=5):
        vs = [(at[0] + (big + small * math.cos(2 * pi * j / b)) * math.cos(2 * pi * i / a), at[1] + small * math.sin(2 * pi * j / b), at[2] + (big + small * math.cos(2 * pi * j / b)) * math.sin(2 * pi * i / a)) for i in range(a) for j in range(b)]
        s.add(vs, [(i * b + j, i * b + (j + 1) % b, (i + 1) % a * b + (j + 1) % b, (i + 1) % a * b + j) for i in range(a) for j in range(b)], uv, True)
    def plate(s, outline, holes, half, uv, bevel=.0003):
        """Flat metal cut to an outline in x and z, with a narrow bevel."""
        c = D.curves.new('k', 'CURVE'); c.dimensions = '2D'; c.fill_mode = 'BOTH'; c.extrude = half; c.bevel_depth = bevel; c.bevel_resolution = 0
        for pts in [outline] + holes:
            sp = c.splines.new('POLY'); sp.points.add(len(pts) - 1); sp.use_cyclic_u = True
            for q, (x, y) in zip(sp.points, pts): q.co = (x, y, 0, 1)
        o = D.objects.new('k', c); S.collection.objects.link(o); me = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
        bm.normal_update(); vs = [(v.co.x, -v.co.z, v.co.y) for v in bm.verts]; [setattr(v, 'index', i) for i, v in enumerate(bm.verts)]; s.add(vs, [[v.index for v in f.verts] for f in bm.faces], uv); bm.free(); D.objects.remove(o)
    def object(s, name, second=None):
        me = D.meshes.new(name); me.from_pydata(s.v, [], s.f); l = me.uv_layers.new(name='UVMap'); g = me.uv_layers.new(name='Grain') if second else None
        for p, uv, sm in zip(me.polygons, s.uv, s.smooth):
            p.use_smooth = sm
            for i, u in zip(p.loop_indices, uv):
                l.data[i].uv = u
                if g: g.data[i].uv = second[i]
        bm = bmesh.new(); bm.from_mesh(me)
        if not second: bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4]); bm.to_mesh(me); bm.free()
        o = D.objects.new(name, me); S.collection.objects.link(o); return o


uvb = lambda v: skin(v[0], v[2]); uvd = lambda v: skin(-v[0], v[2])          # the door mirrors the paint of the cabinet
OBJ = {}


def peg(m, x, y, z):
    m.tube([(x, y, z), (x, y - .003, z)], .0062, spot('hook'), 8)
    m.tube([(x, y - .003, z), (x, y - .013, z - .0004), (x, y - .0175, z - .0032), (x, y - .0212, z - .0018), (x, y - .0235, z + .0045)], .00165, spot('hook'), 5)


def magnet(m, x, z, colour): m.tube([(x, -.002, z), (x, -.0085, z), (x, -.0096, z)], (.0085, .0085, .0068), spot(colour), 10)


def solids():
    b = Mesh(); b.box((W / 2, -.004, H / 2), (W, .006, H), uvb, drop='bdulr')
    for c, s_ in (((W / 2, -DP / 2, T / 2), (W, DP, T)), ((W / 2, -DP / 2, H - T / 2), (W, DP, T)), ((T / 2, -DP / 2, H / 2), (T, DP, H)), ((W - T / 2, -DP / 2, H / 2), (T, DP, H)),
                  ((W / 2, -DP + .002, .008), (W, T, .016)), ((W / 2, -DP + .002, H - .019), (W, T, .038)), ((.008, -DP + .002, H / 2), (.016, T, H)), ((W - .008, -DP + .002, H / 2), (.016, T, H))): b.box(c, s_, uvb)
    for x, z in ((.03, .03), (W - .03, .03), (.03, H - .03), (W - .03, H - .03)): b.tube([(x, -.007, z), (x, -.0095, z)], .0055, spot('steel'), 7)
    b.box((W - .008, -DP - .001, H * .5), (.012, .004, .05), spot('steel'))
    for z in (.09, H - .09): b.tube([(0, -DP - .012, z - .035), (0, -DP - .012, z + .035)], .0062, uvb, 8)
    for i in range(20): peg(b, CX(i % 5), -.0072, HZ[i // 5])
    OBJ['SM_GuildBody'] = b
    d = Mesh(); d.box((-W / 2, .0016, H / 2), (W, .003, H), uvd)
    for c, s_ in (((-W / 2, -.007, T / 2), (W, .016, T)), ((-W / 2, -.007, H - T / 2), (W, .016, T)), ((-W + T / 2, -.007, H / 2), (T, .016, H)), ((-T / 2 - .002, -.007, H / 2), (T, .016, H))): d.box(c, s_, uvd)
    d.tube([(-W + .026, 0, H * .5), (-W + .026, -.014, H * .5)], .0105, spot('steel'), 12); d.box((-W + .018, -.0145, H * .5), (.034, .0025, .011), spot('steel'))
    d.tube([(-W + .045, .003, H * .5), (-W + .045, .010, H * .5)], .014, spot('steel'), 14); d.box((-W + .045, .0105, H * .5), (.0035, .0015, .013), spot('black'))
    OBJ['SM_GuildDoor'] = d
    h = Mesh(); peg(h, -.405, 0, .300); peg(h, -.300, 0, .300); [peg(h, RAIL(k), 0, .122) for k in range(3)]
    OBJ['SM_GuildDoorHub'] = h; n = Mesh(); peg(n, -.386, 0, .220); magnet(n, -.258, .217, 'black'); magnet(n, -.057, .205, 'black'); magnet(n, -.520, .215, 'red'); OBJ['SM_GuildDoorNone'] = n
    magnet(h, -.545, .305, 'red'); magnet(h, -.125, .298, 'black'); magnet(h, -.060, .158, 'black')
    t = Mesh()
    for x, z, r in ((-.60, .618, 40), (-.062, .612, -38), (-.604, .338, -42), (-.06, .342, 36)):
        t.box((0, 0, 0), (.062, .0006, .022), spot('kraft'), Matrix.Translation((x, -.0062, z)) @ Matrix.Rotation(math.radians(r), 4, 'Y'), 'b')
    OBJ['SM_GuildCardTape'] = t


ring = lambda cx, cy, r, n: [(cx + r * math.cos(2 * pi * k / n), cy + r * math.sin(2 * pi * k / n)) for k in range(n)]


def key(name, bow, colour, seed, cut=True, cap=False):
    q = random.Random(seed); m = Mesh()
    if bow == 0: top = [(.0135 * math.cos(a), -.0105 + .0135 * math.sin(a)) for a in [math.radians(-72 + k * 13.5) for k in range(25)]]
    elif bow == 1: top = [(.004, -.023), (.0125, -.021), (.015, -.012), (.0125, .001), (.006, .0035), (-.006, .0035), (-.0125, .001), (-.015, -.012), (-.0125, -.021), (-.004, -.023)]
    else: top = [((.0118 + .0030 * abs(math.cos(1.5 * (a - pi / 2)))) * math.cos(a), -.0105 + (.0118 + .0030 * abs(math.cos(1.5 * (a - pi / 2)))) * math.sin(a)) for a in [math.radians(-72 + k * 324 / 36) for k in range(37)]]
    low = -.062; right = [(.0042, low + .004)]
    if cut:
        z = low + .004; right = []
        for k in range(5): c = q.choice((.0008, .0016, .0026)); right += [(.0042 - c, z), (.0042 - c, z + .002), (.0042, z + .0036)]; z += .0052
    m.plate(top + [(-.0042, low + .005), (-.0015, low), (.002, low)] + right, [ring(0, -.0015, .0031, 10)], .0009, spot(colour))
    for y in (-.0013, .0013): m.box((-.0012, y, -.042), (.0011, .0003, .030), spot('black'), drop='bdu' if y < 0 else 'fdu')
    if cap: m.plate(ring(0, -.0105, .0168, 16), [ring(0, -.0015, .0034, 8)], .0020, spot('teal'), .0006)
    OBJ[name] = m


def keys():
    key('SM_GuildKey0', 0, 'steel', 11); key('SM_GuildKey1', 1, 'steel', 13); key('SM_GuildKey2', 2, 'steel', 14); key('SM_GuildKey3', 0, 'brass', 21)
    key('SM_GuildOfficer', 0, 'steel', 12, cap=True); key('SM_GuildBlank', 1, 'brass', 31, cut=False)
    l = Mesh(); g = spot('gold')
    for x, z in ((0, -.0085), (-.0085, -.019), (.0085, -.019)): l.torus((x, 0, z), .0068, .0019, g, 14, 6)
    l.tube([(0, 0, -.022), (0, 0, -.076)], .0030, g, 8)
    for z, r in ((-.027, .0052), (-.031, .0043), (-.074, .0042)): l.tube([(0, 0, z - .0012), (0, 0, z + .0012)], r, g, 10)
    l.plate([(.001, -.072), (.0165, -.072), (.0165, -.067), (.012, -.067), (.012, -.0635), (.0165, -.0635), (.0165, -.056), (.0095, -.056), (.0095, -.060), (.006, -.060), (.006, -.056), (.001, -.056)], [], .0013, g)
    OBJ['SM_GuildLeader'] = l
    f = Mesh(); f.torus((0, 0, -.0050), .0062, .0008, spot('steel'), 12, 4); f.tube([(0, .0018, -FOB), (0, -.0018, -FOB)], .0305, spot('steel'), 24); OBJ['SM_GuildFob'] = f


# The hand: 1 unit of the 1280 by 720 picture is UNIT metres at REACH from the camera.
UNIT, REACH = .000271, .44
KEYHOLE, TAGHOLE = Vector((-279, 150)) * UNIT, Vector((44.5, 196)) * UNIT


def string():
    m = Mesh(); a, b = KEYHOLE, TAGHOLE
    for c1, c2 in (((40, 90), (-90, 72)), ((95, 30), (-112, -8))):
        p1, p2 = a + Vector(c1) * UNIT, b + Vector(c2) * UNIT; pts = []
        for k in range(13):
            t = k / 12; q = a * (1 - t) ** 3 + p1 * 3 * t * (1 - t) ** 2 + p2 * 3 * t * t * (1 - t) + b * t ** 3; pts.append((q.x, -.002 * math.sin(t * pi) + (.0015 if k in (0, 12) else -.0012), q.y))
        m.tube(pts, .00042, spot('string'), 5)
    m.torus((b.x, -.0003, b.y), .0050, .0009, spot('hook'), 16, 5); OBJ['SM_GuildString'] = m


def prints():
    """Flat pieces that take the picture written by the game. The second UV reads the grain of the paper."""
    groups = {}
    for p in P: groups.setdefault('Fobs' if p['name'][0] == 'F' and p['name'][1:].isdigit() else p['group'], []).append(p)
    for g, items in groups.items():
        m = Mesh(); second = []
        for i, p in enumerate(items):
            paper = p['name'][:4] in ('Note', 'Sent', 'Env', 'EnvN', 'Bloc') and p['name'] != 'Notice'; n = 5 if paper else 1; vs = []; uvs = {}; r = math.radians(p['turn'])
            for j in range(n + 1):
                for k in range(n + 1):
                    u, v = k / n, j / n; a, b = (u - .5) * p['w'], (v - .5) * p['h']; curl = (.0009 * (1 + noise.noise((u * 2.2 + i, v * 2.2, i * 3.1))) + .007 * max(0, (.5 - v) / .5) ** 2 * (.5 + .5 * u)) if paper else 0
                    vs.append((p['x'] + a * math.cos(r) + b * math.sin(r), p['y'] - curl, p['z'] - a * math.sin(r) + b * math.cos(r))); uvs[vs[-1]] = ((p['px'] + u * p['pw']) / SHEET[0], 1 - (p['py'] + (1 - v) * p['ph']) / SHEET[1])
            fs = [(j * (n + 1) + k, j * (n + 1) + k + 1, (j + 1) * (n + 1) + k + 1, (j + 1) * (n + 1) + k) for j in range(n) for k in range(n)]; m.add(vs, fs, lambda v: uvs[v], paper)
            for f in fs:
                for c in f:
                    k, j = c % (n + 1) / n, c // (n + 1) / n
                    second.append((k, j) if g == 'Paint' else ((i * .37 + k * p['w'] / .5) , (i * .23 + j * p['h'] / .25)))
        OBJ['SM_GuildPrint' + g] = (m, second)
    # The paint lies on the door: a third UV finds the same skin under it.


solids(); keys(); string(); prints()
if 'skip' not in sys.argv: picture()
os.makedirs(HERE + 'fbx', exist_ok=True); tris = {}; made = {}
for name, m in OBJ.items():
    m, second = m if isinstance(m, tuple) else (m, None); o = m.object(name, second); made[name] = o
    if name == 'SM_GuildPrintPaint':
        third = o.data.uv_layers.new(name='Skin')
        for l in o.data.loops: third.data[l.index].uv = uvd(o.data.vertices[l.vertex_index].co)
    o.data.materials.append(D.materials.get('m') or D.materials.new('m')); tris[name] = sum(len(p.vertices) - 2 for p in o.data.polygons)
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=HERE + f'fbx/{name}.fbx', use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_mesh_modifiers=True, bake_anim=False, add_leaf_bones=False)
keyed = ('SM_GuildKey', 'SM_GuildOff', 'SM_GuildLea', 'SM_GuildBla', 'SM_GuildFob')
fixed = sum(v for k, v in tris.items() if not k.startswith(keyed)); most = fixed + 20 * max(v for k, v in tris.items() if k.startswith('SM_GuildKey') or k in ('SM_GuildOfficer', 'SM_GuildFob')) + tris['SM_GuildLeader'] + 6 * tris['SM_GuildBlank']
ue = lambda x, y, z: [round(y * 100, 3), round(x * 100, 3), round(z * 100, 3)]           # X away from the player, Y right, centimetres
hold = {'H%d' % i: (0, CX(i % 5), -.0072 - .018, HZ[i // 5] - .0015) for i in range(20)} | {'R%d' % k: (1, RAIL(k), -.018, .1205) for k in range(3)}
hold |= {'%s%d' % ('B', k): (1, -.405, -.018 - .0032 * k, .2985) for k in range(3)} | dict(SentKey=(1, -.300, -.017, .2985), OfferKey=(1, -.386, -.018, .2185), HeldKey=(2, KEYHOLE.x, 0, KEYHOLE.y))
json.dump(dict(triangles=tris, total=most, sheet=SHEET, hinge=ue(*HINGE), open=OPEN, reach=REACH * 100, unit=UNIT * 100), open(HERE + 'pose.json', 'w'), indent=1)
row = lambda p: 'GUILD_SPOT(%s,%d, %s, %s, %s)' % (p['name'], p['frame'], ','.join('%g' % v for v in ue(p['x'], p['y'], p['z'])), ','.join('%g' % round(v * 100, 3) for v in (p['w'], p['h'])), ','.join(str(p[k]) for k in ('px', 'py', 'pw', 'ph')))
if 'code' in sys.argv:
    open(ROOT + 'Source/Shadyport/UI/ShadyportGuildSpots.inl', 'w', newline='\n').write('''// Written by Assets/Interface/Menu/Basement/Guild/build.py. Centimetres: X away from the player, Y to the right, Z up.
// Frame: 0 cabinet, from the wall under the hinge; 1 door, from the hinge line; 2 in the hand.
#ifdef GUILD_SPOT
// Printed pieces: name, frame, place, size, and where the piece is on the written picture, in pixels.
''' + '\n'.join(row(p) for p in P) + '\n#endif\n#ifdef GUILD_HOOK\n// Where a key hangs: name, frame, place of its hole.\n' + '\n'.join('GUILD_HOOK(%s,%d, %s)' % (n, h[0], ','.join('%g' % v for v in ue(*h[1:]))) for n, h in hold.items()) + '\n#endif\n')
print('GUILD', tris, 'most on screen', most)

if 'check' in sys.argv:
    sys.path[:0] = [ROOT + 'output/wardrobe-01']
    from lib import setup, room, light, look, shoot
    sheet = sys.argv[sys.argv.index('check') + 1]; kind = os.path.basename(sheet).split('.')[0]
    def mat(name, file, blend=None):
        m = D.materials.new(name); m.use_nodes = True; t = m.node_tree; N, L = t.nodes.new, t.links.new; b = t.nodes['Principled BSDF']; i = N('ShaderNodeTexImage'); i.image = D.images.load(file); i.interpolation = 'Linear'; b.inputs['Roughness'].default_value = .5
        if name == 'skin': i.image.alpha_mode = 'CHANNEL_PACKED'; L(i.outputs[0], b.inputs['Base Color']); L(i.outputs[1], b.inputs['Metallic']); return m
        gr = N('ShaderNodeTexImage'); gr.image = D.images.load(HERE + 'T_GuildGrain.png'); gr.image.colorspace_settings.name = 'Non-Color'; uv = N('ShaderNodeUVMap'); uv.uv_map = 'Grain'; L(uv.outputs[0], gr.inputs[0]); sp = N('ShaderNodeSeparateColor'); L(gr.outputs[0], sp.inputs[0])
        first = N('ShaderNodeUVMap'); first.uv_map = 'UVMap'; L(first.outputs[0], i.inputs[0]); top = N('ShaderNodeSeparateColor'); L(i.outputs[0], top.inputs[0]); x1 = N('ShaderNodeMath'); x1.operation = 'MAXIMUM'; x2 = N('ShaderNodeMath'); x2.operation = 'MAXIMUM'; L(top.outputs[0], x1.inputs[0]); L(top.outputs[1], x1.inputs[1]); L(x1.outputs[0], x2.inputs[0]); L(top.outputs[2], x2.inputs[1])
        if name == 'paint':
            sk = N('ShaderNodeTexImage'); sk.image = D.images.load(HERE + 'T_GuildSkin.png'); u3 = N('ShaderNodeUVMap'); u3.uv_map = 'Skin'; L(u3.outputs[0], sk.inputs[0]); k = N('ShaderNodeMath'); k.operation = 'MULTIPLY'; k.inputs[1].default_value = 1.6; k.use_clamp = True; L(x2.outputs[0], k.inputs[0])
            w = N('ShaderNodeMath'); w.operation = 'MULTIPLY'; L(k.outputs[0], w.inputs[0]); L(sp.outputs[1], w.inputs[1]); mx = N('ShaderNodeMix'); mx.data_type = 'RGBA'; L(w.outputs[0], mx.inputs[0]); L(sk.outputs[0], mx.inputs[6]); L(i.outputs[0], mx.inputs[7]); L(mx.outputs[2], b.inputs['Base Color']); return m
        r = N('ShaderNodeMapRange'); r.inputs[3].default_value, r.inputs[4].default_value = .72, 1.12; L(sp.outputs[0], r.inputs[0]); v = N('ShaderNodeVectorMath'); v.operation = 'SCALE'; L(i.outputs[0], v.inputs[0]); L(r.outputs[0], v.inputs['Scale']); L(v.outputs[0], b.inputs['Base Color'])
        a = N('ShaderNodeMath'); a.operation = 'GREATER_THAN'; a.inputs[1].default_value = .002; L(x2.outputs[0], a.inputs[0]); L(a.outputs[0], b.inputs['Alpha']); return m
    skinm, printm, paintm = mat('skin', HERE + 'T_GuildSkin.png'), mat('print', sheet), mat('paint', sheet)
    cam = setup(1600, 900, 64); room(); wall = Matrix.Translation((0, 4.10, 1.20)); angle = pi if kind == 'shut' else math.radians(OPEN); door = wall @ Matrix.Translation(HINGE) @ Matrix.Rotation(angle, 4, 'Z')
    for name, o in made.items():
        o.data.materials.clear(); o.data.materials.append(paintm if name.endswith('Paint') else printm if 'Print' in name else skinm)
        o.matrix_world = door if 'Door' in name or 'Card' in name or name.endswith(('PrintPaint', 'PrintHub', 'PrintNone', 'PrintEdit')) else wall
    def show(*names):
        for name, o in made.items(): o.hide_render = name not in names
    def hang(name, frame, x, y, z, turn=0, s=1.1):
        o = D.objects.new('h', made[name].data); S.collection.objects.link(o); o.matrix_world = frame @ Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(turn), 4, 'Y') @ Matrix.Scale(s, 4); return o
    base = ('SM_GuildBody', 'SM_GuildDoor'); q = random.Random(2)
    if kind in ('hub', 'hand'):
        show(*base, 'SM_GuildDoorHub', 'SM_GuildPrintPanel', 'SM_GuildPrintHub', 'SM_GuildPrintPaint')
        for i in range(2, 13): hang('SM_GuildOfficer' if i in (2, 8) else f'SM_GuildKey{i % 4}', wall, CX(i % 5), -.0252, HZ[i // 5] - .0015, q.uniform(-5, 5))
        for k in range(3): hang('SM_GuildBlank', door, -.405, -.018 - .0032 * k, .2985, (-9, 2, 11)[k], 1)
        hang('SM_GuildBlank', door, -.300, -.017, .2985, -4, 1); hang('SM_GuildLeader', door, RAIL(0), -.018, .1205, 1, .86); hang('SM_GuildOfficer', door, RAIL(1), -.018, .1205, -2, 1)
    elif kind == 'none':
        show(*base, 'SM_GuildDoorNone', 'SM_GuildCardTape', 'SM_GuildPrintPanel', 'SM_GuildPrintNone', 'SM_GuildPrintCard', 'SM_GuildPrintFobs')
        for i in range(11): hang('SM_GuildFob', wall, CX(i % 5), -.0252, HZ[i // 5] - .0015, 0, 1)
        hang('SM_GuildKey0', door, -.386, -.018, .2185, 3, 1.25)
    elif kind == 'edit': show(*base, 'SM_GuildCardTape', 'SM_GuildPrintEdit', 'SM_GuildPrintCard')
    else: show(*base, 'SM_GuildPrintShut')
    light('SPOT', (-.62, 1.75, 2.50), (.0, 4.05, 1.525), (1, .79, .55), 410, .016, None, 39, .95)
    eye, to, fov = dict(shut=((.30, 2.05, 1.55), (.325, 4.0, 1.53), 30), edit=((-.15, 2.05, 1.60), (-.18, 4.04, 1.585), 33)).get(kind, ((.03, 2.05, 1.56), (.012, 4.04, 1.512), 43)); look(cam, eye, to, fov, (.2, 4.05, 1.5), 9)
    if kind == 'hand':
        bpy.context.view_layer.update(); hand = cam.matrix_world @ Matrix.Translation((0, 0, -REACH)) @ Matrix.Rotation(-pi / 2, 4, 'X')
        for n in ('SM_GuildPrintHand', 'SM_GuildString'): made[n].hide_render = False; made[n].matrix_world = hand
        hang('SM_GuildKey2', hand, KEYHOLE.x, 0, KEYHOLE.y, -5, 1.21); light('SPOT', (-.35, 2.0, 2.15), tuple(hand.translation), (1, .82, .6), 26, .03, None, 40, .8); cam.data.dof.focus_distance = REACH; cam.data.dof.aperture_fstop = 5
    shoot(ROOT + f'output/guild-menu-01/check-{kind}.png')
