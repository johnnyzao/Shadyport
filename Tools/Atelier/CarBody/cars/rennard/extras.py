"""Separate small parts of the rear-engined Rennard coupe. extras() gives (part, slot, soup) on the y<0 half; whole() holds what crosses the centre or has one side only."""
import numpy as np
from draw import *
from soup import blob, faces, flip, pack
from detail import depth, ribbon
from car import NOSE

SILVER, AMBER, LIGHT, TRIM, MESH = "Bay9EAAB6", "amber", "BayECF6FF", "Bay121820", "Bay131920"
LINE = "BayD8DFE4"
CARBON = "Bay1A1D22"
MIRROR = np.array([1, -1, 1.])


def box(lo, hi):
    lo, hi = np.array(lo, float), np.array(hi, float)
    T, N = [], []
    for a in range(3):
        for side, w in ((-1, lo), (1, hi)):
            u, v = [i for i in range(3) if i != a]
            q = []
            for i, j in ((0, 0), (1, 0), (1, 1), (0, 1)):
                p = np.zeros(3)
                p[a], p[u], p[v] = w[a], (lo, hi)[i][u], (lo, hi)[j][v]
                q.append(p)
            n = np.zeros(3)
            n[a] = side
            T += [[q[0], q[1], q[2]], [q[0], q[2], q[3]]]
            N += [[n] * 3] * 2
    return pack(T, N)


def pipe(x0, x1, y, z, r, n, ends=(False, False), out=1):
    """Round pipe along the car. out=-1 shows its inside."""
    a = np.linspace(0, 2 * np.pi, n + 1)
    c = np.stack([np.zeros(n + 1), np.cos(a), np.sin(a)], 1)
    p, q = c * r + [x0, y, z], c * r + [x1, y, z]
    T, N = [], []
    for i in range(n):
        T += [[p[i], p[i + 1], q[i + 1]], [p[i], q[i + 1], q[i]]]
        N += [[c[i] * out, c[i + 1] * out, c[i + 1] * out], [c[i] * out, c[i + 1] * out, c[i] * out]]
        for x, k, s in ((p, ends[0], x0 - x1), (q, ends[1], x1 - x0)):
            if k:
                T.append([[x[0, 0], y, z], x[i], x[i + 1]])
                N.append([[np.sign(s), 0, 0]] * 3)
    return pack(T, N)


def rounded(x0, x1, z0, z1, r, n=4):
    q = []
    for cx, cz, a in ((x1 - r, z1 - r, 0), (x0 + r, z1 - r, 90), (x0 + r, z0 + r, 180), (x1 - r, z0 + r, 270)):
        t = np.radians(np.linspace(a, a + 90, n))
        q += list(np.stack([cx + r * np.cos(t), cz + r * np.sin(t)], 1))
    return np.array(q + q[:1])


def circle(a, b, r, n):
    t = np.linspace(0, 2 * np.pi, n + 1)
    return np.stack([a + r * np.cos(t), b + r * np.sin(t)], 1)


def sample(q, n=11):
    """The same line with more points, so that a joint follows the skin."""
    q = np.array(q, float)
    t = np.r_[0, np.cumsum(np.hypot(*np.diff(q, axis=0).T))]
    return np.stack([np.interp(np.linspace(0, t[-1], n), t, q[:, k]) for k in (0, 1)], 1)


def dish(sheet, a, b, r, n, lift=.15, dome=.35, wide=None):
    """Round lens lying on the skin, a little higher in the middle."""
    h, v, d, sg = AX[sheet]
    # a calm curve through the skin under the lens, so its facets never flicker
    f = wide or r  # lenses inside each other share one curve, so they never cross
    P = np.array([(a + f * k * np.cos(t), b + f * k * np.sin(t)) for k in (.35, .7, 1) for t in np.linspace(0, 2 * np.pi, 13)[:-1]])
    base = lambda q: np.stack([np.ones(len(q)), *(np.atleast_2d(q) - [a, b]).T, *((np.atleast_2d(q) - [a, b]) ** 2).T, np.prod(np.atleast_2d(q) - [a, b], axis=1)], 1)
    fit = np.linalg.lstsq(base(P), np.array([depth(sheet, *q) for q in P]), rcond=None)[0]
    calm = lambda q: base(np.atleast_2d(q)) @ fit
    c = float(calm((a, b))[0])
    R = []
    for k, up in ((1, -.5), (1, lift), (.6, lift + dome * .7)):
        q = circle(a, b, r * k, n)[:-1]
        p = np.zeros((n, 3))
        p[:, h], p[:, v] = q.T
        p[:, d] = sg * (calm(q) + up)
        R.append(p)
    m = np.zeros(3)
    m[h], m[v], m[d] = a, b, sg * (c + lift + dome)
    core = m.copy()
    core[d] -= sg * 6
    T = [t for p, q in zip(R, R[1:]) for i in range(n) for t in ([p[i], p[(i + 1) % n], q[(i + 1) % n]], [p[i], q[(i + 1) % n], q[i]])]
    T += [[R[-1][i], R[-1][(i + 1) % n], m] for i in range(n)]
    T = np.array(T)
    N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])
    N *= np.where(((T.mean(1) - core) * N).sum(1) < 0, -1, 1)[:, None]
    face = np.zeros(3)  # one normal for the whole lens: its facets are too small to shade one by one
    face[h], face[v], face[d] = -fit[1], -fit[2], sg
    N[n * 2:] = face / np.linalg.norm(face)
    return pack(T, np.repeat(N[:, None], 3, 1))


