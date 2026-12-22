"""Design lines of the panel van, in game centimetres. side: (x,z), top: (x,y), front and rear: (y,z). y is positive here; assembly mirrors it.
The rear doors are one lid here. fit.py cuts it into two leaves beside the centre line."""
import numpy as np
from draw import *

A = lambda *q: np.array(q, float)
HALF = -3.0  # closed areas run past the centre line, so their edge never lies on it
RECT = dict(side=(-224.0, 12.0, 0.5, 860, 344), top=(-212.0, 0.0, 0.5, 856, 190), front=(0.0, 12.0, 0.5, 200, 204), rear=(0.0, 12.0, 0.5, 200, 350))


def arc(x, z, r, a, b, n=40):
    t = np.radians(np.linspace(a, b, n))
    return np.stack([x + r * np.cos(t), z + r * np.sin(t)], 1)


def join(*parts):
    """Chain of lines whose shared end points count once."""
    out = [np.asarray(parts[0], float)]
    for q in parts[1:]:
        q = np.asarray(q, float)
        out.append(q[1:] if np.linalg.norm(q[0] - out[-1][-1]) < 1e-6 else q)
    return np.vstack(out)


# ---------------------------------------------------------------- seams between sheets
# ST: bonnet shut line, windscreen pillar, roof edge down to the rear doors
ST = join(spline(A((182, 105.5), (170, 108.6), (150, 112.7), (138, 115.6), (131, 118.2))), spline(A((131, 118.2), (127, 121.8), (119, 129.4), (110, 137), (100, 145), (90, 152.5), (80, 160), (70, 167), (60, 172), (50, 174.7), (40, 176.3), (20, 178), (0, 178.8), (-50, 179.8), (-100, 180), (-150, 178.8), (-185, 177.2), (-201.5, 176.5))))
SF = join(spline(A((182, 105.5), (185.8, 103.6), (190.5, 100.4), (195, 96.3), (198.5, 91.8), (200.5, 87.2), (202, 78), (203.2, 70), (203.8, 62.4), (204.4, 50), (203.6, 36), (202.2, 28), (201, 23))))[::-1]
SR = join(spline(A((-201.5, 176.5), (-204.1, 170), (-207.5, 160), (-210.3, 150), (-212.7, 140), (-215.1, 128), (-216.5, 120.5), (-218.2, 110), (-219.5, 100), (-220.3, 90), (-220.3, 78), (-219.6, 66), (-219.4, 56), (-220.6, 47), (-221.4, 39), (-219.6, 32), (-217, 27))))
TF = spline(A((78, 105.4), (70, 106), (60, 106.7), (45, 107.5), (25, 108.3), (0, 108.6)))
TR = spline(A((64.6, 177.8), (62, 179.4), (57, 181.1), (50, 182.2), (40, 183), (20, 183.9), (0, 184.2)))
SEAM = dict(ST=("side", ST), SF=("side", SF), SR=("side", SR), TF=("front", TF), TR=("rear", TR))
ENDS = dict(TF=("ST", 0), TR=("ST", -1))
NARROW = True
EXACT_SEAM = True
SEAM_FIXED = ("TF", "TR", "ST", "SR")  # bonnet and rear door shut lines run on these
SEAM_SMOOTH = dict(ST=6, TF=7, TR=8, SF=7, SR=6)

# ---------------------------------------------------------------- side
WF, WR = (148.6, 35.0, 39.0), (-148.9, 35.0, 39.0)
OPEN = [join(A((w[0] + w[2], 0), (w[0] + w[2], w[1])), arc(*w, 0, 180), A((w[0] - w[2], w[1]), (w[0] - w[2], 0))) for w in (WF, WR)]
DLO = soft(join(spline(A((124, 118.6), (115, 126), (100, 137), (80, 149.8), (60, 161.6), (50, 165.8), (40, 168.4), (30, 169.8), (18, 170.4), (6, 170.2))),
                A((6, 170.2), (2.2, 169.6), (2.8, 150)), spline(A((2.8, 150), (4.2, 136), (6, 127.4))), A((6, 127.4), (11, 122.8)),
                spline(A((11, 122.8), (30, 116.4), (50, 113.4), (75, 111.3), (95, 110.9), (111, 112.4), (124, 118.6))))[:-1], 1.6, True, 4)
