"""Separate small parts of the van. extras() gives (part, slot, soup) on the y<0 half; whole() holds what crosses the centre or has one side only."""
import numpy as np
from draw import *
from soup import blob, flip, pack
from detail import depth, ribbon
import car

BLACK, DARK, SILVER = "Bay1A1C1F", "Bay0E0F12", "Bay9EAAB6"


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


def extras(lod):
    nu, nv = ((20, 10), (12, 6), (8, 4))[lod]
    few = (11, 7, 4)[lod]
    o = []
    # mirror on the front door: tall black shell, foot on the black corner, glass behind
    o.append(("Front", BLACK, blob((79, 98.6, 125.4), (6.4, 8.2, 9.6), (3.4, 3.2), nu, nv, .12)))
    o.append(("Front", BLACK, blob((82, 88.4, 115.6), (4.8, 8.6, 2.6), (3, 2.6), max(8, nu // 2), 4)))
    o.append(("Front", SILVER, blob((73.0, 98.9, 125.6), (.8, 6.8, 8.2), (6, 3.2), nu, max(4, nv // 2), .12)))
    for part, x, z in (("Front", 13.6, 102.4), ("Rear", -24.4, 103)):
        y = depth("side", x, z)
        o.append((part, "Bay15181C", blob((x, y + 1.1, z), (11.8, 1.6, 1.7), (4, 2.6), nu, max(4, nv // 2))))
    o.append(("Body", SILVER, blob((112.4, depth("side", 112.4, 80) + .1, 80), (3.2, .7, 1.7), (3, 2.6), 12, 4)))
    # light guides and bright lower lamp of the headlamp
    n = (13, 8, 5)[lod]
    pick = lambda q: q[np.linspace(0, len(q) - 1, n).astype(int)]
    for q in (spline(A2((53.4, 90), (56, 90), (59.4, 90.4), (61, 93), (62.6, 96)), 1), spline(A2((65.4, 90.6), (72, 91.6), (76.6, 92.8), (78.2, 96), (78.6, 100)), 1)):
        o.append(("Body", "BayECF6FF", ribbon("front", pick(q), .9, .5, .4)))
    o.append(("Body", "BayD8DFE4", ribbon("front", sample([(65.6, 87.2), (76, 89.6)], few), 2.0, .95, .4)))
    # tail lamp: pale reversing lamp in the middle
    o.append(("Body", "BayD8DFE4", ribbon("rear", sample([(74.8, 94.6), (74.8, 104.4)], few), 6.2, .4, .4)))
    o.append(("Body", "Bay3C0A10", ribbon("rear", sample([(80.4, 94), (80.4, 105.4)], few), 1.1, .4, .4)))
    # channel in the roof and its raised ribs
    o.append(("Body", BLACK, ribbon("top", sample([(54, 62), (0, 61.2), (-100, 60), (-199, 58)], (13, 9, 6)[lod]), 2.4, .15, .5)))
    for y in (14.6, 29.2, 43.8):
        o.append(("Body", "paint", ribbon("top", sample([(22, y), (16, y), (-90, y), (-186, y), (-192, y)], (9, 6, 4)[lod]), 7.4, 1.0, .3)))
    if lod < 2:
        o.append(("Body", "onyx", ribbon("front", sample(car.FOLD[car.FOLD[:, 0] > -1][:-1] + [1e-6, 0], 13), .45, .12, .6)))
        for z in (65.2, 67, 68.8):
            o.append(("Body", BLACK, ribbon("front", [(1e-6, z), (24, z), (44, z)], .7, 2.6)))
        for z in (33.4, 36.4, 39.4, 42.4, 45.2):  # bars of the low intake
            o.append(("Body", BLACK, ribbon("front", [(1e-6, z), (22, z), (40, z), (52, z), (61.6 + (z - 33.4) * .5, z)], .8, 2.8)))
    o.append(("Body", BLACK, ribbon("front", sample([(54, 28.4), (40, 28.6), (20, 28.6), (1e-6, 28.6)], 9), 2.2, 1.6)))  # lip under the intake
    return o


def A2(*q):
    return np.array(q, float)


def whole(lod):
    # box, blob and ribbon mirror y: here y above 0 is the left side of the car
    n = (9, 6, 4)[lod]
    nu, nv = ((20, 10), (12, 6), (8, 4))[lod]
    o = [("Body", "paint", ribbon("top", sample([(22, .001), (16, .001), (-90, .001), (-186, .001), (-192, .001)], n), 7.4, 1.0, .3))]
    front, rear = depth("front", 6, 56), -max(depth("rear", y, z) for y in (4, 20, 40, 54) for z in (58, 63, 68))
    # blank plates; in front on its black block
    o.append(("Body", BLACK, box((front - 4, -28, 48.2), (front + 1.0, 28, 61))))
    o.append(("Body", "BayD8DFE4", box((front + .9, -26, 49), (front + 1.3, 26, 60.2))))
    o.append(("Body", BLACK, box((front - 9, -8, 33), (front - 1.4, 8, 48))))
    # left leaf: handle, plate with its two lamps, high brake lamp
    x = -depth("rear", 4, 101.6)
    o.append(("Boot", "Bay15181C", blob((x - 1.0, 6.8, 101.6), (1.6, 12, 1.8), (2.6, 4), nu, max(4, nv // 2))))
    o.append(("Boot", "Bay131920", box((rear - .5, 3, 57), (rear + 2, 55, 68.4))))
    o.append(("Boot", "BayD8DFE4", box((rear - .8, 3.6, 57.6), (rear - .4, 54.4, 67.8))))
    for y in (45.4, 19.4):
        o.append(("Boot", "Bay15181C", box((-depth("rear", 30, 74) - 1.4, y - 4.6, 72.4), (-222, y + 4.6, 75.8))))
    x = -depth("rear", 6, 175.6)
    o.append(("Boot", "ruby", blob((x - .7, 6.4, 175.4), (1.1, 12.6, 1.9), (2.6, 4), nu, max(4, nv // 2))))
    # aerial at the front of the roof
    foot = depth("top", 56, 0)
    o.append(("Body", BLACK, blob((56, 0, foot + .2), (4.2, 2.2, 1.7), (2.4, 2.4), max(8, nu // 2), 4)))
    k = (6, 5, 4)[lod]
    a = np.linspace(0, 2 * np.pi, k + 1)
    ring = lambda c, r: np.stack([c[0] + r * np.cos(a), r * np.sin(a), np.full(k + 1, c[2])], 1)
    p, q = ring((56, 0, foot + 1), .55), ring((41, 0, foot + 20), .3)
    c = np.stack([np.cos(a), np.sin(a), .5 * np.ones(k + 1)], 1)
    T = [t for i in range(k) for t in ([p[i], p[i + 1], q[i + 1]], [p[i], q[i + 1], q[i]])] + [[q[0], q[i], q[i + 1]] for i in range(1, k - 1)]
    N = [t for i in range(k) for t in ([c[i], c[i + 1], c[i + 1]], [c[i], c[i + 1], c[i]])] + [[(0, 0, 1)] * 3] * (k - 2)
    o.append(("Body", BLACK, pack(T, N)))
    if lod < 2:
        o.append(("Body", "onyx", ribbon("side", rounded(-160.4, -132, 86.4, 103.2, 3.2)[::1 + lod], .45, .14, .5)))  # filler on the left side only
        for a_ in (((145.4, 4), (144.6, 24), (142.6, 40), (140.4, 52)),):
            o.append(("Body", "onyx", ribbon("top", a_, 1.3, 1.6)))
        o.append(("Body", "onyx", flip(ribbon("top", ((145.6, 12), (144.6, 26), (142.6, 42), (139, 58)), 1.3, 1.6))))
    return o

