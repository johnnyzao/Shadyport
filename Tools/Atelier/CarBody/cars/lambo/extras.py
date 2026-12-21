"""Separate small parts of the Lamborghini. Returns (part, slot, soup) on the y<0 half; whole() holds what crosses the centre."""
import numpy as np
from draw import *
from soup import blob, pack
from detail import above, cap, clip, depth, ribbon, skirt, solid


def slab(front, back, top, bottom):
    """Closed plate between two plan curves given as (x, y). Heights may be one number or one per point."""
    f, b = np.asarray(front, float), np.asarray(back, float)
    up, dn = np.broadcast_to(top, len(f)), np.broadcast_to(bottom, len(f))
    R = [np.c_[b, up], np.c_[f, up], np.c_[f, dn], np.c_[b, dn]]
    T, N = [], []
    for i in range(len(f) - 1):
        for k in range(3):
            q = [R[k][i], R[k][i + 1], R[k + 1][i + 1], R[k + 1][i]]
            n = np.cross(q[1] - q[0], q[3] - q[0])
            n *= np.sign(n @ (sum(q) / 4 - sum(r[i] + r[i + 1] for r in R) / 8)) or 1
            T += [[q[0], q[1], q[2]], [q[0], q[2], q[3]]]
            N += [[n] * 3] * 2
    return pack(T, N)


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
    dark, light = [box((min(x, x - d * 7), -23.5, z - 7), (max(x, x - d * 7), 23.5, z + 7))], [box((min(x, x + d * .5), -22.9, z - 6.4), (max(x, x + d * .5), 22.9, z + 6.4))]
    face = x + d * .62

    def stroke(*q):
        p = np.array([(face, d * a, z + b) for a, b in q])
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


def deck(q):
    """Height over the engine cover, where the feet of the wing are cut. Between the feet nothing belongs to the wing."""
    low = np.interp(q[:, 0], [-235, -205, -188], [91.0, 91.4, 93.4]) + 1.2
    return q[:, 2] - np.where(abs(q[:, 1]) < 50, 97, np.where(abs(q[:, 1]) < 62, low, 0))


MIDDLE = 7.5
# section of the wing at the middle, nose first, upper side then lower side: x, z
BLADE = np.array([(-213.4, 107.8), (-214.1, 108.3), (-215.6, 108.05), (-217.5, 107.6), (-219.3, 107.4), (-221.6, 107.5), (-224.8, 108.05), (-227.3, 108.75), (-229.9, 109.55),
                  (-232.6, 110.4), (-234.2, 110.75), (-234.9, 110.4), (-234.6, 109.6), (-232.9, 108.85), (-230, 107.7), (-227.2, 106.55), (-224.7, 105.75), (-222, 105.2), (-220, 105),
                  (-218.4, 105.1), (-216.4, 105.6), (-215, 106.2), (-213.9, 106.9)], float)


def apart(p, f):
    """The scan changes colour in the middle of the wing on random triangles: cut both sides straight there."""
    return clip(p, f, lambda q: np.minimum(abs(q[:, 1]) - MIDDLE, deck(q)))


def tube(rings, smooth=.7):
    """Closed skin through equal rings of points, with soft normals where the skin is soft."""
    R = np.asarray(rings, float)
    n = R.shape[1]
    e = np.roll(R, -1, 1) - R
    along = np.gradient(R, axis=0)
    face = np.cross(e, along)
    face /= np.maximum(np.linalg.norm(face, axis=2, keepdims=True), 1e-9)
    face *= np.sign((face * (R + e / 2 - R.mean(1, keepdims=True))).sum(2).sum()) or 1
    T, N = [], []
    for i in range(len(R) - 1):
        for k in range(n):
            q = [R[i, k], R[i, (k + 1) % n], R[i + 1, (k + 1) % n], R[i + 1, k]]
            m = []
            for a, b in ((i, k), (i, k + 1), (i + 1, k + 1), (i + 1, k)):
                own = face[a, k]
                other = face[a, (b - 1) % n] if b == k else face[a, b % n]
                m.append(own + other if own @ other > smooth else own)
            T += [[q[0], q[1], q[2]], [q[0], q[2], q[3]]]
            N += [[m[0], m[1], m[2]], [m[0], m[2], m[3]]]
    return pack(T, N)


def middle():
    return tube([np.c_[BLADE[:, 0], np.full(len(BLADE), y), BLADE[:, 1]] for y in (-MIDDLE - 2.5, MIDDLE + 2.5)])


def fin():
    """Painted fin from the deck to the nose of the wing. It ends inside the wing, never on it."""
    rings = []
    for x, w, z in ((-187.5, .8, 91), (-189, 1.8, 95), (-191.5, 2.6, 97.6), (-195, 3.4, 100.4), (-200, 4.2, 103.2), (-206, 4.9, 105.6), (-211, 5.4, 106.7), (-215.5, 5.7, 106.9), (-219, 5.8, 106.2)):
        b = min(1.4, w * .6)
        foot_ = 86 - float(above(np.array([[x, w + .7, 86.0]]), "top")[0]) - 1  # a centimetre under the deck: deeper it comes through the lining of the open cover
        half = [(w + .7, foot_), (w, z - b), (w - .3 * b, z - .3 * b), (w - b, z)]
        rings.append([(x, y, h) for y, h in half] + [(x, -y, h) for y, h in half[::-1]])
    last = np.array(rings[-1])
    end = [[last[0], last[i], last[i + 1]] for i in range(1, len(last) - 1)]
    return np.vstack([tube(rings, .8), pack(end, [[[-1, 0, 0]] * 3] * len(end))])