GLASS = soft(A((71.5, 151), (60, 157.8), (50, 161.8), (40, 164.4), (28, 166), (8, 166.2), (7.6, 150), (9.4, 130), (15, 125.6), (32, 120), (48, 117.4), (58.5, 116.6), (68, 129)), 2.2, True, 4)
QUARTER = soft(A((94, 137.6), (77, 148.4), (77, 129.5), (94, 129.5)), 1.8, True, 4)
CORNER = A((-6, 174.6))
FRONT = join(spline(A((97.6, 34), (100, 46), (102.2, 62), (103.6, 80), (104.5, 100), (104.8, 118), (104.6, 131))), spline(A((104.6, 131), (103.4, 137.2), (98.8, 141.8))),
             spline(A((98.8, 141.8), (90, 148), (80, 154.8), (70, 161), (60, 166), (50, 169.8), (40, 172.2), (30, 173.6), (20, 174.3), (5, 174.6), (-6, 174.6))))
SPLIT = spline(A((-6, 174.6), (-5.4, 150), (-4.6, 120), (-3.2, 95), (-1.4, 70), (-.4, 50), (-1, 30.4)))
LOW = join(spline(A((97.6, 34), (96.4, 31), (93.4, 29.8))), A((93.4, 29.8), (-1, 30.4), (-76, 32.2)), spline(A((-76, 32.2), (-81.4, 33.6), (-84, 38))))
BACK = join(spline(A((-84, 38), (-86.6, 48), (-90, 62), (-94, 77), (-97.4, 90), (-98.6, 100))), A((-98.6, 100), (-98.6, 168)), spline(A((-98.6, 168), (-97.2, 173), (-92, 175))), A((-92, 175), (-50, 175), (-6, 174.6)))
MOULD = soft(A((83, 41), (81.4, 46), (73, 54), (65, 58), (52, 60.2), (0, 61.8), (-54, 63), (-62, 60.6), (-70.6, 51), (-72.4, 46.6), (-69, 44.6), (0, 42.6), (76, 40.4)), 2.6, True, 4)
RAIL = soft(A((-101.4, 106.9), (-101.4, 109.7), (-164, 112.0), (-164, 109.2)), .7, True, 3)
BUMPF = A((176, 64), (188, 63.4), (203.8, 62.4), (212, 62))
BUMPR = A((-176, 61.4), (-188, 62.6), (-207, 65.4), (-219.4, 66), (-226, 66))
HEAD = join(A((210, 98), (190, 102.6), (185.8, 103.6)), A((185.8, 103.6), (183.6, 104.1)), soft(A((183.6, 104.1), (186.8, 98.6), (191.4, 91.2), (194.4, 88.4), (200.5, 87.2)), 1.5), A((200.5, 87.2), (212, 85.4)))
TAIL = A((-226, 120.5), (-210, 120.5), (-210.8, 78), (-226, 78))
ringed = lambda *q: np.vstack([soft(A(*q), 7, True, 6), soft(A(*q), 7, True, 6)[:1]])
PRESS = [ringed((-18.6, 171), (-160, 170.8), (-174, 166), (-182, 153), (-182, 136), (-171, 120), (-40, 118.2), (-18.6, 130.5)),
         ringed((-21.8, 167.8), (-159, 167.6), (-171.6, 163.4), (-178.6, 152), (-178.6, 137), (-169, 123.4), (-41, 121.6), (-21.8, 132.6))]

PRESS_DEPTH = 1.9  # the source has 2.5; below 1.3 the mesh would blend the two edges away

# ---------------------------------------------------------------- top
HOODR = join(A((149.6, HALF), (149.6, 0)), spline(A((149.6, 0), (148.9, 20), (147.4, 36), (145.2, 50), (142.4, 62), (139.4, 71), (136, 77.4), (132.4, 82))), A((132.4, 82), (130, 87)))
SCREEN = join(soft(join(A((137, 75.6), (130, 76)), spline(A((130, 76), (110, 72.7), (90, 69.3), (76, 67.1), (68.2, 65.8))), spline(A((68.2, 65.8), (71.4, 50), (74.2, 25), (75.4, 0)))), 2.5), A((75.4, 0), (75.4, HALF)))
GLASSB = join(A((143.6, HALF), (143.6, 0)), spline(A((143.6, 0), (143, 20), (141.4, 38), (138.8, 54), (136, 66), (132.6, 79))))
PANE = join(A((137.4, HALF), (137.4, 0)), soft(join(spline(A((137.4, 0), (136.6, 22), (134.4, 42), (131, 57), (127, 70.6))), spline(A((127, 70.6), (110, 68.4), (90, 65), (74.6, 62.2))), spline(A((74.6, 62.2), (77, 48), (79.4, 25), (80.4, 0)))), 3), A((80.4, 0), (80.4, HALF)))
C_BONNET = spline(A((198, 47), (185, 57), (170, 65.6), (156, 71)))

