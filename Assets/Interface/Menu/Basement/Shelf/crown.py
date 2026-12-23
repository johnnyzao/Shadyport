"""The crown of the SHELF page as approved on 2026-12-23. objects.py imports it, light() gives build.py the light one.

Metres. Drawn around its own axis, standing on Z = 0, and put at AT on the board. The reader looks along +Y.
"""
import bpy, bmesh, math, random
from mathutils import Matrix, Vector, noise
AT = Vector((.13, 4.10 - .135, 1.36))
D, S = bpy.data, bpy.context.scene; sin, cos, pi = math.sin, math.cos, math.pi; rnd = random.Random(5)
R = .0905; STEP = pi / 4


def mat(name, col, rough, metal=0):
    m = D.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*col, 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal; return m


def aged(m, dark, far, scale, bump, low, high):
    """Dirt in the recesses, uneven polish and fine scratches."""
    t = m.node_tree; N, L = t.nodes.new, t.links.new; b = t.nodes['Principled BSDF']; col = tuple(b.inputs['Base Color'].default_value)
    ao = N('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = far; ao.samples = 12; ao.only_local = True
    k = N('ShaderNodeMapRange'); k.inputs[1].default_value = .30; k.inputs[2].default_value = .93; L(ao.outputs['AO'], k.inputs[0])
    x = N('ShaderNodeMix'); x.data_type = 'RGBA'; x.inputs[6].default_value = (*dark, 1); x.inputs[7].default_value = col; L(k.outputs[0], x.inputs[0]); L(x.outputs[2], b.inputs['Base Color'])
    tc = N('ShaderNodeTexCoord'); a = N('ShaderNodeTexNoise'); a.inputs['Scale'].default_value = scale; a.inputs['Detail'].default_value = 8; L(tc.outputs['Object'], a.inputs[0])
    r = N('ShaderNodeMapRange'); r.inputs[1].default_value = .35; r.inputs[2].default_value = .68; r.inputs[3].default_value = low; r.inputs[4].default_value = high; L(a.outputs[0], r.inputs[0])
    d = N('ShaderNodeMath'); d.operation = 'ADD'; e = N('ShaderNodeMapRange'); e.inputs[1].default_value = .2; e.inputs[2].default_value = .8; e.inputs[3].default_value = .22; e.inputs[4].default_value = 0; L(ao.outputs['AO'], e.inputs[0]); L(r.outputs[0], d.inputs[0]); L(e.outputs[0], d.inputs[1]); L(d.outputs[0], b.inputs['Roughness'])
    p = N('ShaderNodeBump'); p.inputs['Strength'].default_value = bump; p.inputs['Distance'].default_value = .0003; L(a.outputs[0], p.inputs['Height']); L(p.outputs[0], b.inputs['Normal']); return m


gold = aged(mat('gold', (.76, .485, .185), .3, 1), (.085, .042, .014), .0065, 260, .35, .20, .46)
velvet = aged(mat('crown velvet', (.005, .012, .085), .9), (.0008, .0014, .011), .03, 900, .6, .8, 1)
velvet.node_tree.nodes['Principled BSDF'].inputs['Sheen Weight'].default_value = .42; velvet.node_tree.nodes['Principled BSDF'].inputs['Sheen Tint'].default_value = (.10, .22, 1, 1)
blues = [mat(f'sapphire{i}', c, .04) for i, c in enumerate(((.0025, .008, .070), (.006, .022, .19), (.0008, .002, .018), (.018, .065, .42)))]
for m in blues: m.node_tree.nodes['Principled BSDF'].inputs['Coat Weight'].default_value = 1
PARTS = {}


def add(kind, vs, fs, mats=(gold,), smooth=True):
    me = D.meshes.new(kind); me.from_pydata([tuple(Vector(v) + AT) for v in vs], [], fs)
    for m in mats: me.materials.append(m)
    if smooth: me.shade_smooth()
    o = D.objects.new(kind, me); S.collection.objects.link(o); PARTS.setdefault(kind, []).append(o); return o


def line(points, n):
    """n + 1 points on a smooth curve through the given ones."""
    P = [Vector(p) for p in points]; P = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]; out = []
    for i in range(n + 1):
        t = i / n * (len(P) - 3); k = min(int(t), len(P) - 4); t -= k; a, b, c, d = P[k:k + 4]
        out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return out