def ears(q):
    """Triangles of a closed simple outline."""
    q = np.asarray(q, float)
    turn = lambda a, b, c: (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    way = np.sign(sum(q[i - 1, 0] * q[i, 1] - q[i, 0] * q[i - 1, 1] for i in range(len(q))))
    ids, out = list(range(len(q))), []
    while len(ids) > 3:
        for i in range(len(ids)):
            a, b, c = ids[i - 1], ids[i], ids[(i + 1) % len(ids)]
            if turn(q[a], q[b], q[c]) * way > 0 and not any(min(turn(q[a], q[b], q[p]) * way, turn(q[b], q[c], q[p]) * way, turn(q[c], q[a], q[p]) * way) >= 0 for p in ids if p not in (a, b, c)):
                out.append((a, b, c))
                del ids[i]
                break
        else:
            break
    return out + [tuple(ids)]


def loft(rings, ends=(False, False), sharp=40):
    """Skin over closed outlines of the same length. Normals are smooth along the outline up to sharp degrees."""
    R = np.asarray(rings, float)
    m = R.shape[1]
    C = R.mean(1)
    T, N = [], []
    face = np.zeros((len(R) - 1, m, 3))
    for i in range(len(R) - 1):
        for k in range(m):
            l = (k + 1) % m
            n = np.cross(R[i, l] - R[i, k], R[i + 1, k] - R[i, k]) + np.cross(R[i + 1, k] - R[i + 1, l], R[i, l] - R[i + 1, l])
            mid = (R[i, k] + R[i, l] + R[i + 1, k] + R[i + 1, l]) / 4 - (C[i] + C[i + 1]) / 2
            face[i, k] = n / max(np.linalg.norm(n), 1e-9) * (np.sign(n @ mid) or 1)
    lim = np.cos(np.radians(sharp))

    def soft(i, k, f):
        """Normal at corner k of ring i: the faces around it that bend less than the limit."""
        near = [face[a, b % m] for a in (i - 1, i) if 0 <= a < len(face) for b in (k - 1, k)]
        return sum(n for n in near if n @ f > lim)
    for i in range(len(R) - 1):
        for k in range(m):
            l, f = (k + 1) % m, face[i, k]
            if not f.any():
                continue
            T += [[R[i, k], R[i, l], R[i + 1, l]], [R[i, k], R[i + 1, l], R[i + 1, k]]]
            N += [[soft(i, k, f), soft(i, l, f), soft(i + 1, l, f)], [soft(i, k, f), soft(i + 1, l, f), soft(i + 1, k, f)]]
    for r, on, other in ((R[0], ends[0], R[-1]), (R[-1], ends[1], R[0])):
        if on:
            n = np.cross(r[1] - r[0], r[m // 2] - r[0])
            s = np.ptp(r, 0)
            drop = int(np.argmin(s))
            n = np.zeros(3)
            n[drop] = np.sign(r.mean(0)[drop] - other.mean(0)[drop])
            for t in ears(np.delete(r, drop, 1)):
                T.append(r[list(t)])
                N.append([n] * 3)
    return pack(T, N)


# the wing: a painted base across the tail and a black blade on two feet. Each row: y, then x of front and rear, then heights
BASE = [(-.02, -190.6, -215.1, 95.7, 96.3, 92.4, -211.4, 86.0), (14, -190.4, -214.8, 95.5, 96.2, 92.3, -211.0, 86.0), (25, -190.0, -213.8, 95.2, 95.9, 92.0, -209.8, 86.0), (34, -189.4, -212.3, 94.5, 95.1, 91.2, -208.4, 85.8), (41, -188.4, -210.7, 93.2, 94.3, 90.8, -206.6, 85.4), (45.5, -187.2, -209.4, 92.2, 93.9, 90.8, -207.6, 88.0)]
TIP = [(41, -188.6, -210.4, 93.0, 94.1, 90.9), (47, -186.6, -208.8, 91.8, 93.8, 90.4), (52, -185.6, -207.4, 90.9, 93.3, 89.6), (60, -184.0, -205.2, 91.4, 92.7, 89.3), (65, -182.6, -203.6, 92.6, 92.8, 89.8), (67, -183.6, -202.0, 92.4, 92.4, 91.0)]
# y, x of front and rear, height of the chord there, thickness
BLADE = [(-.02, -199.8, -219.9, 101.6, 105.0, 2.3), (14, -199.2, -219.4, 101.3, 104.8, 2.3), (25, -198.0, -218.3, 100.8, 104.2, 2.3), (36, -196.0, -216.4, 100.2, 103.2, 2.2), (44, -194.2, -214.6, 99.4, 102.2, 2.1), (52, -192.2, -212.6, 98.0, 101.0, 2.0), (60, -189.9, -207.6, 96.8, 99.0, 1.8), (66, -188.0, -203.4, 96.0, 97.2, 1.4), (68, -188.8, -201.0, 95.9, 96.4, .7)]
FOIL = [(0, .45), (.05, .92), (.3, 1), (.7, .95), (.96, .8), (1, .5), (.96, .2), (.6, 0), (.2, .05), (.04, .15)]  # along the chord, up through the thickness


def deck(x, y):
    """Height of the engine cover under the wing. Behind its rear edge it holds the last height."""
    for more in range(0, 30, 2):
        z = depth("top", x + more, y)
        if z == z:
            return z
    raise ValueError((x, y))


def wing(lod):
    step = (1, 1, 2)[lod]
    o = []
    rings = []
    for y, x0, x1, a, b, c, x2, d in BASE[::step]:
        low = lambda x: deck(x, y) - .9
        rings.append([(x0 + 2.5, y, low(x0 + 2.5)), (x0, y, a), (x1 + 6, y, b + .1), (x1 + .8, y, b), (x1, y, b - .8), (x1 + .1, y, c), (x2, y, max(d, low(x2))), (x2 + 3, y, low(x2 + 3)), *((x2 + 3 + (x0 - x2 - .5) * k, y, low(x2 + 3 + (x0 - x2 - .5) * k)) for k in (.25, .5, .75))])  # the bottom follows the lid, else it shows through its lining
    o.append(("Boot", "paint", loft(rings, (False, True), sharp=35)))
    rings = [[(x0, y, a - 1.2), (x0 + .4, y, a - .3), (x0 - 1.6, y, a + .1), (x1 + 5, y, b + .1), (x1 + .7, y, b), (x1, y, b - .8), (x1 + .5, y, c + .2), (x1 + 4, y, c - .3), (x0 - 2, y, c + .4 if y > 50 else a - 2.0)] for y, x0, x1, a, b, c in TIP]
    o.append(("Boot", "paint", loft(rings, (True, True), sharp=35)))
    foil = FOIL if lod < 2 else [FOIL[i] for i in (0, 2, 4, 5, 7, 9)]
    rings = [[(x0 + (x1 - x0) * u, y, za + (zb - za) * u + h * (v - .5)) for u, v in foil] for y, x0, x1, za, zb, h in (BLADE if lod < 2 else BLADE[::2])]
    o.append(("Boot", CARBON, loft(rings, (False, True), sharp=50)))
    top = lambda x: np.interp(x, [-214, -195], [102.0, 99.6]) - .5
    R = []
    for up in (0, 1):
        ring = []
        for x, w in ((-197, .3), (-199, 1.0), (-206, 1.1), (-209, .3)):
            ring.append((x - 1.5 * up, 40 - w, top(x) if up else 93.0))
        for x, w in ((-209, .3), (-206, 1.1), (-199, 1.0), (-197, .3)):
            ring.append((x - 1.5 * up, 40 + w, top(x) if up else 93.0))
        R.append(ring)
    o.append(("Boot", CARBON, loft(R, sharp=50)))
    return o


def patch(sheet, rows, up):
    """Sheet laid on the skin. rows: (v, from, to) lines across it."""
    h, v, d, sg = AX[sheet]
    G = []
    for b, a0, a1 in rows:
        line = []
        for a in np.linspace(a0, a1, 9):
            p = np.zeros(3)
            p[h], p[v], p[d] = a, b, sg * (depth(sheet, a, b) + up)
            line.append(p)
        G.append(line)
    T = [t for p, q in zip(G, G[1:]) for i in range(8) for t in ([p[i], p[i + 1], q[i + 1]], [p[i], q[i + 1], q[i]])]
    n = np.zeros(3)
    n[d] = sg
    return pack(T, [[n] * 3] * len(T))


def beam(ys, face, z0, z1, thick, way=1):
    """Lens or bar across the nose (way 1) or the tail (way -1) that follows its curve in plan."""
    R = []
    for y in ys:
        x, lo, hi = face(y), z0(y), z1(y)
        e = min(.5, (hi - lo) / 3)
        R.append([(x - way * thick, y, lo), (x - way * .4, y, lo), (x, y, lo + e), (x, y, hi - e), (x - way * .4, y, hi), (x - way * thick, y, hi)])
    return loft(R, (True, True))


def lying(x, z, w, h, nu, nv, up=.3, thick=1.5, tilt=0.):
    """Long lens lying on the flank."""
    lean = -(depth("side", x + 4, z) - depth("side", x - 4, z)) / 8
    t = blob((0, 0, 0), (w, thick, h), (3.4, 2.6), nu, nv)
    t[:, :, 2] += t[:, :, 0] * tilt
    t[:, :, 1] += t[:, :, 0] * lean
    n = t[:, :, 3:6].copy()
    t[:, :, 3] -= n[:, :, 1] * lean
    t[:, :, 3:6] /= np.linalg.norm(t[:, :, 3:6], axis=2, keepdims=True)
    t[:, :, :3] += [x, -depth("side", x, z) + up, z]
    return t


flat = lambda z: lambda y: z


def extras(lod):
    nu, nv = ((20, 10), (12, 6), (8, 4))[lod]
    m = (24, 14, 8)[lod]
    few = (1, 2, 3)[lod]
    o = wing(lod)
    # mirror on the door: painted shell, black foot, glass
    o.append(("Front", "paint", blob((33.4, 91.6, 92.7), (7.2, 9.6, 6.6), (3.4, 2.9), nu, nv, .4)))
    o.append(("Front", "onyx", blob((37.6, 81.6, 87.0), (5.4, 6.0, 2.6), (3, 2.6), max(8, nu // 2), 4, .2)))
    o.append(("Front", SILVER, blob((26.4, 91.9, 92.7), (.9, 8.0, 5.4), (5, 3), nu, max(4, nv // 2), .4)))
    # flap of the door handle over its bowl, dark gap below it
    y = depth("side", -42, 76.5)
    o.append(("Front", "paint", blob((-41.7, y - .7, 72.4), (10.2, 1.2, 1.9), (5, 3), nu, max(4, nv // 2))))
    if lod < 2:
        o.append(("Front", "onyx", blob((-41.7, y - 1.6, 69.4), (9.0, .5, .8), (4, 3), nu, 4)))
        for q in ([(180.6, 56.7), (172, 56.6), (160.6, 56.6)], [(-136.6, 75.6), (-148, 76.9), (-164.4, 77.9)]):
            o.append(("Body", "Bay7C828A", ribbon("side", sample(q, 24 // few), .32, .14, .5)))
        o.append(("Body", "Bay7C828A", ribbon("top", sample([(208.4, 39.4), (203.6, 47), (197.6, 57), (190.4, 68.6), (184.4, 76)], 24 // few), .32, .14, .5)))
    # turn signal between headlamp and wheel: smoked lens with an amber core
    o.append(("Body", "Bay343B43", lying(160.6, 58.9, 9.2, 1.8, nu, max(4, nv // 2), -.35, 1.0, -.02)))
    if lod < 2:
        o.append(("Body", AMBER, lying(160.2, 58.9, 7.0, .55, nu, 4, -.2, 1.1, -.02)))
    # headlamp: projector in the middle and the four light points round it
    o.append(("Body", "Bay8B98A6", dish("top", 171, 69.4, 5.0, m, .25, 0, 5.0)))
    o.append(("Body", "Bay14181D", dish("top", 171, 69.4, 4.4, m, .5, .2, 5.0)))
    for x, y in ((164.4, 64.6), (163.6, 74.6), (178.4, 63.4), (177.2, 73.6)):
        o.append(("Body", LIGHT, dish("top", x, y, 1.9, max(6, m // 2), .3, .3)))
    # front intakes: broad blade with the running light, two thin blades below it
    ys = lambda a, b, n: np.linspace(a, b, max(3, n // few))
    edge = lambda y: np.interp(y, [40, 45, 52, 60, 68, 75, 80, 82.5], [220.2, 218.9, 215.6, 211.2, 205.8, 200.0, 195.0, 192.4])
    low = lambda y: np.interp(y, [40, 45], [38.4, 38.0])
    o.append(("Body", CARBON, beam(ys(40.4, 82.6, 10), edge, low, lambda y: np.interp(y, [40, 47], [40.8, 42.0]), 13)))
    o.append(("Body", LINE, beam(ys(48, 79, 8), lambda y: edge(y) + .3, flat(40.0), flat(40.9), 1)))
    if lod < 2:
        thin = lambda y: edge(y) - np.interp(y, [40, 60, 80], [6.8, 5.6, 4.4])
        for z in (32.0, 27.0):
            o.append(("Body", "Bay2A2E35", beam(ys(39.4, 81.5, 8), lambda y: thin(y) - (32 - z) * .4, flat(z - .7), flat(z + .7), 9)))
        for z in (32.6, 29.2, 25.8):
            o.append(("Body", "Bay2A2E35", beam([-.02, 16, 32.8], lambda y: NOSE(y) - 16, flat(z - .45), flat(z + .45), 3)))
        for y in np.arange(3, 42, 3.)[::few]:  # louvres of the engine cover
            o.append(("Boot", "Bay343B43", ribbon("top", [(-178.4, y), (-184, y), (-189.6, y)], 1.5, 1.2, .4)))
    # light bar across the tail
    bar = lambda y: np.interp(y, [0, 14, 25, 33, 40, 48, 52, 60, 66, 72, 76, 78], [-217.6, -217.1, -215.9, -214.4, -212.5, -209.4, -207.2, -201.4, -195.8, -188.6, -183.0, -179.8])
    high = lambda y: np.interp(y, [0, 25, 40, 52, 60, 66, 76, 78], [79.9, 79.8, 79.6, 79.0, 78.6, 78.2, 77.6, 77.4])
    o.append(("Body", "ruby", beam([-.02, *ys(10, 77.6, 14)], bar, lambda y: high(y) - 2.0, high, 5, -1)))
    o.append(("Boot", "ruby", beam([-.02, 9, 18], lambda y: np.interp(y, [0, 18], [-215.5, -215.0]), flat(93.2), flat(94.6), 1, -1)))
    return o


def whole(lod):
    n = (24, 14, 8)[lod]
    o = []
    # blank number plate behind, 33 by 11, on the slope of its recess
    for slot, half, high, out in ((MESH, 17.7, 6.0, 1.2), ("BayD8DFE4", 16.9, 5.3, 1.5)):
        t = box((-222.0 - out, -half, 55.6 - high), (-220, half, 55.6 + high))
        t[:, :, 0] -= (61.4 - t[:, :, 2]) * .115
        o.append(("Body", slot, t))
    # dark grille of the diffuser between the two round exhausts
    o.append(("Body", MESH, box((-222.2, -27, 30.2), (-214, 27, 37.4))))
    if lod < 2:
        for z in (32.4, 35.0):
            o.append(("Body", "Bay2A2E35", box((-222.8, -26.6, z - .4), (-215, 26.6, z + .4))))
    for s in (-1, 1):
        y, z, a, b = s * 41.5, 31.2, 6.7, 5.7
        o += [("Body", "aluminium", pipe(-205, -226.0, y, z, a, n)), ("Body", "onyx", pipe(-226.0, -212, y, z, b, n, (False, False), -1)), ("Body", "onyx", pipe(-213, -212.4, y, z, b + .2, n, (True, False)))]
        t = np.linspace(0, 2 * np.pi, n + 1)
        p, q = (np.c_[np.full(n + 1, -226.0), y + r * np.cos(t), z + r * np.sin(t)] for r in (a, b))
        T = [k for i in range(n) for k in ([p[i], p[i + 1], q[i + 1]], [p[i], q[i + 1], q[i]])]
        o.append(("Body", "aluminium", pack(T, [[[-1, 0, 0]] * 3] * len(T))))
    if lod < 2:
        o.append(("Body", "onyx", ribbon("top", sample([(92.2, 10), (90.8, 24), (87.6, 36), (83.4, 47)], 6), 1.1, 1.0)))
        o.append(("Body", "onyx", flip(ribbon("top", sample([(91.4, 14), (89.2, 28), (85.4, 41), (80.4, 52)], 6), 1.1, 1.0))))
    return o
