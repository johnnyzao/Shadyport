"""Separate small parts of the pickup. extras() gives (part, slot, soup) on the y<0 half; whole() holds what crosses the centre or has one side only.
box, blob and ribbon mirror y: here y above 0 is the left side of the car."""
import numpy as np
from draw import *
from soup import blob, flip, pack
from detail import depth, ribbon
import car

BLACK, DARK, SILVER, LIGHT, GUIDE = "Bay1A1C1F", "Bay0E0F12", "Bay9EAAB6", "BayD8DFE4", "BayECF6FF"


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


def sample(q, n=11):
    """The same line with more points, so that a joint follows the skin."""
    q = np.array(q, float)
    t = np.r_[0, np.cumsum(np.hypot(*np.diff(q, axis=0).T))]
    return np.stack([np.interp(np.linspace(0, t[-1], n), t, q[:, k]) for k in (0, 1)], 1)


def tile(sheet, a, b, h, sink=.6, n=3):
    """Raised rectangle on a sheet. It follows a fair surface through the skin below it, not its grain."""
    from detail import F
    from car import RECT
    p, q, d, sg = AX[sheet]
    a0, b0, H, na, nb = RECT[sheet]
    g = lambda lo, hi: np.linspace(lo, hi, 13)
    A_, B_ = (m.ravel() for m in np.meshgrid(g(*a), g(*b)))
    Y = F[sheet]["Y"][np.round((B_ - b0) / H).astype(int), np.round((A_ - a0) / H).astype(int)]
    ok = np.isfinite(Y)
    ca, cb = np.mean(a), np.mean(b)
    base = lambda u, v: np.stack([np.ones_like(u), u - ca, v - cb, (u - ca) ** 2, (u - ca) * (v - cb)], -1)
    w = np.linalg.lstsq(base(A_[ok], B_[ok]), Y[ok], rcond=None)[0]
    def at(u, v, up):
        o = np.zeros(3)
        o[p], o[q], o[d] = u, v, sg * (float(base(np.array(u), np.array(v)) @ w) + up)
        return o
    T, N = [], []
    def quad(c, away):
        m = np.cross(c[1] - c[0], c[2] - c[0])
        m = m * (np.sign(m @ away) or 1)
        T.extend([[c[0], c[1], c[2]], [c[0], c[2], c[3]]])
        N.extend([[m] * 3] * 2)
    u = np.linspace(*a, n)
    e = np.eye(3)
    for x, y in zip(u, u[1:]):
        quad([at(x, b[0], h), at(y, b[0], h), at(y, b[1], h), at(x, b[1], h)], e[d] * sg)
        for v, s in ((b[0], -1), (b[1], 1)):
            quad([at(x, v, h), at(y, v, h), at(y, v, -sink), at(x, v, -sink)], e[q] * s)
    for x, s in ((a[0], -1), (a[1], 1)):
        quad([at(x, b[0], h), at(x, b[1], h), at(x, b[1], -sink), at(x, b[0], -sink)], e[p] * s)
    return pack(T, N)


