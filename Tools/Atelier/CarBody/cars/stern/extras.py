"""Separate small parts of the Stern. Returns (part, slot, soup) on the y<0 half; whole() holds what crosses the centre, wheel() one complete wheel."""
import numpy as np
import car
import detail
from draw import *
from soup import blob, faces, pack, un
from detail import cap, clip, depth, ribbon, solid

CHROME, TRIM, MESH, LIGHT = "aluminium", "Bay121820", "Bay131920", "BayECF6FF"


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


def plate(x, z, d):
    """Number plate 07-77. d is +1 at the nose and -1 at the tail; text reads from outside."""
    dark, light = [box((min(x, x - d * 3), -23.5, z - 5.8), (max(x, x - d * 3), 23.5, z + 5.8))], [box((min(x, x + d * .5), -22.9, z - 5.3), (max(x, x + d * .5), 22.9, z + 5.3))]
    face = x + d * .62

    def stroke(*q):
        p = np.array([(face, d * a, z + b * .85) for a, b in q])
        dark.append(pack([[p[0], p[1], p[2]], [p[0], p[2], p[3]]], [[[d, 0, 0]] * 3] * 2))

    def bar(l, b, r, t):
        stroke((l, b), (r, b), (r, t), (l, t))

    for c in (-16, -8, 8, 16):
        bar(c - 2.8, 3.2, c + 2.8, 4.6)
        if c == -16:
            bar(c - 2.8, -4.6, c + 2.8, -3.2)
            for e in (c - 2.1, c + 2.1):
                bar(e - .7, -3.2, e + .7, 3.2)
        else:
            stroke((c + 1.2, 3.2), (c + 2.8, 3.2), (c - .7, -4.6), (c - 2.3, -4.6))
    bar(-2.2, -.7, 2.2, .7)
    return np.vstack(dark), np.vstack(light)


def stepped(q, step):
    """Points of a drawn line about step apart, so a bar on it follows the skin."""
    q = np.asarray(q, float)
    t = np.r_[0, np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]
    u = np.linspace(0, t[-1], max(2, int(t[-1] / step) + 1))
    return np.stack([np.interp(u, t, q[:, 0]), np.interp(u, t, q[:, 1])], 1)


def door_skin(lod):
    """Depth of the finished door at any (x, z). Along a shut line the dark frame rises to the paint, so the sheet of the pane is too low there."""
    z = np.load(f"car/shell{lod}.npz")
    p, f = z["p"].astype(float), z["f"][np.isin(z["part"], (1, 2))]
    t = p[f] * [1, -1, 1]
    t = t[(t[:, :, 2].max(1) > 94)]
    a, u, v = t[:, 0][:, [0, 2]], (t[:, 1] - t[:, 0])[:, [0, 2]], (t[:, 2] - t[:, 0])[:, [0, 2]]
    d = u[:, 0] * v[:, 1] - u[:, 1] * v[:, 0]
    ok = abs(d) > 1e-4
    t, a, u, v, d = t[ok], a[ok], u[ok], v[ok], d[ok]

    def at(q):
        w = q - a
        i, j = (w[:, 0] * v[:, 1] - w[:, 1] * v[:, 0]) / d, (u[:, 0] * w[:, 1] - u[:, 1] * w[:, 0]) / d
        k = np.argmax(np.minimum(np.minimum(i, j), 1 - i - j))
        return float(t[k, 0, 1] + i[k] * (t[k, 1, 1] - t[k, 0, 1]) + j[k] * (t[k, 2, 1] - t[k, 0, 1]))
    return at


