"""Separate small parts of the coupe. extras() gives (part, slot, soup) on the y<0 half; whole() holds what crosses the centre or has one side only."""
import numpy as np
from draw import *
from soup import blob, faces, flip, pack
from detail import depth, ribbon

SILVER, AMBER, LIGHT, TRIM, MESH = "Bay9EAAB6", "BayD9772B", "BayECF6FF", "Bay121820", "Bay131920"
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
    c = depth(sheet, a, b)
    R = []
    for k, up in ((1, -.5), (1, lift), (.6, lift + dome * .7)):
        q = circle(a, b, r * k, n)[:-1]
        p = np.zeros((n, 3))
        p[:, h], p[:, v] = q.T
        p[:, d] = [sg * (depth(sheet, *x) + up) for x in q]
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
    for i in range(len(R) - 1):
        for k in range(m):
            l, f = (k + 1) % m, face[i, k]
            a = f + (face[i, k - 1] if face[i, k - 1] @ f > lim else 0)
            b = f + (face[i, l] if face[i, l] @ f > lim else 0)
            T += [[R[i, k], R[i, l], R[i + 1, l]], [R[i, k], R[i + 1, l], R[i + 1, k]]]
            N += [[a, b, b], [a, b, a]]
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


PLANE = np.array([(-190.2, 112.2), (-192.4, 113.5), (-196, 113.9), (-201, 113.7), (-206, 114.0), (-210.5, 115.0), (-214.2, 116.3), (-214.6, 115.6), (-211, 113.0), (-207, 110.9), (-203, 110.0), (-198.5, 109.8), (-194, 110.4), (-191, 111.4)])
SLAT = np.array([(-203.6, 113.4), (-204.4, 114.7), (-208, 115.7), (-212, 116.9), (-216.4, 118.6), (-216.7, 118.0), (-213, 115.8), (-208, 113.8)])
PLATE = np.array([(-186.4, 110.8), (-188.6, 114.4), (-193, 115.3), (-201, 116.7), (-210, 118.2), (-217.4, 119.3), (-218.4, 118.4), (-217.6, 114.8), (-214.4, 110.6), (-210.4, 107.8), (-200, 107.5), (-190.6, 107.9), (-187.4, 109)])


def wing(lod):
    at = lambda q, y, k=1.: np.c_[q[:, 0].mean() + (q[:, 0] - q[:, 0].mean()) * k, np.full(len(q), y), q[:, 1].mean() + (q[:, 1] - q[:, 1].mean()) * k]
    plane, slat, plate = (PLANE[::2], SLAT[::2], PLATE[::2]) if lod == 2 else (PLANE, SLAT, PLATE)
    o = [("Boot", "paint", loft([at(plane, 0), at(plane, 69)])), ("Boot", TRIM, loft([at(slat, 0), at(slat, 68.6)])),
         ("Boot", "paint", loft([at(plate, 68.0), at(plate, 71.2), at(plate, 72.4, .93)], (True, True)))]
    n = (16, 10, 6)[lod]
    t = np.linspace(0, 2 * np.pi, n, endpoint=False)
    e = lambda v, p: np.sign(v) * abs(v) ** p
    rings = []
    for z, x0, x1, y0, y1 in ((96.4, -207.9, -186.6, 37.6, 47.9), (100.6, -207.9, -187.2, 38.2, 47.6), (102, -208, -188.5, 39.5, 47.2), (105, -208, -190.2, 40.8, 46.7), (110.6, -208.1, -193, 41.2, 46.2)):
        rings.append(np.c_[(x0 + x1) / 2 + (x1 - x0) / 2 * e(np.cos(t), .6), (y0 + y1) / 2 + (y1 - y0) / 2 * e(np.sin(t), .75), np.full(n, z)])
    rings[0][:, 2] = [depth("top", x, y) - 1. for x, y in rings[0][:, :2]]  # just into the lid, not through its lining
    o.append(("Boot", "paint", loft(rings if lod < 2 else rings[::2], sharp=60)))
    return o