def lathe(kind, prof, m, n=192, move=None, tint=None):
    vs = [];
    for r, z in prof:
        for k in range(n):
            a = 2 * pi * k / n; q, h = move(a, r, z) if move else (r, z); vs.append((q * sin(a), -q * cos(a), h))
    fs = [(j * n + k, j * n + (k + 1) % n, (j + 1) * n + (k + 1) % n, (j + 1) * n + k) for j in range(len(prof) - 1) for k in range(n)]
    return add(kind, vs, fs, (m,))


def on_ring(th, radius=lambda z: R):
    """From an ornament (x right, z up, d towards the reader) to its place around the band."""
    def f(x, z, d): r = radius(z) + d; a = th + x / R; return (r * sin(a), -r * cos(a), z)
    return f


LEAFY = ((-1, 0), (-.88, .7), (-.66, 1), (-.36, .66), (-.1, .5), (0, .82), (.1, .5), (.36, .66), (.66, 1), (.88, .7), (1, 0))
ROUND = tuple((j, math.sqrt(1 - j * j) * (.82 + .18 * (1 - abs(j)))) for j in (-1, -.92, -.7, -.4, -.15, 0, .15, .4, .7, .92, 1))


def petal(spine, width, thick, n=22, shape=LEAFY):
    P = line([(x, z, 0) for x, z in spine], n); vs, fs = [], []; m = len(shape); loop = 2 * m - 2
    for i, p in enumerate(P):
        way = (P[min(i + 1, n)] - P[max(i - 1, 0)]).normalized(); side = Vector((way.y, -way.x, 0)); w = max(width(i / n), 1e-5); f = min(1, w / (.45 * max(width(k / n) for k in range(n + 1)))) ** .7
        for j, d in shape: q = p + side * (w * j); vs.append((q.x, q.y, d * thick * f))
        for j, d in shape[-2:0:-1]: q = p + side * (w * j); vs.append((q.x, q.y, -.45 * thick * f * math.sqrt(1 - j * j)))
    for i in range(n):
        for k in range(loop): a, b = i * loop + k, i * loop + (k + 1) % loop; fs.append((a, b, b + loop, a + loop))
    fs += [tuple(range(loop))[::-1], tuple(range(n * loop, n * loop + loop))]; return vs, fs


def tube(points, r, n=24, sides=8):
    P = line(points, n); vs, fs = [], []
    for i, p in enumerate(P):
        way = (P[min(i + 1, n)] - P[max(i - 1, 0)]).normalized(); side = Vector((way.y, -way.x, 0)); q = r(i / n) if callable(r) else r
        for k in range(sides): a = 2 * pi * k / sides; v = p + side * (q * cos(a)); vs.append((v.x, v.y, v.z + q * sin(a)))
    for i in range(n):
        for k in range(sides): a, b = i * sides + k, i * sides + (k + 1) % sides; fs.append((a, b, b + sides, a + sides))
    fs += [tuple(range(sides))[::-1], tuple(range(n * sides, n * sides + sides))]; return vs, fs


