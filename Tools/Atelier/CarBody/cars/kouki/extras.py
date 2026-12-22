"""Separate small parts of the Kouki coupe. extras() gives (part, slot, soup) on the y<0 half; whole() holds what crosses the centre or has one side only."""
import numpy as np
from draw import *
from soup import blob, faces, flip, pack
from detail import depth, ribbon
from car import DT, NOSE

SILVER, AMBER, LIGHT, TRIM, MESH = "Bay9EAAB6", "amber", "BayECF6FF", "Bay121820", "Bay131920"
LINE = "BayD8DFE4"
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


def dish(sheet, a, b, r, n, lift=.15, dome=.35):
    """Round lens lying on the skin, a little higher in the middle."""
    h, v, d, sg = AX[sheet]
    # a calm curve through the skin under the lens, so its facets never flicker
    P = np.array([(a + r * k * np.cos(t), b + r * k * np.sin(t)) for k in (.35, .7, 1) for t in np.linspace(0, 2 * np.pi, 13)[:-1]])
    base = lambda q: np.stack([np.ones(len(q)), *(np.atleast_2d(q) - [a, b]).T, *((np.atleast_2d(q) - [a, b]) ** 2).T], 1)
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


# rear wing: one blade that turns down into two legs. Outline of its section: 0 to 1 from the tail to the front, 0 to 1 from the inner to the outer side
SECTION = [(0, .84), (.035, 1), (.35, 1), (.72, .97), (.92, .86), (1, .56), (1, .28), (.95, .08), (.72, 0), (.4, .02), (.15, .12), (.06, .42)]
# outer y z, inner y z, x of the tail and of the front, measured on the source
STATIONS = [(0, 103.9, 0, 99.2, -211.0, -190.7), (30, 103.7, 30, 99.1, -210.7, -190.6), (52, 102.8, 52, 98.4, -210.0, -189.8), (59.2, 102.3, 56, 97.7, -209.8, -189.0), (62.0, 101.5, 58.4, 96.6, -209.2, -186.8),
            (63.8, 99.6, 59.7, 95.0, -208.1, -184.0), (65.2, 97.2, 60.4, 93.6, -207.0, -180.6), (66.7, 93.8, 60.9, 91.8, -205.6, -176.8), (68.2, 90.0, 61.2, 89.4, -204.0, -172.9), (68.8, None, 61.3, None, -203.6, -172.0)]


def wing(lod):
    sec = SECTION if lod < 2 else [SECTION[i] for i in (0, 1, 3, 5, 8, 10)]
    rings = []
    for i, (yo, zo, yi, zi, x0, x1) in enumerate(STATIONS):
        if lod and i in (4, 6) or lod == 2 and i in (1, 5):
            continue
        q = []
        for u, t in sec:
            x, y = x0 + (x1 - x0) * u, yi + (yo - yi) * t
            q.append((x, y, depth("top", x, y) - 1. if zo is None else zi + (zo - zi) * t))  # the foot ends just under the skin
        rings.append(q)
    return [("Boot", "paint", loft(rings, (False, True), sharp=50))]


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


def beam(ys, front, z0, z1, thick):
    """Lens or bar across the nose that follows its curve in plan."""
    R = []
    for y in ys:
        x, lo, hi = front(y), z0(y), z1(y)
        R.append([(x - thick, y, lo), (x - .4, y, lo), (x, y, lo + .5), (x, y, hi - .5), (x - .4, y, hi), (x - thick, y, hi)])
    return loft(R, (True, True))