def extras(lod):
    nu, nv = ((20, 10), (12, 6), (8, 4))[lod]
    m = (24, 14, 8)[lod]
    o = wing(lod)
    # mirror on the door: painted shell, dark foot and glass
    o.append(("Front", "paint", blob((47.6, 88.2, 98.6), (7.8, 7.4, 6.0), (2.7, 2.5), nu, nv, .16)))
    o.append(("Front", TRIM, blob((50.6, 79.2, 94.6), (5.4, 6.4, 2.2), (3, 2.6), max(8, nu // 2), 4, .1)))
    o.append(("Front", SILVER, blob((40.6, 88.6, 98.6), (.9, 6.2, 4.9), (8, 2.6), nu, max(4, nv // 2), .16)))
    # flush handle: only its dark hollow. An outline round the flap read as a black box in the game.
    y = depth("side", -36.5, 81.8)
    o.append(("Front", "onyx", blob((-36.5, y - .15, 81.9), (9.4, .5, 1.0), (4, 3), nu, 4)))
    if not lod:
        o.append(("Front", SILVER, blob((-47.4, depth("side", -47.4, 70) + .05, 70), (1.2, .35, 1.2), (2, 2), 12, 4)))
    # repeater on the wing
    o.append(("Body", AMBER, blob((89.8, depth("side", 89.8, 69) + .1, 69), (3.1, .8, 1.8), (4, 3), nu, max(4, nv // 2))))
    # lamps behind the smoked lens: two round units, a light guide in the corner
    for y, z, r in ((46.4, 63.6, 3.5), (61.0, 64.6, 4.2)):
        o.append(("Body", "Bay7C828A", ribbon("front", circle(y, z, r, m), .7, .12, .4)))
        o.append(("Body", LIGHT, dish("front", y, z, r * .58, max(6, m * 2 // 3))))
    corner = spline([(72.2, 70.8), (74.8, 68.8), (75.4, 65.2), (74.4, 62.2), (71.4, 61.0)])
    o.append(("Body", AMBER, ribbon("front", sample(corner, (11, 7, 4)[lod]), 1.4, .2, .3)))
    # bars of the upper grille and fins of the cooler
    for z in ((58.9, 61.6, 64.2) if lod < 2 else (61.6,)):
        o.append(("Body", "Bay2A2E35", ribbon("front", [(1e-6, z), (12, z), (22, z), (30.6, z)], 1.0, 2.6)))
    if lod < 2:
        for z in np.arange(29.6, 45.5, 2.4 * (1 + lod)):
            o.append(("Body", "Bay414D59", ribbon("front", [(1e-6, z), (12, z), (22, z), (30.4, z)], 1.1, 1.2)))
        for z in (32.6, 35.2):
            o.append(("Body", "Bay2A2E35", ribbon("front", [(44, z), (52, z), (60, z), (67.4, z)], .7, 2.6)))
    o.append(("Boot", "ruby", ribbon("rear", [(1e-6, 94), (3.4, 94), (6.8, 94), (10, 94)], 2.6, .35)))
    # inner rings of the round tail lamps
    for part, y, z, r, slot in (("Body", 66.3, 82.2, 5.6, "Bay3C0A10"), ("Body", 47.6, 80.3, 3.9, "Bay3C0A10")):
        o.append((part, slot, ribbon("rear", circle(y, z, r, m), .9, .2, .4)))
    o.append(("Body", AMBER, dish("rear", 47.6, 80.3, 3.3, m)))
    o.append(("Body", "BayFF5A4A", dish("rear", 66.3, 82.2, 4.9, m)))
    if lod < 2:
        for y in (12.5, 25):  # fins under the bumper
            o.append(("Body", MESH, ribbon("rear", [(y, 28), (y, 24), (y, 19.6)], 1.1, 2.4)))
        o.append(("Boot", SILVER, blob((-depth("rear", 30.4, 83) - .05, 30.4, 83), (.35, 1.2, 1.2), (2, 2), 12, 4)) if not lod else ("Boot", SILVER, blob((-depth("rear", 30.4, 83) - .05, 30.4, 83), (.35, 1.2, 1.2), (2, 2), 6, 4)))
    return o


def whole(lod):
    n = (24, 14, 8)[lod]
    o = []
    # blank number plates, 33 by 16.5
    front = depth("front", 12, 48)
    for x, z, d in ((front + .8, 45.6, 1), (-226, 44.6, -1)):
        lo, hi = sorted((x - d * (1.6 if d > 0 else 4), x + d * .5))
        o.append(("Body", MESH, box((lo, -17, z - 8.4), (hi, 17, z + 8.4))))
        lo, hi = sorted((x + d * .4, x + d * .7))
        o.append(("Body", "BayD8DFE4", box((lo, -16.5, z - 7.9), (hi, 16.5, z + 7.9))))
    # twin pipe on the left only, in a dark hollow of the bumper
    o.append(("Body", TRIM, blob((-215.6, 41.8, 27), (2.6, 14, 8.6), (3, 2.4), n, max(4, n // 3))))
    for y in (36.4, 47.2):
        ring = pipe(-222.6, -222.7, y, 26, 4.55, n)
        o += [("Body", "aluminium", pipe(-206, -222.7, y, 26, 4.9, n)), ("Body", "onyx", pipe(-222.7, -212, y, 26, 4.4, n, (False, False), -1)), ("Body", "onyx", pipe(-213, -212.4, y, 26, 4.6, n, (True, False)))]
        t = np.linspace(0, 2 * np.pi, n + 1)
        a, b = (np.c_[np.full(n + 1, -222.7), y + r * np.cos(t), 26 + r * np.sin(t)] for r in (4.9, 4.4))
        T = [q for i in range(n) for q in ([a[i], a[i + 1], b[i + 1]], [a[i], b[i + 1], b[i]])]
        o.append(("Body", "aluminium", pack(T, [[[-1, 0, 0]] * 3] * len(T))))
    if lod < 2:
        o.append(("Body", "onyx", flip(ribbon("side", sample(rounded(-173.4, -154.2, 70, 91, 3.4, 6), (57, 29)[lod]), .45, .24, .5))))  # filler on the right side only
        o.append(("Body", "onyx", flip(ribbon("top", sample([(94.4, 4), (92.6, 22), (89, 38)], 6), 1.2, 1.2))))
        o.append(("Body", "onyx", flip(ribbon("top", sample([(93.6, -22 + 23), (93.4, 10), (92.8, 18)], 4), 1.2, 1.2))))
        o.append(("Body", "onyx", flip(ribbon("top", sample([(-157.2, 1), (-153.6, 20), (-147, 38)], 6), 1.2, 1.1))))
    return o