def frame(seat, q, way):
    """Bright strip just inside a line (x, z) of the windows, seated on the door at each of its four edges. way is the side of the line it lies on."""
    e = np.diff(q, axis=0)
    e /= np.linalg.norm(e, axis=1, keepdims=True)
    n = np.stack([-e[:, 1], e[:, 0]], 1) * way
    a, b = np.vstack([n[:1], n]), np.vstack([n, n[-1:]])
    m = (a + b) / (1 + (a * b).sum(1))[:, None]  # mitre
    along = np.r_[0, np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]
    near = np.exp(-((along[:, None] - along) / 5) ** 2)
    rails = []
    for s, h in ((.14, -.7), (.3, .55), (1.4, .55), (1.75, -.7)):
        w = q + m * s
        y = np.array([seat(x) for x in w])
        fair = near @ y / near.sum(1)  # the bends of the door's triangles would show as facets
        rails.append(np.stack([w[:, 0], np.maximum(fair, y - .2) + h, w[:, 1]], 1))
    T, N = [], []
    flat = np.array([0, 1., 0])  # one tone along the whole strip, also round the corner
    edge = np.stack([-m[:, 0], np.full(len(m), 1.2), -m[:, 1]], 1)
    shade = [(edge, edge), (flat + 0 * edge, flat + 0 * edge), (flat + 0 * edge, flat + 0 * edge)]
    for k in range(3):
        for i in range(len(q) - 1):
            c = [rails[k][i], rails[k][i + 1], rails[k + 1][i + 1], rails[k + 1][i]]
            g = [shade[k][0][i], shade[k][0][i + 1], shade[k][1][i + 1], shade[k][1][i]]
            T += [[c[0], c[1], c[2]], [c[0], c[2], c[3]]]
            N += [[g[0], g[1], g[2]], [g[0], g[2], g[3]]]
    for i, j in ((0, 1), (-1, -2)):
        c = [r[i] for r in rails]
        g = np.array([q[i][0] - q[j][0], 0, q[i][1] - q[j][1]])
        T += [[c[0], c[1], c[2]], [c[0], c[2], c[3]]]
        N += [[g / np.linalg.norm(g)] * 3] * 2
    return pack(T, N)


