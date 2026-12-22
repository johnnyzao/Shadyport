"""Separate small parts of the Sopra coupe. extras() gives (part, slot, soup) on the y<0 half; whole() holds what crosses the centre or has one side only."""
import numpy as np
from draw import *
from soup import blob, faces, flip, pack
from detail import depth, ribbon
from car import NOSE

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


# hoop wing: a wide blade that turns down into two broad feet. Outline of its section: 0 to 1 from the tail to the front, 0 to 1 from the inner to the outer side
SECTION = [(0, .80), (.03, 1), (.35, 1), (.72, .98), (.93, .88), (1, .60), (1, .30), (.95, .08), (.72, 0), (.4, .02), (.15, .1), (.04, .4)]
# outer y z, inner y z, x of the tail and of the front, measured on the source
STATIONS = [(0, 121.4, 0, 115.7, -211.3, -190.6), (28, 121.0, 28, 115.3, -211.3, -190.4), (48, 120.7, 48, 114.0, -211.3, -190.2), (56, 120.6, 54, 113.0, -211.7, -190.0), (59.8, 120.3, 56.8, 111.2, -212.4, -189.6),
            (61.6, 117.8, 58.0, 108.6, -213.2, -189.0), (63.6, 112, 59.0, 105.0, -213.6, -187.2), (65.6, 105.5, 59.4, 100.8, -212.6, -183.4), (67.2, 99.4, 59.0, 97.4, -209.6, -176.4), (68.0, 94.4, 58.0, 94.4, -206.4, -168.0), (68.2, None, 57.4, None, -204.6, -163.5)]


def deck(x, y):
    """Height of the tailgate under the wing. Behind its rear edge it holds the last height."""
    for more in range(0, 30, 2):
        z = depth("top", x + more, y)
        if z == z:
            return z
    raise ValueError((x, y))


def wing(lod):
    sec = SECTION if lod < 2 else [SECTION[i] for i in (0, 1, 3, 5, 8, 10)]
    rings = []
    for i, (yo, zo, yi, zi, x0, x1) in enumerate(STATIONS):
        if lod and i in (4, 7) or lod == 2 and i in (1, 5):
            continue
        q = []
        for u, t in sec:
            x, y = x0 + (x1 - x0) * u, yi + (yo - yi) * t
            q.append((x, y, deck(x, y) - 1.2 if zo is None else max(zi + (zo - zi) * t, deck(x, y) - .6 if zo < 96 else 0)))  # the foot ends just under the skin
        rings.append(q)
    return [("Boot", "paint", loft(rings, (False, True), sharp=50))]


# front splitter: y and x of the bumper edge above it, x of the lip, height of the lip
LIP = [(1e-6, 222.6, 226.0, 17.6), (14, 221.9, 225.4, 17.5), (28, 220.4, 224.2, 16.9), (38, 217.8, 222.0, 15.9), (47, 214.8, 219.4, 14.9), (56, 210.2, 215.2, 14.5), (64, 203.6, 209.0, 14.6), (71, 195.6, 201.0, 15.2), (77, 187.0, 191.8, 16.6), (81.6, 178.6, 182.0, 18.0), (84.6, 168.2, 170.4, 18.6)]


