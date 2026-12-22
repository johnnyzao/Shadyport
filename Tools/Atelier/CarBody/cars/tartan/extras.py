"""Separate small parts of the hatchback. extras() gives (part, slot, soup) on the y<0 half; whole() holds what crosses the centre or has one side only."""
import numpy as np
from draw import *
from soup import blob, flip, pack
from detail import depth, ribbon

RED, SILVER = "BayB7252C", "Bay9EAAB6"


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


def disc(x, z, r, n, way, thick, lean):
    """Plain round plate where the real car carries a badge. Its face passes x at height z and leans back by lean degrees."""
    o = pipe(-way * thick, 0, 0, 0, r, n, (False, True))
    c, d = np.cos(np.radians(lean)), way * np.sin(np.radians(lean))
    for k in (0, 3):
        o[..., k], o[..., k + 2] = o[..., k] * c - o[..., k + 2] * d, o[..., k] * d + o[..., k + 2] * c
    o[..., 0] += x
    o[..., 2] += z
    return o


def rounded(x0, x1, z0, z1, r, n=4):
    q = []
    for cx, cz, a in ((x1 - r, z1 - r, 0), (x0 + r, z1 - r, 90), (x0 + r, z0 + r, 180), (x1 - r, z0 + r, 270)):
        t = np.radians(np.linspace(a, a + 90, n))
        q += list(np.stack([cx + r * np.cos(t), cz + r * np.sin(t)], 1))
    return np.array(q + q[:1])


def sample(q, n=11):
    """The same line with more points, so that a joint follows the skin."""
    q = np.array(q, float)
    t = np.r_[0, np.cumsum(np.hypot(*np.diff(q, axis=0).T))]
    return np.stack([np.interp(np.linspace(0, t[-1], n), t, q[:, k]) for k in (0, 1)], 1)


SHUT = .24  # the shut lines of the doors: the gap that assemble.py leaves between two panels
BUMPER = [(-166.8, 76.9), (-160.7, 67.6), (-154.6, 57.9)]  # corner of the tail lamp to past the edge of the wheel arch


def joint(shell, side, q, rise=.04, sink=.3):
    """Dark line as wide as a shut line, laid on the finished skin of one side. It bends at every edge it crosses, so it
    never leaves the paint, and it stops where the skin stops. q is (x, z)."""
    q = np.array(q, float)
    closed = np.allclose(q[0], q[-1])
    d = np.diff(q, axis=0)
    d /= np.linalg.norm(d, axis=1)[:, None]
    before, after = np.vstack([d[-1:] if closed else d[:1], d]), np.vstack([d, d[:1] if closed else d[-1:]])
    m = before + after
    m = np.stack([-m[:, 1], m[:, 0]], 1) / (1 + (before * after).sum(1))[:, None] * SHUT / 2  # mitred corners
    t = shell[:, :, :3]
    lo, hi = q.min(0) - 1, q.max(0) + 1
    f = t[:, :, [0, 2]]
    t = t[(t[:, :, 1] * side > 0).all(1) & (f.max(1) > lo).all(1) & (f.min(1) < hi).all(1)]
    f = t[:, :, [0, 2]]
    cross = lambda a, b: a[..., 0] * b[..., 1] - a[..., 1] * b[..., 0]
    size = cross(f[:, 1] - f[:, 0], f[:, 2] - f[:, 0])
    t, f, size = t[abs(size) > 1e-4], f[abs(size) > 1e-4], size[abs(size) > 1e-4]

    def skin(p):
        w = np.stack([cross(f[:, (k + 1) % 3] - p, f[:, (k + 2) % 3] - p) / size for k in range(3)], 1)
        on = np.flatnonzero((w > -1e-4).all(1))
        return max(abs((w[on] * t[on, :, 1]).sum(1))) if len(on) else None
    a, e = f.reshape(-1, 2), (f[:, [1, 2, 0]] - f).reshape(-1, 2)
    T, N = [], []
    for i in range(len(q) - 1):
        cuts = [0., 1.]
        for k in (-1, 0, 1):
            p, g = q[i] + k * m[i], q[i + 1] + k * m[i + 1] - q[i] - k * m[i]
            with np.errstate(all="ignore"):
                u, v = cross(a - p, e) / cross(g, e), cross(a - p, g) / cross(g, e)
            cuts += list(u[(u > 0) & (u < 1) & (v >= 0) & (v <= 1)])
        cuts = np.unique(np.round(cuts, 5))
        cuts = cuts[np.r_[True, np.diff(cuts) * np.linalg.norm(q[i + 1] - q[i]) > .03]]
        cuts[-1] = 1
        rows = []
        for u in cuts:
            rail = []
            for k in (-1, 1):
                p = (q[i] + k * m[i]) * (1 - u) + (q[i + 1] + k * m[i + 1]) * u
                y = skin(p)
                rail.append(None if y is None else np.array([p[0], y, p[1]]))
            rows.append(None if rail[0] is None or rail[1] is None else rail)
        for r0, r1 in zip(rows, rows[1:]):
            if r0 is None or r1 is None:
                continue
            n = np.cross(r1[0] - r0[0], r0[1] - r0[0])
            n *= np.sign(n[1]) / np.linalg.norm(n)
            top, root = [[x + n * h for x in (r0[0], r1[0], r1[1], r0[1])] for h in (rise, -sink)]
            out = (r0[1] - r0[0]) / np.linalg.norm(r0[1] - r0[0])
            for c, way in ((top, n), ([root[0], root[1], top[1], top[0]], n - out), ([root[3], root[2], top[2], top[3]], n + out)):
                T += [[c[0], c[1], c[2]], [c[0], c[2], c[3]]]
                N += [[way] * 3] * 2
    o = pack(T, N)
    return o if side < 0 else flip(o)