def extras(lod):
    o = []
    nu, nv = ((16, 8), (10, 6), (6, 4))[lod]
    step = (9, 14, 26)[lod]
    bar = lambda part, slot, sheet, q, w, h, s=1.: o.append((part, slot, ribbon(sheet, stepped(q, step * s), w, h)))
    far = (1, .45, .2)[lod]
    root = lambda q: abs(q[:, 1]) - 90
    for cut, slot in ((lambda q: np.minimum(root(q), q[:, 2] - 103.6), "paint"), (lambda q: np.minimum(root(q), 103.6 - q[:, 2]), TRIM)):
        m = solid("mirror", int(420 * far), trim=lambda p, f: clip(p, f, cut))
        o.append(("Front", slot, np.vstack([m, cap(m, root)])))
    arm = [np.array([(x0, y, z0), (x1, y, z0), (x1 - 1, y, z1), (x0 + 1, y, z1)], float) for x0, x1, y, z0, z1 in ((66, 77, -82, 96.4, 99.2), (64.5, 75.5, -88, 97.2, 100.2), (63, 74, -93, 98.6, 102))]
    for p, q in zip(arm, arm[1:]):
        mid = (p.mean(0) + q.mean(0)) / 2
        for i in range(4):
            n = (i + 1) % 4
            o.append(("Front", TRIM, faces([[p[i], p[n], q[n]], [p[i], q[n], q[i]]], mid)))
    glass = [np.array(q, float) for q in ((60.0, -92, 101.4), (56.6, -99.6, 102), (56.4, -100, 106.4), (58.0, -96, 109.4), (60.0, -92, 109.8))]
    o.append(("Front", "Bay8B98A6", faces([[glass[0], glass[i], glass[i + 1]] for i in (1, 2, 3)], np.array([70, -96, 105.]))))
    # bright frame round the side windows, on the doors. At the rear corner it turns from the roof line into the belt in one piece
    up, belt = car.UP[::-1], car.BELT
    cut = lambda q, lo, hi: np.vstack([[car.at(q, lo)], q[(q[:, 0] > lo) & (q[:, 0] < hi)], [car.at(q, hi)]])
    gap = (3, 5, 8)[lod]
    seat = door_skin(lod)
    o.append(("Front", CHROME, frame(seat, stepped(cut(up, -18.3, 89), gap), -1)))
    o.append(("Front", CHROME, frame(seat, stepped(cut(belt, -12.6, 89), gap * 3), 1)))
    corner = car.UP[-1]
    clear = lambda q: q[np.linalg.norm(q - corner, axis=1) > 4.6]  # room for the mitre
    over, under = clear(stepped(cut(up, corner[0], -19.4), gap)), clear(stepped(cut(belt, corner[0], -13.6), gap * 3))
    o.append(("Rear", CHROME, frame(seat, np.vstack([over[::-1], corner[None], under]), 1)))
    for part, lo, hi in (("Front", 96.6, -12.6), ("Rear", -14.2, -92.6)):
        bar(part, CHROME, "side", [(x, np.interp(x, [-94.5, -13.5, 98], [29, 27.2, 25.6]) + 2.6) for x in np.linspace(lo, hi, 12)], 1.7, .6, 2)
    bar("Body", CHROME, "side", spline(A((-186, 38), (-208, 40.2), (-232, 43.4))), 1.6, .7)
    for part, x in (("Front", 6), ("Rear", -103.5)):
        y = depth("side", x, 87)
        o += [(part, CHROME, blob((x, y - .1, 86.8), (11.4, .7, 1.9), (5, 3), nu, nv)), (part, "paint", blob((x, y + .1, 87), (10.9, .95, 1.45), (5, 3), nu, nv))]
    y = depth("side", 116, 82)
    o += [("Body", "onyx", blob((116, y - .1, 82.2), (10.5, .6, 1.5), (4, 3), nu, nv)), ("Body", CHROME, blob((116, y + .2, 82.9), (10.4, .7, .5), (4, 3), nu, nv))]
    # front: bars of the grille, hooks round the inlets, lamps
    edge = lambda z: np.interp(z, [41, 43.6, 68.2, 69.8, 73.2, 74.9], [28, 32.4, 48.4, 48.4, 43.4, 30])
    seen = detail.depth
    detail.depth = lambda sheet, a, b: float(car.NOSE(a) - .27 * max(b - 60, 0) - 4.5)  # the drawn back wall: near its border the sheet would give the frame
    for z in (46.8, 52.6, 58.4, 64.2, 69.8):
        w = edge(z) + .6
        bar("Body", CHROME, "front", [(a, z + .0004 * a * a) for a in np.linspace(1e-6, w, 9)], 1.3, 3.4)
    bar("Body", CHROME, "front", [(.35, z) for z in np.linspace(41.4, 74.5, 6)], 1.2, 3.7)
    if lod < 2:
        for z in (43.8, 49.7, 55.5, 61.3, 67, 72.4):
            bar("Body", "Bay3A3F47", "front", [(a, z + .0004 * a * a) for a in np.linspace(1e-6, edge(z) - .8, 9)], .7, 1.6)
        for a in np.arange(5, 47, 5.2 * (1 + lod)):
            lo, hi = np.interp(a, [28, 32.4, 48.4], [41.4, 44, 68]), np.interp(a, [30, 43.4, 48.4], [74.4, 73, 70])
            bar("Body", "Bay2A2E35", "front", [(a, z) for z in np.linspace(lo, hi, 5)], .7, 1.4)
    detail.depth = seen
    bar("Body", CHROME, "front", [(a, 22.4 + .0004 * a * a) for a in np.linspace(1e-6, 47.6, 9)], 1.3, 3.6)
    if lod < 2:
        for z in (26, 29.6):
            bar("Body", TRIM, "front", [(a, z) for a in np.linspace(1e-6, np.interp(z, [24, 30], [49, 43]), 7)], 1.2, 1.6)
    hook = spline(A((247.4, 47), (244, 47.8), (240.6, 46.8), (236.6, 41), (232.6, 34.4), (229.8, 29.4), (230.4, 27.4), (234, 27), (239.4, 27)))
    o.append(("Body", CHROME, ribbon("side", stepped(hook, (2, 4, 9)[lod]), 1.9, .8)))
    if lod < 2:
        for z, a, b in ((33, 233.6, 239.8), (37, 236, 241.6), (41, 238.6, 243.2)):
            o.append(("Body", TRIM, ribbon("side", [(a, z), (b, z)], 1.1, 1.2)))
    o.append(("Body", LIGHT, ribbon("side", stepped(car.LTOP[(car.LTOP[:, 0] < 238) & (car.LTOP[:, 0] > 209)] - [0, 2.3], (4, 7, 14)[lod]), 1.0, .5)))
    for x, z in ((234.2, 69.4), (222.6, 71.2)):
        for q in (((-3.2, -1.6), (1.6, -1.6)), ((1.4, -1.7), (3.2, 1.9))):
            o.append(("Body", LIGHT, ribbon("side", [(x + a, z + b) for a, b in q], 1.2, .8)))
    # rear: lamp elements, bright strips, pipes
    for y, z in ((54, 87), (64, 85.8), (73, 85.2)):
        for q in (((-3, 2), (1.6, 2)), ((1.4, 2.1), (2.8, -1.9))):
            o.append(("Boot" if y < 60 else "Body", "BayFF5A4A", ribbon("rear", [(y + a, z + b) for a, b in q], 1.2, .5)))
    bar("Boot", CHROME, "rear", [(a, 93.7) for a in np.linspace(1e-6, 62.4, 9)], 1.7, .7)
    bar("Body", CHROME, "rear", [(a, 93.7) for a in np.linspace(65.2, 72.4, 4)], 1.7, .7)
    bar("Body", CHROME, "rear", [(a, 37.2) for a in np.linspace(1e-6, 43.6, 6)], 1.5, .8)
    s = blob((-112, 0, depth("top", -112, 2) + .8), (8, 1.6, 4), (2.5, 2.), nu, nv)
    o.append(("Body", "paint", s[(s[:, :, 1] <= 1e-6).all(1)]))
    if lod == 0:  # wipers at rest
        o.append(("Body", "onyx", ribbon("top", [(108.6, 8), (107, 28), (103.6, 46)], 1.2, 1.2)))
    return o