def extras(lod):
    nu, nv = ((20, 10), (12, 6), (8, 4))[lod]
    m = (24, 14, 8)[lod]
    few = (1, 2, 3)[lod]
    o = wing(lod)
    # mirror on the door: painted shell and foot, glass
    o.append(("Front", "paint", blob((43.0, 88.4, 91.5), (7.6, 8.2, 6.6), (2.8, 2.6), nu, nv, .42)))
    o.append(("Front", "paint", blob((48.2, 79.2, 87.6), (5.6, 5.2, 2.6), (3, 2.6), max(8, nu // 2), 4, .2)))
    o.append(("Front", SILVER, blob((35.5, 88.8, 91.5), (.9, 6.6, 5.3), (5, 2.6), nu, max(4, nv // 2), .42)))
    # flap of the door handle over its bowl, dark gap below it, lock behind it
    y = depth("side", -36, 81.6) + 1.5
    o.append(("Front", "paint", blob((-35.9, y - .7, 75.0), (8.2, 1.0, 2.0), (5, 3), nu, max(4, nv // 2))))
    o.append(("Front", "onyx", blob((-35.9, y - 1.9, 71.6), (7.4, .5, 1.1), (4, 3), nu, 4)))
    if not lod:
        o.append(("Front", SILVER, blob((-48.4, depth("side", -48.4, 71.6) + .05, 70.8), (1.1, .35, 1.1), (2, 2), 12, 4)))
    # joint between wing and bumper, and between wing, sill and quarter panel
    if lod < 2:
        for q in ([(188.6, 54.95), (178, 54.8), (168, 54.72), (159.4, 54.8)], [(93.0, 42.3), (86, 42.2), (76.4, 42.2)], [(-51.0, 42.6), (-62, 42.8), (-76, 43.1), (-86.6, 43.3)], [(-191.8, 67.6), (-191.7, 58), (-191.4, 46), (-191.0, 34), (-190.9, 27)]):
            o.append(("Body", "Bay7C828A", ribbon("side", sample(q, 8 // few), .32, .1, .4)))
    # headlamp: projector, ribbed reflector, side lamp
    o.append(("Body", "Bay27384C", dish("front", 61.0, 60.0, 4.2, m, .4, .25)))
    o.append(("Body", LIGHT, dish("front", 61.0, 60.0, 2.3, max(6, m * 2 // 3), .95, .3)))
    o.append(("Body", TRIM, ribbon("front", [(67.9, 55.7), (68.0, 58), (68.2, 61), (68.4, 64.6)], .9, .15, .5)))
    o.append(("Body", TRIM, ribbon("front", [(53.6, 55.7), (53.5, 58), (53.3, 61), (53.2, 63.8)], .6, .12, .5)))
    o.append(("Body", LIGHT, dish("front", 73.6, 60.2, 2.3, max(6, m // 2), .45, .3)))
    if lod < 2:
        for y in np.arange(37.4, 51.5, 2.8 * (1 + lod)):
            o.append(("Body", LINE, ribbon("front", [(y, 56.2), (y, 58.2), (y, 60.6 + (y - 37) * .08)], .7, .35, .6)))
    # bar of the upper grille
    o.append(("Body", "Bay2A2E35", beam(np.linspace(1e-6, 33.0, (7, 4, 3)[lod]), lambda y: NOSE(y) - 10.6, lambda y: 58.7, lambda y: 60.3, 4)))
    # fog lamp and clear side lamp in the recess of the bumper
    o.append(("Body", "Bay414D59", blob((NOSE(52.6) - 7.6, 52.6, 31.0), (4.2, 5.6, 4.0), (5, 5), nu, nv, .28)))
    o.append(("Body", LINE, blob((NOSE(52.6) - 3.9, 52.6, 31.0), (.9, 4.3, 2.9), (4, 5), nu, max(4, nv // 2), .28)))
    upper = lambda y: np.interp(y, DT[:, 0], DT[:, 1]) - .5
    o.append(("Body", LINE, beam(np.linspace(60.2, 80.4, (9, 5, 3)[lod]), lambda y: np.interp(y, [60, 64, 68, 72, 75, 78, 80.4], [211.4, 209.6, 207.4, 204.6, 202.2, 198.6, 194.2]), lambda y: 32.6, upper, 3)))
    if lod < 2:
        o.append(("Body", "Bay2A2E35", beam(np.linspace(60.4, 78.6, (7, 4)[lod]), lambda y: np.interp(y, [60, 64, 68, 72, 75, 78.6], [209.2, 207.4, 205.2, 202.4, 200, 195.8]), lambda y: 29.0, lambda y: 29.9, 4)))
    # tail lamp: two bars, reversing light
    o.append(("Body", TRIM, ribbon("rear", [(43.6, 70.4), (44.2, 73), (45, 76.6), (45.8, 81.2)], 1.0, .16, .5)))
    o.append(("Body", TRIM, ribbon("rear", [(63.2, 70.4), (63.2, 73), (63.2, 77), (63.2, 80.4)], .7, .14, .5)))
    o.append(("Body", LINE, ribbon("rear", [(29.4, 75.8), (31.4, 75.8), (33.6, 75.8), (36, 75.8)], 4.4, .12, .4)))
    o.append(("Boot", "ruby", ribbon("rear", [(1e-6, 87.9), (5, 87.9), (10, 87.8), (15, 87.7)], 2.5, .3)))
    return o


def whole(lod):
    n = (24, 14, 8)[lod]
    o = []
    # blank number plates, 33 by 16.5
    front = 225.2  # just ahead of the skin at its fullest point
    for x, z, d in ((front + .9, 41, 1), (-depth("rear", 5, 42) - 1.6, 42.4, -1)):
        lo, hi = sorted((x - d * 3, x + d * .5))
        o.append(("Body", MESH, box((lo, -17, z - 8.4), (hi, 17, z + 8.4))))
        lo, hi = sorted((x + d * .4, x + d * .7))
        o.append(("Body", "BayD8DFE4", box((lo, -16.5, z - 7.9), (hi, 16.5, z + 7.9))))
    o.append(("Body", "paint", box((212, -2.2, 25.6), (219.4, 2.2, 35.2))))  # post of the lower intake
    # single exhaust on the left, in a dark cut of the bumper
    rows = [(27.8, 31.6, 50.4), (29.4, 31.4, 50.6), (31.4, 31.8, 50.2), (33, 32.8, 49.2), (34.2, 34.6, 47.4), (34.8, 37, 45)]
    o.append(("Body", "onyx", patch("rear", rows, .3)))
    y, z, a, b = 41.0, 28.6, 5.0, 4.4
    o += [("Body", "aluminium", pipe(-196, -220.6, y, z, a, n)), ("Body", "onyx", pipe(-220.6, -209, y, z, b, n, (False, False), -1)), ("Body", "onyx", pipe(-210, -209.4, y, z, b + .2, n, (True, False)))]
    t = np.linspace(0, 2 * np.pi, n + 1)
    a, b = (np.c_[np.full(n + 1, -220.6), y + r * np.cos(t), z + r * np.sin(t)] for r in (a, b))
    T = [q for i in range(n) for q in ([a[i], a[i + 1], b[i + 1]], [a[i], b[i + 1], b[i]])]
    o.append(("Body", "aluminium", pack(T, [[[-1, 0, 0]] * 3] * len(T))))
    if lod < 2:
        o.append(("Body", "onyx", flip(ribbon("side", sample(rounded(-164, -147.6, 65.6, 80.4, 3.2, 6), (57, 29)[lod]), .45, .16, .5))))  # filler on the right side only
        for q in ([(85.6, 1), (84.6, 20), (81.6, 37)], [(86.4, 24), (85.0, 34), (80.6, 50), (76.4, 62)], [(-157.4, 1), (-155.4, 20), (-150.6, 40)]):
            o.append(("Body", "onyx", flip(ribbon("top", sample(q, 6), 1.2, 1.1))))  # wipers
    return o