# ---------------------------------------------------------------- front
LENS = join(A((95, 104.4), (80.8, 103.6)), soft(A((80.8, 103.6), (74, 102.4), (62, 99.4), (51.4, 96), (48.4, 92), (49, 88.4), (57, 83.4), (62, 83.4), (71, 85.4), (78.7, 87.2)), 2.2), A((78.7, 87.2), (95, 88)))
MASK = join(A((HALF, 73.8), (49, 73.8)), soft(A((49, 73.8), (56, 73), (67.4, 61.8), (76, 61.8)), 3.5), A((76, 61.8), (86.6, 62.4), (96, 62.8)))
UPPER = join(A((HALF, 70.6), (46, 70.6)), soft(A((46, 70.6), (53, 69.4), (47.5, 63.6), (40, 63.4)), 1.8), A((40, 63.4), (HALF, 63.4)))
MOUTH = join(A((HALF, 47.2), (56, 47.2)), soft(A((56, 47.2), (69, 47.8), (70, 44), (63.4, 31), (54, 30.4)), 2.2), A((54, 30.4), (HALF, 30.4)))
FBOT = A((86, 23), (0, 23))
FOLD = join(A((HALF, 92.6), (0, 92.6)), spline(A((0, 92.6), (20, 92.8), (36, 93.8), (49.4, 95.6))))  # thin joint under the closed panel

# ---------------------------------------------------------------- rear
DOORE = join(A((94, 120.5), (80, 120.5)), soft(A((80, 120.5), (71, 120.5), (69.6, 100), (68.2, 88), (68, 66), (68, 48.4), (56, 48.2)), 3.2, False, 5), A((56, 48.2), (HALF, 48)))
TAILB = join(A((68.18, 86), (68.8, 82)), soft(A((68.8, 82), (70.4, 78.6), (78, 78)), 1.8), A((78, 78), (94, 78)))
BUMPT = A((68, 66), (94, 66))
STEP = join(soft(A((HALF, 45.6), (70.4, 45.6), (70.4, 60)), 2), A((70.4, 60), (70.4, 66)))
RBOT = A((79, 27), (0, 27))

CRE = dict(side=PRESS, top=[C_BONNET], front=[A((66, 24.6), (0, 24.6))], rear=[A((62, 30), (0, 30))])
GRID = 0.92
GUIDES = dict(side=[(A((133, 113.4), (140, 110.6), (150, 108.4), (160, 106.4), (170, 104.2), (177, 102.4)), 6)],  # rows beside the shoulder of the bonnet, for an even reflection
              top=[(A((143, 79.8), (150, 80), (160, 79.6), (170, 79), (177, 77.8)), 6)] + [(C_BONNET + [0, d], 7) for d in (-1.9, 1.9)] + [(A((206.4 - d, .02), (205 - d, 20), (201.4 - d, 40)), 7) for d in (4, 9)])
LINES = dict(side=[(OPEN[0], 5), (OPEN[1], 5), (FRONT, 7), (SPLIT, 8), (LOW, 9), (BACK, 8), (BUMPF, 6), (BUMPR, 6), (HEAD, 5), (TAIL, 7), *GUIDES["side"]],
             top=[(HOODR, 7), (SCREEN, 7), (GLASSB, 8), (PANE, 8), *GUIDES["top"]],
             front=[(LENS, 5), (MASK, 6), (UPPER, 7), (MOUTH, 7)],
             rear=[(DOORE, 7), (TAILB, 6), (BUMPT, 7), (STEP, 8)])