def whole(lod):
    front, rear = plate(260.6, 34.2, 1), plate(-(depth("rear", 5, 79) + 3.2), 79.2, -1)
    return [("Body", MESH, front[0]), ("Body", "BayD8DFE4", front[1]), ("Boot", MESH, rear[0]), ("Boot", "BayD8DFE4", rear[1])]


def lathe(profile, n):
    """Turned skin round the y axis. profile holds (radius, y) in the order that faces it outwards."""
    p = np.asarray(profile, float)
    a = np.linspace(0, 2 * np.pi, n + 1)
    c, s = np.cos(a), np.sin(a)
    out = []
    for (r0, y0), (r1, y1) in zip(p[:-1], p[1:]):
        nr, ny = y1 - y0, r0 - r1
        l = np.hypot(nr, ny)
        nr, ny = nr / l, ny / l
        P = lambda r, y, k: np.array([r * c[k], y, r * s[k]])
        M = lambda k: np.array([nr * c[k], ny, nr * s[k]])
        for k in range(n):
            q, m = [P(r0, y0, k), P(r0, y0, k + 1), P(r1, y1, k + 1), P(r1, y1, k)], [M(k), M(k + 1), M(k + 1), M(k)]
            for t in ((0, 1, 2), (0, 2, 3)):
                v, w = np.array([q[i] for i in t]), np.array([m[i] for i in t])
                g = np.cross(v[2] - v[0], v[1] - v[0])
                if np.linalg.norm(g) < 1e-6:
                    continue
                if g @ w.sum(0) < 0:
                    v, w = v[::-1], w[::-1]
                out.append(np.c_[v, w, np.full((3, 2), -1.)])
    return np.array(out)


def wheel(side, lod):
    """19-inch wheel with ten crossed spoke pairs, turned towards side. Origin at the hub."""
    n = (48, 32, 18)[lod]
    out = {"rubber": lathe([(25.4, -10.6), (26.8, -11.9), (30.8, -12.3), (34, -11.8), (35.2, -10.2), (35.6, -8), (35.6, 8), (35.2, 10.2), (34, 11.8), (30.8, 12.3), (26.8, 11.9), (25.4, 10.6)], n)}
    rim = [lathe([(26.5, 11), (26.5, 12.5), (25, 12.3), (23.8, 10.6), (23.2, 7)], n)]
    dark = [lathe([(23.6, 9), (23.6, -11)], n), lathe([(23.6, -11), (25.8, -10.6)], n)]
    spokes = []
    for k in range(10):
        for d in (-1, 1):
            a0, a1 = np.radians(36 * k + d * 4), np.radians(36 * k + d * 16.5)
            R = []
            for r, a, w, y, h in ((4.5, a0, 1.15, 9.0, 4), (14, a0 + (a1 - a0) * .55, .85, 9.6, 3.4), (24.2, a1, 1.0, 10.6, 3)):
                c = np.array([r * np.cos(a), 0, r * np.sin(a)])
                t = np.array([-np.sin(a), 0, np.cos(a)])
                R.append([c - t * w + [0, y - h, 0], c - t * w * .8 + [0, y, 0], c + t * w * .8 + [0, y, 0], c + t * w + [0, y - h, 0]])
            R = np.array(R)[[0, 2]] if lod == 2 else np.array(R)
            for A_, B_ in zip(R[:-1], R[1:]):
                mid = (A_.mean(0) + B_.mean(0)) / 2 - [0, 1, 0]
                for i in range(3):
                    spokes.append(faces([[A_[i], A_[i + 1], B_[i + 1]], [A_[i], B_[i + 1], B_[i]]], mid))
    rim += spokes + [lathe([(6.2, 5), (6.2, 9.2), (5.2, 10), (0, 10.2)], (20, 14, 8)[lod])]
    out["rim"] = np.vstack(rim)
    out["Bay292D35"] = np.vstack(dark)
    out["Bay414D59"] = lathe([(17.2, 1), (17.2, 3), (7, 3)], n)
    out["Bay30333A"] = np.vstack([lathe([(23.6, -2), (0, -2)], n), lathe([(3.4, 10.25), (0, 10.4)], (20, 14, 8)[lod])])
    if side < 0:
        for k, t in out.items():
            t = t[:, ::-1].copy()
            t[:, :, [1, 4]] *= -1
            out[k] = t
    return out


A = car.A