def ball(r, n=14, flat=1.):
    vs, fs = [], []
    for j in range(n // 2 + 1):
        for k in range(n): a, b = 2 * pi * k / n, pi * j / (n // 2); vs.append((r * sin(b) * cos(a), r * sin(b) * sin(a), r * cos(b) * flat))
    for j in range(n // 2):
        for k in range(n): fs.append((j * n + k, (j + 1) * n + k, (j + 1) * n + (k + 1) % n, j * n + (k + 1) % n))
    return vs, fs


def ring(w, h, r, n=48, sides=8):
    vs = [((w + r * cos(b)) * cos(a), (h + r * cos(b)) * sin(a), r * sin(b)) for a in (2 * pi * k / n for k in range(n)) for b in (2 * pi * i / sides for i in range(sides))]
    return vs, [(k * sides + i, ((k + 1) % n) * sides + i, ((k + 1) % n) * sides + (i + 1) % sides, k * sides + (i + 1) % sides) for k in range(n) for i in range(sides)]


def join(*pieces):
    """(mesh, dx, dz, dd, scale) to one mesh."""
    vs, fs = [], []
    for (v, f), dx, dz, dd, s in pieces: n = len(vs); vs += [(x * s + dx, z * s + dz, d * s + dd) for x, z, d in v]; fs += [tuple(i + n for i in q) for q in f]
    return vs, fs


def put(kind, piece, place, mats=(gold,), smooth=True): return add(kind, [place(*v) for v in piece[0]], piece[1], mats, smooth)


def stone(w, h, d, place, n=16):
    """Table, two rows of facets and the girdle, each facet with its own blue."""
    rows = ((.50, 1.), (.80, .72), (1., .0)); vs = [(w * s * cos(2 * pi * (k + .5 * (j % 2)) / n), h * s * sin(2 * pi * (k + .5 * (j % 2)) / n), d * q) for j, (s, q) in enumerate(rows) for k in range(n)]; fs = [tuple(range(n))]
    for j in range(2):
        for k in range(n):
            a, b, c, e = j * n + k, j * n + (k + 1) % n, (j + 1) * n + k, (j + 1) * n + (k + 1) % n
            fs += [(a, c, b), (b, c, e)] if j % 2 == 0 else [(a, c, e), (a, e, b)]
    o = put('stone', (vs, fs), place, blues, False)
    for p in o.data.polygons: p.material_index = 0 if p.index == 0 else rnd.choice((0, 1, 1, 2, 2, 3))
    put('setting', ring(w * 1.06, h * 1.06, .0014), place); return o


# ---- band: smooth plate between two rows of beads, and a low rim for the ornaments
band = [(.0865, .0005), (.0905, 0), (.0925, .0012), (.0925, .0022), (.0912, .0030), (.0912, .0066), (.0920, .0072), (.0918, .0082), (.0905, .0088), (.0905, .0272), (.0918, .0278), (.0920, .0288), (.0912, .0294), (.0912, .0330), (.0925, .0338), (.0925, .0348), (.0912, .0360), (.0898, .0372), (.0890, .0400), (.0875, .0405), (.0868, .0390), (.0868, .0015), (.0865, .0005)]
lathe('band', band, gold)
for z in (.0048, .0312):
    vs, fs = join(*[(ball(.0021, 10), 0, 0, 0, 1)]); all_v, all_f = [], []
    for k in range(132): f = on_ring(2 * pi * k / 132, lambda q: .0916); n = len(all_v); all_v += [f(x, z + y, d) for x, y, d in vs]; all_f += [tuple(i + n for i in q) for q in fs]
    add('beads', all_v, all_f)
MID = .018; plate = lambda z: .0905
for k in range(8):
    th = k * STEP; big = k == 0; f = on_ring(th, plate); g = lambda x, z, d, f=f: f(x, z + MID, d)
    stone(*((.0112, .0080, .0036) if big else (.0070, .0072, .0032)), g)
    # The pyramid between two stones and its scrolls.
    f = on_ring(th + STEP / 2, plate); g = lambda x, z, d, f=f: f(x, z + MID, d); q = .0052; vs = [(-q, 0, 0), (0, -q * 1.15, 0), (q, 0, 0), (0, q * 1.15, 0), (0, 0, .0030)]; put('drawn', (vs, [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)]), g, smooth=False)
    for sx in (-1, 1):
        for sz in (-1, 1):
            w = lambda t: .00042 * (.55 + .6 * sin(pi * t))
            curl = lambda cx, cz, r, a0, turn: [(cx + r * (1 - .75 * i / 11) * cos(a0 + turn * i / 11 * 2 * pi), cz + r * (1 - .75 * i / 11) * sin(a0 + turn * i / 11 * 2 * pi)) for i in range(12)]
            for path in ([(.0060, .0004), (.0075, .0030)] + curl(.0112, .0047, .0030, pi, -1.35), [(.0066, .0002), (.0130, .0007)] + curl(.0185, .0035, .0030, -pi * .6, 1.35), [(.0030, .0062), (.0048, .0078)] + curl(.0068, .0070, .0014, pi * .7, -1.2), [(.0150, .0010), (.0148, .0060)] + curl(.0158, .0072, .0012, pi, -1.1), [(.0205, .0010), (.0232, .0008), (.0252, .0002)]):
                put('drawn', tube([(x * sx, z * sz, .0001) for x, z in path], w, 40, 6), g)
# ---- eight leaves and eight lilies, with arcs from one to the next
lean = lambda z: .0912 + .05 * max(0, z - .036)
cut = lambda a, b=.8, n=3: (lambda t: a * max(0, sin(pi * t ** b)) ** .62 * (1 + .20 * abs(sin(n * pi * t)) - .10))
drop = lambda a, b=.8: (lambda t: a * max(0, sin(pi * t ** b)) ** .85)


KEEL = ((-1, 0), (-.86, .42), (-.55, .50), (-.24, .62), (0, 1), (.24, .62), (.55, .50), (.86, .42), (1, 0))


def leaf():
    P = []; blade = lambda pts, w, th, dd=0: P.append((petal(pts, drop(w * 1.28, .70), th, 22, KEEL), 0, 0, dd, 1))
    blade([(0, .001), (0, .013), (0, .0265)], .0062, .0036, .0008); blade([(0, -.001), (0, -.009), (0, -.0175)], .0044, .0030, .0006)
    for s in (-1, 1):
        blade([(s * .001, .004), (s * .0050, .0120), (s * .0098, .0195)], .0042, .0026); blade([(s * .001, .002), (s * .0100, .0070), (s * .0232, .0082)], .0046, .0034, .0006)
        blade([(s * .002, .004), (s * .0090, .0105), (s * .0178, .0150)], .0040, .0027); blade([(s * .002, .001), (s * .0090, .0028), (s * .0182, .0012)], .0038, .0027)
        blade([(s * .001, -.001), (s * .0058, -.0070), (s * .0112, -.0128)], .0036, .0026); blade([(s * .001, -.003), (s * .0032, -.0090), (s * .0056, -.0158)], .0030, .0024, -.0003)
    return join(*P, (ring(.0056, .0056, .0011, 32), 0, 0, .0030, 1), (ball(.0040, 18, .85), 0, 0, .0030, 1))


def lily(tail=1.):
    P = [(petal([(0, 0), (0, .010), (0, .0245)], drop(.0060, .70), .0040, 26, KEEL), 0, 0, .0004, 1)]
    for s in (-1, 1):
        P += [(petal([(s * .0010, .0), (s * .0028, .0065), (s * .0072, .0106), (s * .0112, .0092), (s * .0120, .0056), (s * .0100, .0040)], lambda t: .0004 + .0026 * sin(pi * min(1, t ** .75 * .93)) ** .8, .0030, 30, ROUND), 0, 0, 0, 1),
              (petal([(s * .0008, 0), (s * .0030, -.0030), (s * .0052, -.0048)], drop(.0014), .0018, 14, ROUND), 0, 0, 0, tail)]
    bar = tube([(-.0046, 0, .0012), (0, 0, .0022), (.0046, 0, .0012)], .0017, 12, 10); return join(*P, (bar, 0, .0002, .0006, 1), (petal([(0, 0), (0, -.0035), (0, -.0085)], drop(.0020), .0020, 14, ROUND), 0, 0, 0, tail))


LEAF, LILY = leaf(), lily()
for k in range(8):
    f = on_ring(k * STEP, lean); put('leaf', LEAF, lambda x, z, d, f=f: f(x, z + .0545, d + .0030)); f = on_ring((k + .5) * STEP, lean); put('lily', LILY, lambda x, z, d, f=f: f(x * .92, z * .92 + .0505, d + .0006))
    for s in (-1, 1):
        f = on_ring(k * STEP, lean); far = R * STEP / 2; put('arc', tube([(s * .0095, .0480, .0004), (s * .0135, .0412, .0004), (s * .0200, .0385, .0004), (s * .0275, .0400, .0004), (s * (far - .0025), .0480, .0004)], .0020, 20, 10), f)
# ---- eight half arches with raised edges, beads on the middle and a sapphire on each
WAY = line([(.0880, .034, 0), (.0915, .055, 0), (.0970, .079, 0), (.0985, .1005, 0), (.0915, .1185, 0), (.0725, .1275, 0), (.0480, .1255, 0), (.0260, .1185, 0), (.0100, .1155, 0)], 60)
CUT = ((-1, -.0014), (-1, .0012), (-.94, .0024), (-.80, .0024), (-.74, .0008), (0, .0011), (.74, .0008), (.80, .0024), (.94, .0024), (1, .0012), (1, -.0014))
half = lambda t: .0136 - .0070 * t ** 1.4


def arch_at(t):
    i = min(int(t * 60), 59); p = WAY[i].lerp(WAY[i + 1], t * 60 - i); way = (WAY[i + 1] - WAY[i]).normalized(); return p, Vector((way.y, -way.x, 0)), way


for k in range(8):
    th = k * STEP; u, side = Vector((sin(th), -cos(th), 0)), Vector((cos(th), sin(th), 0)); up = Vector((0, 0, 1)); vs, fs = [], []; n = len(CUT)
    for i in range(61):
        p, out, way = arch_at(i / 60)
        for x, d in CUT: q = p + out * d; vs.append(u * q.x + up * q.y + side * (x * half(i / 60)))
    for i in range(60):
        for j in range(n): a, b = i * n + j, i * n + (j + 1) % n; fs.append((a, b, b + n, a + n))
    fs += [tuple(range(n))[::-1], tuple(range(60 * n, 61 * n))]; add('arch', vs, fs)

    def spot(t, u=u, side=side):
        p, out, way = arch_at(t); o, w = u * out.x + up * out.y, u * way.x + up * way.y; c = u * p.x + up * p.y
        return lambda x, z, d: c + side * x + w * z + o * (d + .0010)
    stone(.0056, .0056, .0028, spot(.42))
    for t in (.235, .318, .525, .600, .668, .73, .79, .85): put('knob', ball(.0034 if t < .75 else .0028, 16), spot(t))
    # Scrolls on the plate of the arch.
    for s in (-1, 1):
        for t0 in (.20, .275, .35, .485, .560, .632):
            for z0, q in ((-1, 1), (1, -1)): put('drawn', tube([(s * .0006, z0 * .0036, .0002)] + [(s * (.0048 + .0021 * (1 - .7 * i / 9) * cos(pi + 2.4 * pi * i / 9)), z0 * (.0022 + .0021 * (1 - .7 * i / 9) * sin(pi + 2.4 * pi * i / 9)), .0002) for i in range(10)], .00036, 30, 6), spot(t0))
# ---- the lily on the top, seen from both sides
lathe('top', [(0, .1120), (.0125, .1125), (.0140, .1150), (.0120, .1172), (.0072, .1185), (.0056, .1210), (.0056, .1335), (.0082, .1345), (.0092, .1360), (.0082, .1375), (.0076, .1385), (.0084, .1398), (.0070, .1412), (0, .1420)], gold, 64)
for s in (-1, 1):
    put('crest', lily(.0001), lambda x, z, d, s=s: (x * 1.72 * s, -s * (d * 1.35), z * 1.72 + .1425))
    for q in (-1, 1):
        put('crest', petal([(q * .0012, .003), (q * .0048, .0125), (q * .0085, .0215)], drop(.0052, .7), .0034, 24, KEEL), lambda x, z, d, s=s: (x * s, -s * (d + .0036), z + .1460)); put('crest', petal([(q * .0030, .019), (q * .0046, .0100), (q * .0085, .0040), (q * .0140, .0038), (q * .0160, .0085), (q * .0132, .0108), (q * .0118, .0088)], lambda t: .0006 + .0032 * sin(pi * min(1, t ** .8 * .95)) ** .8, .0040, 30, ROUND), lambda x, z, d, s=s: (x * s, -s * (d + .0015), z + .1165))
    put('crest', petal([(0, .0), (0, .010), (0, .0245)], drop(.0052, .72), .0012, shape=ROUND), lambda x, z, d, s=s: (x * 1.72 * s, -s * (d * 1.4 + .0004), z * 1.72 + .1425))
    stone(.0056, .0056, .0030, lambda x, z, d, s=s: (x * s, -s * (d + .0062), z + .1535))


# ---- velvet: held by the arches, full between them
def puff(a, r, z):
    h = max(0, min(1, (z - .036) / .022)); h = h * h * (3 - 2 * h); q = Vector((r * sin(a), -r * cos(a), z)); k = cos(8 * a) * min(1, r / .06)
    n1 = noise.noise(q * 30 + Vector((1.7, 4.1, .3))); n2 = noise.noise(Vector((q.x * 46, q.y * 46, q.z * 16)) + Vector((7, 2, 5)))
    fold = .0088 * n1 - .0058 * math.exp(-(n2 / .19) ** 2) + .0026; side = min(1, r / .055)
    return min(r + h * side * (fold - .0014 * k), .0855 + .05 * max(0, z - .05)), z + h * (fold * (1.0 - .6 * side) - .0012 * k) * (z > .07)


prof = [(0, .024), (.060, .0235), (.084, .0220), (.0855, .030)] + [(p.x, p.y) for p in line([(.0860, .036, 0), (.0885, .052, 0), (.0895, .072, 0), (.0870, .087, 0), (.0775, .0980, 0), (.0600, .1040, 0), (.0350, .1050, 0), (.0150, .1040, 0), (.0002, .1035, 0)], 60)]
lathe('cap', prof, velvet, 320, puff)


LEAF_EDGE = [(0, .0262), (.0036, .0176), (.0094, .0190), (.0094, .0132), (.0172, .0146), (.0142, .0098), (.0226, .0081), (.0152, .0044), (.0176, .0014), (.0076, -.0030), (.0106, -.0122), (.0058, -.0106), (.0052, -.0152), (.0026, -.0124), (0, -.0170)]
LILY_EDGE = [(0, .0240), (.0048, .0122), (.0038, .0085), (.0086, .0130), (.0133, .0108), (.0141, .0052), (.0100, .0032), (.0088, .0068), (.0046, .0022), (.0046, -.0026), (0, -.0086)]
both = lambda half_: half_ + [(-x, z) for x, z in half_[-2:0:-1]]
# Closes the gaps between the blades, so that the light outline always finds gold behind them.
for k in range(8):
    f = on_ring(k * STEP, lean); add('back', [f(x * .99, z * .99 + .0545, .0030) for x, z in both(LEAF_EDGE)] + [f(0, .0545, .0030)], [(i, (i + 1) % 28, 28) for i in range(28)])
    f = on_ring((k + .5) * STEP, lean); add('back', [f(x * .91, z * .91 + .0505, .0002) for x, z in both(LILY_EDGE)], [tuple(range(20))])


def light():
    """The parts that differ, in one mesh with its UV. around() completes it, about 3 300 triangles.

    An eighth is drawn once and used all around, only the front of the band is another one. The engraving, the stones and the small beads are only drawn."""
    made = []

    def new(vs, fs, part=0):
        """part: 0 once, 1 eight times, 2 seven times (not at the front), 3 and 4 once with less drawing."""
        me = D.meshes.new('light'); me.from_pydata([tuple(v) for v in vs], [], fs); bm = bmesh.new(); bm.from_mesh(me)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bmesh.ops.triangulate(bm, faces=bm.faces); keep(bm, part)

    def keep(bm, part):
        layer = bm.faces.layers.int.new('part')
        for f in bm.faces: f[layer] = part
        me = D.meshes.new('light'); bm.to_mesh(me); bm.free(); o = D.objects.new('light', me); S.collection.objects.link(o); made.append(o)

    def turned(prof, n, k0=0, k1=None, part=0):
        whole = k1 is None; m = n if whole else k1 - k0 + 1; vs = [(r * sin(2 * pi * (k + k0) / n), -r * cos(2 * pi * (k + k0) / n), z) for r, z in prof for k in range(m)]
        fs = [(j * m + k, j * m + (k + 1) % m, (j + 1) * m + (k + 1) % m, (j + 1) * m + k) for j in range(len(prof) - 1) for k in range(m if whole else m - 1)]
        me = D.meshes.new('light'); me.from_pydata(vs, [], fs); bm = bmesh.new(); bm.from_mesh(me); bm.normal_update()
        bm.faces.ensure_lookup_table(); f = max(bm.faces, key=lambda f: math.hypot(*f.calc_center_median()[:2])); c = f.calc_center_median()
        if f.normal.x * c.x + f.normal.y * c.y < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces)
        bmesh.ops.triangulate(bm, faces=bm.faces); keep(bm, part)

    # Band, from the bottom up on the outside and down on the inside.
    BAND = [(.0868, .001), (.0925, .0005), (.0925, .0075), (.0912, .0090), (.0912, .0270), (.0925, .0290), (.0922, .0352), (.0870, .0400), (.0868, .0290)]
    turned(BAND, 32, -2, 2, 0); turned(BAND, 32, -2, 2, 2)
    turned([(.0072, .1180), (.0060, .1230), (.0060, .1330), (.0088, .1350), (.0080, .1420)], 7)
    bm = bmesh.new(); bm.from_mesh(PARTS['cap'][0].data); bmesh.ops.translate(bm, verts=bm.verts, vec=-AT); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.0002); bmesh.ops.triangulate(bm, faces=bm.faces)
    me = D.meshes.new('light'); n = len(bm.faces); bm.to_mesh(me); bm.free(); o = D.objects.new('light', me); S.collection.objects.link(o); d = o.modifiers.new('d', 'DECIMATE'); d.ratio = 480 / n
    dep = bpy.context.evaluated_depsgraph_get(); bm = bmesh.new(); bm.from_mesh(D.meshes.new_from_object(o.evaluated_get(dep))); D.objects.remove(o)
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.calc_center_median().z < .032], context='FACES'); keep(bm, 3)
    new([(.088 * sin(pi / 8 * k), -.088 * cos(pi / 8 * k), .024) for k in range(16)], [tuple(range(16))[::-1]], 4)
    # The lily on the top is a plate with its outline, the volutes are diamonds along their curl.
    half_ = [(0, .0242), (.0036, .0166), (.0050, .0118), (.0042, .0085), (.0066, .0126), (.0100, .0132), (.0134, .0106), (.0142, .0052), (.0114, .0030), (.0096, .0034), (.0088, .0072), (.0050, .0010), (.0040, -.0010)]; edge = half_ + [(-x, z) for x, z in half_[:0:-1]]; n = len(edge)
    new([(x * 1.72, y, z * 1.72 + .1425) for y in (-.0062, .0062) for x, z in edge], [tuple(range(n)), tuple(range(n, 2 * n))[::-1]] + [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)])
    for s in (-1, 1):
        path = [(.0030, .019, .0008), (.0046, .0100, .0026), (.0085, .0040, .0032), (.0140, .0038, .0030), (.0160, .0085, .0024), (.0118, .0088, .0012)]; vs = []
        for i, (x, z, w) in enumerate(path):
            a, b = path[max(i - 1, 0)], path[min(i + 1, 5)]; l = math.hypot(b[0] - a[0], b[1] - a[1]); nx, nz = -(b[1] - a[1]) / l * w, (b[0] - a[0]) / l * w; z += .1165
            vs += [(s * (x + nx), 0, z + nz), (s * x, -.0050, z), (s * (x - nx), 0, z - nz), (s * x, .0050, z)]
        new(vs, [(4 * i + j, 4 * i + (j + 1) % 4, 4 * i + 4 + (j + 1) % 4, 4 * i + 4 + j) for i in range(5) for j in range(4)])
    # One eighth, around the front.
    u, side, up = Vector((0, -1, 0)), Vector((1, 0, 0)), Vector((0, 0, 1)); vs = []; steps = (0, .16, .30, .42, .52, .61, .71, .84, 1)
    for i in steps:
        p, out, way = arch_at(i)
        for x, d in ((-1, -.0014), (-1, .0020), (1, .0020), (1, -.0014)): q = p + out * d; vs.append(u * q.x + up * q.y + side * (x * half(i)))
    new(vs, [(4 * i + j, 4 * i + (j + 1) % 4, 4 * i + 4 + (j + 1) % 4, 4 * i + 4 + j) for i in range(len(steps) - 1) for j in range(4)], 1)
    for t in (.318, .525, .600, .668, .73, .79, .85):
        p, out, way = arch_at(t); o, w = u * out.x + up * out.y, u * way.x + up * way.y; c = u * p.x + up * p.y; r = 1 if t < .75 else .82; turn = [pi / 4 + pi / 2 * i for i in range(4)]
        new([c + (side * cos(a) + w * sin(a)) * (.0040 * r) + o * .0012 for a in turn] + [c + (side * cos(a) + w * sin(a)) * (.0029 * r) + o * (.0010 + .0025 * r) for a in turn] + [c + o * (.0010 + .0036 * r)], [(i, (i + 1) % 4, 4 + (i + 1) % 4, 4 + i) for i in range(4)] + [(4 + i, 4 + (i + 1) % 4, 8) for i in range(4)], 1)
    f = on_ring(0, lean); edge = both(LEAF_EDGE); n = len(edge)      # tips and valleys around a raised middle, flat behind
    new([f(x, z + .0545, .0036) for x, z in edge] + [f(0, .0545, .0078), f(0, .0545, .0008)], [(i, (i + 1) % n, n) for i in range(n)] + [((i + 1) % n, i, n + 1) for i in range(n)], 1)
    f = on_ring(STEP / 2, lean); edge = both(LILY_EDGE); n = len(edge); new([f(x * .92, z * .92 + .0505, d) for d in (.0030, -.0010) for x, z in edge], [tuple(range(n)), tuple(range(n, 2 * n))[::-1]], 1)
    for s in (-1, 1):
        f = on_ring(0, lean); far = R * STEP / 2; path = [(.0100, .0475), (.0150, .0402), (.0235, .0388), (far - .0025, .0480)]; vs = []
        for i, (x, z) in enumerate(path):
            a, b = path[max(i - 1, 0)], path[min(i + 1, 3)]; l = math.hypot(b[0] - a[0], b[1] - a[1]); nx, nz = -(b[1] - a[1]) / l * .0021, (b[0] - a[0]) / l * .0021
            vs += [f(s * (x + nx), z + nz, .0002), f(s * x, z, .0026), f(s * (x - nx), z - nz, .0002)]
        new(vs, [(3 * i + j, 3 * i + (j + 1) % 3, 3 * i + 3 + (j + 1) % 3, 3 * i + 3 + j) for i in range(3) for j in range(3)], 1)
    # Join, unfold once, then the eighth goes around with the same UV.
    bpy.ops.object.select_all(action='DESELECT')
    for o in made: o.data.uv_layers.new(name='UVMap'); o.select_set(True)
    bpy.context.view_layer.objects.active = o = made[0]; bpy.ops.object.join(); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(62), island_margin=.004, area_weight=.2, correct_aspect=False); bpy.ops.uv.average_islands_scale(); bpy.ops.object.mode_set(mode='OBJECT')
    bm = bmesh.new(); bm.from_mesh(o.data); layer = bm.faces.layers.int['part']; uv = bm.loops.layers.uv.active
    for f in bm.faces:
        for l in f.loops: l[uv].uv *= {3: .6, 4: .2}.get(f[layer], 1)
    bmesh.ops.translate(bm, verts=bm.verts, vec=AT); bm.to_mesh(o.data); bm.free(); return [o]


def around(o):
    """The eighth, unfolded and in its place on the sheet, goes around."""
    bm = bmesh.new(); bm.from_mesh(o.data); layer = bm.faces.layers.int['part']; turns = {part: [f for f in bm.faces if f[layer] == part] for part in (1, 2)}
    for part, first in turns.items():
        for k in range(1, 8):
            got = bmesh.ops.duplicate(bm, geom=first)['geom']; bmesh.ops.rotate(bm, verts=[v for v in got if isinstance(v, bmesh.types.BMVert)], cent=AT, matrix=Matrix.Rotation(k * STEP, 3, 'Z'))
    bmesh.ops.delete(bm, geom=turns[2], context='FACES'); bm.faces.layers.int.remove(layer); bm.to_mesh(o.data); bm.free()