LOOPS = dict(side=[(DLO, 7), (GLASS, 7), (QUARTER, 6), (MOULD, 7), (RAIL, 9)], top=[], front=[], rear=[])
CUT = dict(side=[FRONT, SPLIT, LOW, BACK, HEAD, TAIL, np.vstack([MOULD, MOULD[:1]]), ST[ST[:, 0] > 130]], top=[HOODR], front=[LENS, FOLD, TF], rear=[DOORE, TAILB])


def shut(lod):
    return [FRONT, SPLIT, LOW, BACK, HOODR, DOORE] + [DLO, MOULD, OPEN[0], OPEN[1]] * (lod < 2)


def outline(S, sheet):
    h, v, *_ = AX[sheet]
    q = lambda k: S[k][:, [h, v]]
    if sheet == "side":
        return np.vstack([q("SF"), q("ST")[1:], q("SR")[1:]])
    if sheet == "top":
        return np.vstack([q("ST")[::-1], q("TF")[1:], q("TR")[::-1][:-1]])
    if sheet == "front":
        return np.vstack([q("SF")[::-1], FBOT[1:], q("TF")[::-1][:-1]])
    return np.vstack([q("SR"), RBOT[1:], q("TR")[::-1][:-1]])


# slots: 0 paint, 1 trim, 2 smoked lens, 3 mesh black, 4 light guide, 5 ruby, 6 window
DOORF = join(FRONT, SPLIT, LOW[::-1][np.argmin(abs(LOW[::-1][:, 0] + 1)):])
DOORR = join(SPLIT, LOW[np.argmin(abs(LOW[:, 0] + 1)):], BACK)


def classify(sheet, P, O):
    """Region, slot and part per point. Regions are smooth surfaces; a slot is only a colour on them."""
    n = len(P)
    r, slot, part = np.zeros(n, int), np.zeros(n, int), np.zeros(n, int)
    I = lambda Q: inside(P, Q)

    def area(mask, region, colour):
        r[mask] = region
        slot[mask] = colour

    x, z = P.T
    if sheet == "side":
        area(I(DLO), 1, 1)
        for q in (GLASS, QUARTER):
            slot[I(q)] = 6
        area(I(MOULD), 2, 1)
        area(I(RAIL), 3, 3)
        area(I(TAIL), 4, 5)
        area(I(HEAD), 5, 2)
        area((x > 150) & (z < np.interp(x, BUMPF[:, 0], BUMPF[:, 1])), 6, 1)
        area((x < -150) & (z < np.interp(x, BUMPR[::-1, 0], BUMPR[::-1, 1])), 6, 1)
        part[I(DOORF)] = 1
        part[I(DOORR)] = 2
        opened = np.logical_or.reduce([I(np.vstack([q, [[q[-1, 0], -5], [q[0, 0], -5]]])) for q in OPEN])
        r[~I(O) | opened] = -1
        return r, slot, part
    if sheet == "top":
        hood = I(np.vstack([HOODR, [(130, 99), (235, 99), (235, HALF)]]))
        area(hood, 1, 0)
        glass = I(np.vstack([SCREEN, [(155, HALF), (155, 75.6)]])) & ~hood
        behind = x < np.interp(z, GLASSB[:, 1], GLASSB[:, 0])
        area(glass & behind, 3, 1)
        area(glass & ~behind, 2, 1)
        slot[I(PANE)] = 6
        part[hood] = 3
    elif sheet == "front":
        area(z < np.interp(x, MASK[:, 0], MASK[:, 1]), 4, 1)
        area(I(UPPER), 2, 3)
        area(I(MOUTH), 3, 3)
        area(I(LENS), 1, 2)
    else:
        lid = I(np.vstack([DOORE, [(HALF, 195), (94, 195)]]))
        area(~lid & (z < 66), 3, 1)
        area(z < 49, 3, 1)
        area(I(np.vstack([STEP, [(HALF, 66)]])), 2, 1)
        area(~lid & (z > np.interp(x, [68.8, 70.4, 78, 94], [82, 78.6, 78, 78])) & I(np.vstack([DOORE[DOORE[:, 1] > 84], TAILB])), 4, 5)
        area(lid, 1, 0)
        part[lid] = 4
    r[~I(O)] = -1
    return r, slot, part


LAM = dict(side={0: 1500, 1: 3000, 2: 400, 3: 300, 4: 3000, 5: 3000, 6: 1500}, top={0: 20000, 1: 1000, 2: 200, 3: 9000},
           front={0: 700, 1: 6000, 2: 200, 3: 200, 4: 400}, rear={0: 700, 1: 4000, 2: 300, 3: 500, 4: 3000})