def joints(shell):
    """Bumper to wing on both sides, and the filler flap on the right side only."""
    return [joint(shell, -1, BUMPER), joint(shell, 1, BUMPER), joint(shell, 1, rounded(-153, -131.5, 81.5, 93, 4.2))]


def extras(lod):
    nu, nv = ((20, 10), (12, 6), (8, 4))[lod]
    o = []
    # mirror on the front door: painted shell, dark foot and glass
    o.append(("Front", "paint", blob((59.6, 94.0, 99.4), (8.3, 7.4, 5.9), (2.6, 2.5), nu, nv, .18)))
    o.append(("Front", "Bay121820", blob((60.2, 91.6, 94.2), (6.6, 6.6, 2.3), (2.6, 2.4), nu, max(4, nv // 2), .18)))
    o.append(("Front", "Bay121820", blob((63.4, 84.0, 93.4), (4.6, 5.4, 2.6), (3, 2.6), max(8, nu // 2), 4)))
    o.append(("Front", "Bay9EAAB6", blob((52.6, 94.6, 99.2), (.9, 6.2, 4.7), (8, 2.6), nu, max(4, nv // 2), .18)))
    for part, x, z in (("Front", -11, 85.2), ("Rear", -105.4, 86.8)):
        y = depth("side", x, z)
        o.append((part, "paint", blob((x, y + .9, z), (9.6, 1.5, 1.6), (4, 2.4), nu, max(4, nv // 2))))
        if not lod:
            o.append((part, "onyx", blob((x + .5, y + .15, z - 1.9), (6.5, .5, 1.1), (3, 3), 12, 4)))
    # light guides of the lamp, red and bright line of the grille
    outer = spline([(79.6, 72.6), (79.4, 66), (77.6, 62.4), (71, 60.9), (65.6, 61.2), (64, 64), (64.3, 69)])
    inner = spline([(60.4, 69.4), (59.8, 63.8), (57.6, 60.9), (52, 60.2), (47.6, 61), (47.4, 63.6)])
    for q in (outer, inner):
        o.append(("Body", "BayECF6FF", ribbon("front", q[np.linspace(0, len(q) - 1, (13, 7, 5)[lod]).astype(int)], 1.0, .25, .3)))
    o.append(("Body", RED, ribbon("front", [(1e-6, 62.3), (20, 62.3), (36, 62.3), (43.4, 62.3)], 1.3, 3.4)))
    o.append(("Body", "aluminium", ribbon("front", [(1e-6, 60.6), (20, 60.6), (36, 60.6), (42.6, 60.6)], .9, 3.2)))
    for part, z, a, b in (("Boot", 84.3, 44, 58.2), ("Boot", 89, 41, 58.6), ("Body", 83, 62.4, 76), ("Body", 88.4, 62.6, 74.4)):  # dark bands of the tail lamp
        o.append((part, "Bay3C0A10", ribbon("rear", np.c_[np.linspace(a, b, 5), z + .05 * (np.linspace(a, b, 5) - 60)], 1.5, .12, .4)))
    o.append(("Body", RED, ribbon("side", [(100.5, 72.8), (93, 73.1), (86.4, 73.4)], 1.7, .3)))
    # exhausts
    n = (20, 12, 8)[lod]
    for y in (53.2,):
        o += [("Body", "aluminium", pipe(-196, -209.5, y, 25.9, 5.0, n)), ("Body", "onyx", pipe(-209.5, -200, y, 25.9, 4.4, n, (False, False), -1)),
              ("Body", "onyx", pipe(-201, -200.5, y, 25.9, 4.6, n, (True, False)))]
        ring = pipe(-209.5, -209.6, y, 25.9, 4.7, n)
        o.append(("Body", "aluminium", np.vstack([ring, pipe(-209.6, -209.7, y, 25.9, 4.95, n)])))
    if lod < 2:
        o.append(("Body", "onyx", ribbon("side", sample([(165.4, 64.2), (156, 64.2), (147.6, 63.2)]), .5, .2, .7)))
        for z in (31.5, 35.2, 38.9):  # ribs of the lower mouth
            o.append(("Body", "Bay121820", ribbon("front", [(1e-6, z), (22, z), (40, z), (46 + (z - 31.5) * .7, z)], .8, 1.4)))
        for z in (64.6, 66.2):
            o.append(("Body", "Bay121820", ribbon("front", [(1e-6, z), (22, z), (43.6, z)], .6, 1.3)))
        for z in (32.5, 37.5):  # fog lamps
            o.append(("Body", "Bay9EAAB6", blob((depth("front", 78, z) + .6, 78, z), (.9, 3.2, 1.7), (3, 3), 12, 4)))
        for y in (14, 28, 41):  # fins of the diffuser
            o.append(("Body", "Bay131920", ribbon("rear", [(y, 34.5), (y, 28), (y, 22)], 1.2, 2.6)))
    return o


def whole(lod):
    n = (28, 16, 10)[lod]
    nose, tail = 206.6, -205.9  # the discs lean with the skin, bumper to bonnet in front
    o = [("Body", "paint", disc(nose, 63.4, 7.9, n, 1, .5, 21)), ("Body", "aluminium", disc(nose - .15, 63.4, 8.3, n, 1, 5, 21)),
         ("Boot", "paint", disc(tail, 86.5, 6.3, n, -1, .5, 12)), ("Boot", "aluminium", disc(tail + .15, 86.5, 6.6, n, -1, 2.2, 12))]
    # blank number plates
    front, rear = depth("front", 12, 47.6), depth("rear", 12, 48)
    for x, z, d in ((front, 47.8, 1), (-rear, 48.4, -1)):
        lo, hi = sorted((x - d * 5, x + d * .7))
        o.append(("Body", "Bay131920", box((lo, -26.4, z - 5.9), (hi, 26.4, z + 5.9))))
        lo, hi = sorted((x + d * .6, x + d * .85))
        o.append(("Body", "BayD8DFE4", box((lo, -25.8, z - 5.4), (hi, 25.8, z + 5.4))))
    fin = [(-126.5, .5, 1.2), (-130, 1.1, 2.6), (-133.6, 1.2, 4.8), (-136.2, .8, 6.4), (-137.4, .4, 6.6)]
    T, N = [], []
    for (x0, w0, h0), (x1, w1, h1) in zip(fin, fin[1:]):
        b0, b1 = depth("top", x0, 1) - .8, depth("top", x1, 1) - .8
        for s in (-1, 1):
            q = [(x0, s * w0, b0), (x1, s * w1, b1), (x1, s * w1 * .3, b1 + h1), (x0, s * w0 * .3, b0 + h0)]
            T += [[q[0], q[1], q[2]], [q[0], q[2], q[3]]]
            N += [[(0, s, .2)] * 3] * 2
        q = [(x0, -w0 * .3, b0 + h0), (x0, w0 * .3, b0 + h0), (x1, w1 * .3, b1 + h1), (x1, -w1 * .3, b1 + h1)]
        T += [[q[0], q[1], q[2]], [q[0], q[2], q[3]]]
        N += [[(.6, 0, 1)] * 3] * 2
    q = [(x1, -w1, b1), (x1, w1, b1), (x1, w1 * .3, b1 + h1), (x1, -w1 * .3, b1 + h1)]
    T += [[q[0], q[1], q[2]], [q[0], q[2], q[3]]]
    N += [[(-1, 0, 0)] * 3] * 2
    o.append(("Body", "Bay121820", pack(T, N)))
    if lod < 2:
        for a in (((102.6, 4), (101.2, 24), (97.6, 44)),):
            o.append(("Body", "onyx", ribbon("top", a, 1.3, 1.2)))
        o.append(("Body", "onyx", flip(ribbon("top", ((103.0, 12), (101.8, 28), (99.4, 42), (96.6, 53)), 1.3, 1.2))))
        o.append(("Boot", "onyx", flip(ribbon("rear", ((1, 103.4), (16, 104), (33, 104.4)), 1.5, 1.3))))
    return o