def extras(lod):
    nu, nv = ((20, 10), (12, 6), (8, 4))[lod]
    few = (11, 7, 4)[lod]
    o = []
    # towing mirror on the front door: foot on the black corner, arm, tall head with the glass behind
    y = depth("side", 126, 143)
    o.append(("Front", BLACK, blob((127, y + 1.5, 143), (11, 4.4, 6.6), (3.4, 3.0), nu, max(4, nv // 2), .1)))
    o.append(("Front", BLACK, blob((128, y + 9, 145), (6.4, 9.6, 4.0), (3, 2.8), max(8, nu // 2), 4, .1)))
    o.append(("Front", BLACK, blob((126.5, 112.6, 153), (7.4, 9.9, 15.4), (3.4, 3.4), nu, nv, .14)))
    o.append(("Front", SILVER, blob((119.7, 112.9, 157.2), (.9, 8.4, 9.4), (6, 3.6), nu, max(4, nv // 2), .14)))
    o.append(("Front", SILVER, blob((119.7, 112.9, 143.2), (.9, 8.0, 3.2), (6, 3.6), nu, max(4, nv // 2), .14)))
    for part, x, z in (("Front", 56.6, 124.2), ("Rear", -49.8, 124.4)):
        y = depth("side", x, z)
        o.append((part, BLACK, blob((x, y + 1.6, z), (14.2, 2.2, 2.7), (4.5, 3), nu, max(4, nv // 2))))
    # side step
    o.append(("Body", "Bay1D1F23", blob((36, 97.5, 41.4), (106, 8.4, 2.6), (12, 3), nu, max(4, nv // 2))))
    if lod < 2:
        for x in (-46, 36, 118):
            o.append(("Body", DARK, box((x - 3, 82, 38), (x + 3, 95, 41))))
    # headlamp: bright line along the top, two lenses, amber corner, lower lamp
    n = (4, 3, 2)[lod]
    for sheet, key, a, b, h in (("front", GUIDE, (60, 90), (115.7, 117.1), .5), ("front", LIGHT, (69, 76.5), (110.6, 114.2), .5), ("front", LIGHT, (80, 88), (110.6, 114.2), .5),
                                ("side", "amber", (249.8, 258.8), (110.6, 115.6), .3), ("front", LIGHT, (72.6, 80.4), (96.2, 100.4), .5), ("front", LIGHT, (83, 90.4), (96.2, 100.4), .5),
                                ("front", LIGHT, (71.5, 87.4), (67.8, 69.8), .4), ("rear", LIGHT, (85.4, 93.6), (120.8, 124.2), .4), ("rear", LIGHT, (85.4, 93.6), (102.8, 106.2), .4),
                                ("rear", "Bay3C0A10", (87.4, 90.8), (108.6, 118.4), .3)):
        o.append(("Body", key, tile(sheet, a, b, h, n=n)))
    # grille: bars over the recess, and the bars of the intakes
    if lod < 2:
        for z, e, w, h in ((123.2, 45, 1.5, 3.6), (118.4, 49.6, 1.7, 4.2), (108.6, 53.4, 1.7, 4.2), (103.8, 54.4, 1.3, 3.4), (99.4, 55.4, 1.3, 3.4), (95.6, 55.6, 1.3, 3.2)):
            o.append(("Body", BLACK, ribbon("front", sample([(1e-6, z), (e, z)], 11), w, h)))
        o.append(("Body", BLACK, ribbon("front", sample([(33, 91.2), (54.6, 91.2)], 5), 1.3, 3.0)))
        for z in (113.5,):
            o.append(("Body", DARK, ribbon("front", sample([(29.6, z), (50.4, z)], 7), 5.6, 3.2)))
        for z in (61.8, 66.4):
            o.append(("Body", BLACK, ribbon("front", sample([(1e-6, z), (35, z)], 9), 1.1, 3.4)))
        for y in (8, 16, 24, 32):
            o.append(("Body", BLACK, ribbon("front", [(y, 58.6), (y, 64), (y, 70)], .8, 2.6)))
        for x, y0, y1 in ((191.5, 51.4, 74), (196.5, 51.4, 73.6), (201.5, 51.4, 73), (206.5, 51.4, 72.4), (211.5, 51.4, 71.6)):
            o.append(("Hood", BLACK, ribbon("top", sample([(x, y0), (x, y1)], 5), 1.8, .5, .5)))
        o.append(("Body", BLACK, ribbon("front", sample([(1e-6, 113.5), (30, 113.5)], 9), 6.6, 3.8)))  # plain bar where the source had a badge
        o.append(("Hood", BLACK, ribbon("top", sample([(260.5, 1e-6), (260.5, 22)], 5), 1.4, .5, .5)))
        o.append(("Hood", BLACK, ribbon("top", sample([(265.5, 1e-6), (265.5, 21)], 5), 1.4, .5, .5)))
    # drip channel of the roof
    q = [(94, 69.2), (80, 70.4), (60, 71.2), (30, 71.4), (-20, 71.4), (-46, 71.0), (-59, 70.6)]
    o.append(("Body", BLACK, ribbon("top", sample(q, (17, 10, 6)[lod]), 1.5, .12, .5)))
    # inner face of the tailgate: a raised field and a cable that lies behind the liner while it is shut
    o.append(("Boot", "Bay1D1F23", box((-284.2, -.001, 99), (-283.3, 70, 137))))
    if lod < 2:
        for y in (12, 30, 48):
            o.append(("Boot", "Bay292C31", box((-283.4, y - 5, 102), (-283.05, y + 5, 134))))
    from body import tube
    o.append(("Boot", "Bay6A6E74", tube([(-284.6, -80.9, 131), (-246.5, -80.9, 91.6)], .4, (6, 5, 4)[lod], True)))
    return o


def whole(lod):
    nu, nv = ((16, 8), (10, 6), (8, 4))[lod]
    o = []
    # five position lamps and the aerial on the front of the roof
    for y in (-52, -26, 0, 26, 52):
        x = 89 - (y / 52) ** 2 * 4.5
        o.append(("Body", BLACK, blob((x, y, depth("top", x, abs(y)) + .3), (4.6, 3.6, 1.7), (2.4, 2.2), nu, max(4, nv // 2))))
    z = depth("top", 86, 39)
    o.append(("Body", BLACK, blob((86, -39, z + .2), (7.0, 3.6, 1.6), (2.2, 2.4), nu, max(4, nv // 2))))
    o.append(("Body", BLACK, blob((83.6, -39, z + 2.4), (4.4, 1.3, 3.0), (2.2, 2.0), nu, nv)))
    # high brake lamp over the rear window
    o.append(("Body", "ruby", blob((-77.8, 0, 192.4), (1.6, 18.6, 2.9), (3, 5), nu, nv)))
    o.append(("Body", LIGHT, blob((-78.9, 0, 192.4), (.7, 5.4, 1.7), (3, 5), nu, 4)))
    # tailgate handle
    x = -depth("rear", 15, 131)
    o.append(("Boot", DARK, blob((x - .6, 0, 130.6), (1.8, 13.4, 3.4), (3, 5), nu, nv)))
    o.append(("Boot", BLACK, blob((x - 2.2, 0, 131.8), (1.0, 11.6, 1.6), (3, 5), nu, 4)))
    if lod < 2:
        a = np.linspace(0, 2 * np.pi, 25 if not lod else 15)
        o.append(("Body", "onyx", ribbon("side", np.c_[-126.7 + 8.7 * np.cos(a), 108.7 + 8.7 * np.sin(a)], .45, .12, .5)))  # filler on the left only
        o.append(("Body", "onyx", ribbon("top", ((164.4, 8), (162.6, 30), (160.4, 44), (157.4, 55)), 1.4, 1.6)))
        o.append(("Body", "onyx", flip(ribbon("top", ((165.4, 2), (164.2, 20), (161, 42), (157, 58)), 1.4, 1.6))))
    return o