SKIN = np.array([(0, 84), (24, 84), (30, 85), (40, 87.5), (50, 89), (60, 89), (80, 90.4), (100, 89.9), (110, 88.3), (115, 87.3), (120, 86.3), (130, 84.3), (140, 82.3), (150, 80.3), (160, 78), (170, 75.3), (175, 73.3), (180, 70.3), (200, 60)])
skin = lambda x, z: np.interp(z, *SKIN.T) - np.interp(x, [10, 70], [0, 2.])


SR_TOP = 67.4  # half width of the roof at the rear corner


def seam_ok(k, P):
    x, z = P.T
    if k == "SF":
        return z > 34
    if k == "SR":
        return (z > 31) & (abs(z - 120) > 4)
    if k == "ST":
        return ~((x < 137) & (x > 126)) & (x > -198)
    return np.ones(len(P), bool)


def seam_depth(k, P, y):
    # the points of a drawn seam are not evenly spaced: smooth along its real length or it gets small steps
    from scipy.ndimage import gaussian_filter1d
    t = np.r_[0, np.cumsum(np.hypot(*np.diff(P, axis=0).T))]
    g = np.linspace(0, t[-1], int(t[-1] / .4) + 2)
    y = np.interp(t, g, gaussian_filter1d(np.interp(g, t, y), 7, mode="nearest"))
    if k == "SR":  # meets the roof edge
        y += (SR_TOP - y[0]) * np.exp(-((t / 9) ** 2))
    if k == "TR":
        return 209.3 - 7.8 * (P[:, 0] / P[:, 0].max()) ** 2  # always curved: straight stretches lose their points
    if k in ("SF", "SR"):  # under the bumpers the source has no skin at this station
        low = P[:, 1] < (46 if k == "SF" else 32)
        edge = y[~low][np.argmin(P[~low, 1])]
        y = y.copy()
        y[low] = edge - (.08 if k == "SF" else .3) * (P[~low, 1].min() - P[low, 1])
    if k == "ST":  # the roof edge is one fair curve in plan
        m = P[:, 0] < 60
        y = y.copy()
        y[m] = gaussian_filter1d(y[m], 32, mode="nearest")
        y -= (y[np.argmin(P[:, 0])] - SR_TOP) * np.exp(-(((P[:, 0] + 201.5) / 14) ** 2))
    return y


def wall(sheet, up, down, slot):
    """Colour of the step between two regions."""
    if sheet == "top" and up == 0 and down in (2, 3):
        return 1
    return 0 if slot == 0 and not (sheet == "side" and down == 3) else 1


def valid(k, X, Z, d, R):
    """Pixels of the sheet that really show the skin."""
    w = np.ones(X.shape, bool)
    if k == "side":
        for h, r, q in (WF, WR):
            w &= np.hypot(X - h, Z - r) > q + 3
            w &= ~((abs(X - h) < q + 2) & (Z < r))
        w &= ~((X > 37) & (X < 107) & (Z > 99) & (Z < 145))  # mirror
        w &= ~((X > -39) & (X < 27) & (abs(Z - 102) < 5.5))  # handles
        w &= ~((X > 106) & (X < 119) & (abs(Z - 80) < 4)) & ~((abs(X - 111.6) < 1.8) & (Z > 78))
        w &= ~((X < -99) & (X > -175) & (Z > 103.5) & (Z < 116.5) & (R == 0)) & ~((X < -130) & (X > -162) & (abs(Z - 95) < 10))  # rail and filler
        w &= ~((X < -205) & (abs(Z - 120.5) < 4))  # step over the tail lamp
        w &= ~((R == 0) & (d < skin(X, Z) - np.where((X < -185) | (X > 170), 22, 6)))
        w &= (Z > np.interp(X, [-188, -110, 109, 188], [32, 28, 25.5, 34]))
    if k == "top":
        w &= ~((X > 18) & (X < 78) & (Z < 9)) & ~((R == 0) & (X < 74) & (abs(Z - 60) < 4.5))  # aerial, channel beside the ribs
        w &= ~((R == 0) & (d < np.interp(X, [-212, -203, 60, 130], [170, 172, 165, 112]))) & ~((R == 1) & (d < 100)) & ~((R == 2) & (d < 120))
    if k == "front":
        w &= Z > np.interp(X, [66, 74], [26, 34])
        w &= ~((R == 0) & (d < 170)) & ~((R == 4) & (d < 185))
    if k == "rear":
        w &= (Z > 31) & ~((X > 66) & (abs(Z - 120.5) < 4))
        w &= ~((X < 26) & (abs(Z - 101.5) < 6)) & ~((X < 24) & (abs(Z - 175.5) < 4.5)) & ~((X < 64) & (Z > 69) & (Z < 79)) & ~(abs(X - 10.4) < 1.5)  # handle, lamp, plate, gap
        w &= ~((R == 1) & (d < 195)) & ~((R == 3) & (X < 70) & ((Z > 43.5) | (d < 226))) & ~((R == 3) & (d < 190)) & ~((R == 0) & (d < 180))
    return w