def corner(q):
    """The corner fin was taken off the scan triangle by triangle: straight lines just inside those teeth.
    In order: along the body, round the wheel, below, in front, its low rear end that came out through the chin,
    and whatever lies on the skin itself."""
    x, y, z = q[:, 0], abs(q[:, 1]), q[:, 2]
    return np.minimum.reduce([y - np.interp(x, [150, 165, 178, 189], [90.4, 87.2, 83.4, 79.2]) - .9, np.hypot(x - 114, z - 35) - 40.4,
                              z - 18, 188 - x, .5 * (x - 160) + z - 18.4, np.nan_to_num(above(q, "side"), nan=9) - .4])


def foot(q):
    """The mirror arm, cut just above the door."""
    return abs(q[:, 1]) + 1.2 * (q[:, 2] - 73) - 98.2


def extras(lod):
    o = []
    far = (1, .45, .2)[lod]
    count = lambda n: int(n * far)
    nu, nv = ((16, 8), (10, 6), (6, 4))[lod]
    mirror = solid("mirror", count(420), trim=lambda p, f: clip(p, f, foot))
    o.append(("Body", "Bay192138", np.vstack([mirror, skirt(mirror, foot, (0, 6, -5))])))
    # the nose is a torn edge in the scan, with a notch between rim and face: closed whole, not along a cut
    side = solid("fin", count(380), trim=lambda p, f: clip(p, f, corner))
    o.append(("Body", "paint", np.vstack([side, cap(side, lambda q: q[:, 0] < 185.2)])))
    o.append(("Body", "Bay131920", skirt(side, corner, (-1, 2, 0))))
    # blade across the mouth
    y = np.array([76.5, 70, 63, 54, 45, 34, 23])
    front = np.array([188, 200, 205, 209.5, 211.8, 213.4, 214])
    top = np.array([29, 29, 29, 29, 29, 29.4, 30.6])
    o.append(("Body", "Bay121820", slab(np.c_[front, y], np.c_[np.interp(y, [45, 58, 68, 78], [202, 199, 192, 185]), y], top, top - 2)))
    o.append(("Door", "Bay121820", blob((-31, depth("side", -31, 74.4) + .1, 74.4), (10.5, .7, 1.3), (4, 3), nu, nv)))
    if lod < 2:
        for y0, z0, z1 in ((55, 17, 29), (32, 16, 36), (14.5, 18, 34)):
            q = np.c_[np.full(5, y0), np.linspace(z0, z1, 5)]
            o.append(("Body", "Bay131920", ribbon("rear", q, 1.6, 4.5)))
        for k in (.22, .42, .62, .82):  # cowl vent
            a, b = np.array([113.8, 76.8]) + k * np.array([14.6, -20.2]), np.array([124, 73.6]) + k * np.array([9.4, -13])
            o.append(("Body", "Bay121820", ribbon("top", [a + .12 * (b - a), a + .88 * (b - a)], 1.1, .9)))
        for x in np.arange(-166, -98, 13.):  # engine cover slats
            w = np.interp(x, [-168, -140, -92], [13.6, 15.4, 16.6])
            o.append(("Boot", "Bay121820", ribbon("top", [(x, 1e-6), (x - 1.5, w / 2), (x - 4, w)], 5.2, 1.1)))
        for q in ([(-178.4, 1e-6), (-177.4, 9.3), (-168.2, 14.8), (-140, 16.6), (-92, 17.8), (-91, 1e-6)],):
            o.append(("Boot", "Bay121820", ribbon("top", q, 2.2, .5)))
    return o


def whole(lod):
    """Solids that cross the centre line, both halves at once."""
    far = (1, .5, .25)[lod]
    front, rear = plate(224.6, 31.5, 1), plate(-216.4, 63.4, -1)
    wing = solid("wing", int(1500 * far), both=True, trim=apart)
    parts = [("Boot", "Bay141920", np.vstack([wing, skirt(wing, deck, (0, 0, -5)), middle()])), ("Boot", "paint", fin()),
             ("Body", "Bay131920", np.vstack([front[0], rear[0]])), ("Body", "BayD8DFE4", np.vstack([front[1], rear[1]]))]
    x = 211.5
    ring = np.array([(-2.6, -2.9), (-2.6, 2.9), (.6, 2.5), (3.3, 0), (.6, -2.5)])
    for scale, lift, slot in ((1.15, .35, "BayBEA064"), (.86, .5, "Bay181C24")):
        q = ring * scale + [x, 0]
        p = np.array([(a, b, depth("top", a, abs(b)) + lift) for a, b in q])
        n = np.cross(p[2] - p[0], p[1] - p[0])
        n *= np.sign(n[2])
        parts.append(("Body", slot, pack([[p[0], p[i], p[i + 1]] for i in range(1, 4)], [[n] * 3] * 3)))
    return parts