def splitter(lod):
    q = [LIP[i] for i in ((range(11)), (0, 2, 4, 6, 7, 8, 9, 10), (0, 2, 4, 6, 8, 10))[lod]]
    rings = []
    for y, xb, xl, z in q:
        back = np.interp(y, [70, 77, 81.6, 84.6], [100, 172, 171, 166.6])  # the lip ends clear of the tyre
        way = np.array([xl - 150, y * .9])
        way /= np.linalg.norm(way)
        p = lambda x, up: (x, y, up)
        rings.append([p(max(xb - 9, back), 21.6), p(xb - .8, 21.6), p(xb - .6, 19.8), p(xl - 1.2, z + .6), p(xl, z), p(xl - .3, z - 1.0), p(xl - 1.8, 13.6 + (z - 14.5) * .35), p(max(xb - 12, back), 13.4)])
    return [("Body", "Bay1A1D22", loft(rings, (False, True), sharp=35))]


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
    o = wing(lod) + splitter(lod)
    # mirror on the door: painted shell and foot, glass
    o.append(("Front", "paint", blob((32.6, 89.4, 91.3), (6.6, 8.8, 6.3), (3.4, 3.0), nu, nv, .5)))
    o.append(("Front", "paint", blob((38.0, 82.4, 85.0), (5.2, 3.7, 3.0), (3, 2.6), max(8, nu // 2), 4, .2)))
    o.append(("Front", SILVER, blob((26.0, 89.9, 91.3), (.9, 7.0, 5.1), (5, 2.6), nu, max(4, nv // 2), .5)))
    # flap of the door handle over its bowl, dark gap below it, lock behind it
    y = depth("side", -51, 79.4) + 2.5
    o.append(("Front", "paint", blob((-50.6, y - .7, 75.0), (12.6, 1.0, 2.0), (5, 3), nu, max(4, nv // 2))))
    o.append(("Front", "onyx", blob((-50.6, y - 1.9, 72.2), (9.4, .5, 1.0), (4, 3), nu, 4)))
    if not lod:
        o.append(("Front", SILVER, blob((-60.4, y + .32, 75.2), (.8, .3, .8), (2, 2), 12, 4)))
    # joint between wing, bumper and headlamp, and of the rear quarter panel
    if lod < 2:
        for q in ([(189.6, 53.9), (180, 54.1), (170, 54.5), (159.6, 55.0)], [(-70.2, 53.5), (-80, 53.7), (-92, 54.0), (-97.6, 54.2)], [(-195.0, 77.6), (-194.8, 66), (-194.2, 52), (-193.4, 38), (-193.0, 30)]):
            o.append(("Body", "Bay7C828A", ribbon("side", sample(q, 24 // few), .32, .14, .5)))
    # side lamps and the small repeater
    for x, z, w, h, c in ((173.0, 45.8, 6.8, 2.1, AMBER), (-187.2, 53.0, 7.4, 2.2, "ruby")):
        lean = -(depth("side", x + 4, z) - depth("side", x - 4, z)) / 8
        t = blob((0, 0, 0), (w, 1.5, h), (3.4, 2.6), nu, max(4, nv // 2))
        t[:, :, 1] += t[:, :, 0] * lean  # pack turned y already: it follows the skin on the y<0 side
        n = t[:, :, 3:6].copy()
        t[:, :, 3] -= n[:, :, 1] * lean
        t[:, :, 3:6] /= np.linalg.norm(t[:, :, 3:6], axis=2, keepdims=True)
        t[:, :, :3] += [x, -depth("side", x, z) + .3, z]
        o.append(("Body", c, t))
    o.append(("Body", LINE, blob((80, depth("side", 80, 69) - .1, 69), (2.2, .6, 1.7), (4, 3), max(8, nu // 2), 4)))
    # headlamp: three round reflectors behind one lens
    for x, y, r, inner, c in ((208.6, 43.2, 4.4, 2.0, "BayB9C4CC"), (203.4, 56.4, 4.8, 3.3, LIGHT), (195.4, 68.0, 3.3, 1.7, "BayB9C4CC")):
        o.append(("Body", "Bay8B98A6", dish("top", x, y, r, m, .3, 0, r)))
        o.append(("Body", "Bay14181D", dish("top", x, y, r - .45, m, .55, 0, r)))
        o.append(("Body", c, dish("top", x, y, inner, max(6, m * 2 // 3), .8, .3, r)))
    # lamp unit over the brake duct: amber inside, clear outside
    front = lambda y: NOSE(y) - np.interp(y, [54, 60, 66, 70, 72], [4.6, 3.6, 2.8, 2.2, 1.8])
    low = lambda y: 40.2 + (y - 54) * .02
    high = lambda y: np.interp(y, [54.2, 56, 60, 65, 69, 71.4], [43.4, 44.4, 45.6, 46.0, 45.9, 45.0])
    o.append(("Body", AMBER, beam(np.linspace(54.4, 64.8, (7, 4, 3)[lod]), front, low, high, 3)))
    o.append(("Body", LINE, beam(np.linspace(65.2, 71.0, (5, 3, 2)[lod]), front, low, high, 3)))
    o.append(("Body", TRIM, beam(np.linspace(53.8, 71.4, (8, 5, 3)[lod]), lambda y: front(y) - .4, lambda y: 38.9, lambda y: 40.2, 4)))
    # tail lamp: clear, two red, amber, each with a dark ring round it
    for y, r, c in ((26.6, 4.6, "BayB9BEC4"), (38.4, 5.0, "ruby"), (50.6, 5.0, "ruby"), (62.2, 4.7, AMBER)):
        o.append(("Body", "Bay2A2E35", dish("rear", y, 79.4, r + .55, m, .12, .1)))
        o.append(("Body", c, dish("rear", y, 79.4, r, m, .4, .5, r + .55)))
    o.append(("Boot", "ruby", ribbon("rear", [(1e-6, 92.6), (6, 92.6), (12, 92.5), (17, 92.3)], 2.6, .3)))
    return o


def whole(lod):
    n = (24, 14, 8)[lod]
    o = []
    # blank number plate behind, 33 by 11
    x, z, d = -217.7 - .9, 58.0, -1
    lo, hi = sorted((x - d * 3, x + d * .5))
    o.append(("Body", MESH, box((lo, -17.5, z - 6.4), (hi, 17.5, z + 6.4))))
    lo, hi = sorted((x + d * .4, x + d * .7))
    o.append(("Body", "BayD8DFE4", box((lo, -17, z - 5.9), (hi, 17, z + 5.9))))
    # intercooler in the open bumper: silver tubes, dark fins between them, end tanks
    o.append(("Body", "Bay33383F", box((203, -29.6, 28.2), (209.4, 29.6, 39.2))))
    for z0 in np.linspace(28.6, 37.8, (7, 5, 3)[lod]):
        o.append(("Body", SILVER, box((206, -29.4, z0), (210.4, 29.4, z0 + (.75, 1, 1.4)[lod]))))
    for s in (-1, 1):
        lo, hi = sorted((s * 29.4, s * 34.6))
        o.append(("Body", SILVER, box((202, lo, 27.8), (210.8, hi, 39.6))))
    # single exhaust on the left, in a dark cut of the bumper
    y, z, a, b = 54.4, 28.4, 6.0, 5.2
    rows = [(27.7, 45.6, 63.2), (29.6, 45.8, 63.0), (31.6, 46.6, 62.2), (33.6, 48.2, 60.6), (35.2, 50.6, 58.2), (36, 53.2, 55.6)]
    o.append(("Body", "onyx", patch("rear", rows, .3)))
    o += [("Body", "aluminium", pipe(-192, -221.4, y, z, a, n)), ("Body", "onyx", pipe(-221.4, -209, y, z, b, n, (False, False), -1)), ("Body", "onyx", pipe(-210, -209.4, y, z, b + .2, n, (True, False)))]
    t = np.linspace(0, 2 * np.pi, n + 1)
    a, b = (np.c_[np.full(n + 1, -221.4), y + r * np.cos(t), z + r * np.sin(t)] for r in (a, b))
    T = [q for i in range(n) for q in ([a[i], a[i + 1], b[i + 1]], [a[i], b[i + 1], b[i]])]
    o.append(("Body", "aluminium", pack(T, [[[-1, 0, 0]] * 3] * len(T))))
    if lod < 2:
        o.append(("Body", "onyx", flip(ribbon("side", sample(rounded(-177.4, -157.8, 64.8, 78.6, 3.0, 6), (57, 29)[lod]), .45, .16, .5))))  # filler on the right side only
        for q in ([(80.6, 1), (78.2, 20), (73.6, 37)], [(78.8, 24), (75.4, 40), (69.4, 54), (62.8, 65)]):
            o.append(("Body", "onyx", flip(ribbon("top", sample(q, 6), 1.2, 1.1))))  # wipers
        o.append(("Boot", "onyx", flip(ribbon("top", sample([(-171.4, 29), (-155, 36), (-138, 42.6), (-128, 45.4)], 6), 1.3, 1.2))))
    return o