def closed_window(X, Z, R, Y):
    """The pressed panel is drawn: a fair skin across door and panel, sunk by one even depth between its two lines."""
    from scipy.interpolate import RBFInterpolator
    P = np.stack([X.ravel(), Z.ravel()], 1)
    near = (P[:, 0] > -206) & (P[:, 0] < 2) & (P[:, 1] > 100) & (P[:, 1] < 177)

    def dist(Q):
        o = np.full(len(P), 1e9)
        for a, b in zip(Q[:-1], Q[1:]):
            e, v = b - a, P[near] - a
            t = np.clip((v @ e) / max(e @ e, 1e-9), 0, 1)
            o[near] = np.minimum(o[near], np.hypot(*(v - t[:, None] * e).T))
        return o

    outer, inner = (dist(q) for q in PRESS)
    into, floor = (inside(P, q) for q in PRESS)
    y, r = Y.ravel().copy(), R.ravel()
    ring = near & ~into & (outer > 3) & (outer < 15) & (r == 0) & np.isfinite(y)
    pick = np.flatnonzero(ring)[::23]
    base = RBFInterpolator(P[pick], y[pick], smoothing=60, kernel="thin_plate_spline", neighbors=None)
    todo = near & (r == 0) & (into | (outer < 12))
    fair = base(P[todo])
    sink = np.where(floor, 1., np.where(into, outer / np.maximum(outer + inner, 1e-9), 0.))[todo]
    deep = floor[todo] & (inner[todo] > 3)
    print("closed window: source depth p25/50/75", np.round(np.nanpercentile((fair - y[todo])[deep], [25, 50, 75]), 2))
    keep = np.where(into[todo], 0., np.clip((outer[todo] - 3) / 9, 0, 1))
    keep = keep * keep * (3 - 2 * keep)
    y[todo] = keep * y[todo] + (1 - keep) * (fair - PRESS_DEPTH * sink)
    return y.reshape(Y.shape)


def settle(k, X, Z, R, Y):
    """Recessed floors are drawn: the source shows mesh and shadows at many depths there."""
    if k == "side":
        Y = np.where(R == 1, skin(X, Z) - .9, Y)
        Y = closed_window(X, Z, R, Y)
        Y = np.where(Y > 91.2, 91.2 + 1.2 * np.tanh((Y - 91.2) / 1.2), Y)  # never wider than the real car
        Y = np.where(R == 3, np.interp(X, [-165, -100], [84.4, 85.6]), Y)
    if k == "front":
        nose = np.interp(X, [0, 20, 40, 50, 60, 70, 80], [234.6, 234.1, 232, 229.4, 225.6, 219, 210])
        Y = np.where((R == 2) | (R == 3), nose - 4.5, Y)
    if k == "rear":
        Y = np.where(R == 2, np.interp(X, [0, 40, 72], [226.4, 225.4, 224.6]), Y)
    return Y


def preview():
    """Every line with its sheet, to lay over the pictures of the source."""
    close = lambda q: np.vstack([q, q[:1]])
    for k in LINES:
        for q, _ in LINES[k]:
            yield k, q
        for q, _ in LOOPS[k]:
            yield k, close(q)
        for q in CRE[k]:
            yield k, q
    yield from (("side", ST), ("side", SF), ("side", SR), ("front", TF), ("front", FOLD), ("rear", TR))
