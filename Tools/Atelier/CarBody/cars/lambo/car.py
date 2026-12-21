"""Design lines of the Lamborghini, in game centimetres. side: (x,z), top: (x,y), front and rear: (y,z). y is positive here; assembly mirrors it."""
import numpy as np
from draw import *

A = lambda *q: np.array(q, float)
HALF = -3.0  # closed areas run past the centre line, so their edge never lies on it
RECT = dict(side=(-236.0, 10.0, 0.5, 920, 220), top=(-236.0, 0.0, 0.5, 930, 206), front=(0.0, 10.0, 0.5, 200, 100), rear=(0.0, 10.0, 0.5, 200, 164))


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


def at(q, x):
    """Point of a line at a given horizontal position. The line must be ordered in x."""
    o = np.argsort(q[:, 0])
    return np.array([x, np.interp(x, q[o, 0], q[o, 1])])


# ---------------------------------------------------------------- seams between sheets
ST = join(spline(A((190, 53.5), (178, 59), (165, 66.5), (150, 73), (130, 78.8), (115, 81.6), (104, 83.6))),
          spline(A((104, 83.6), (90, 89.5), (75, 96), (60, 101.8), (40, 107.3), (20, 111), (0, 113), (-20, 113.6), (-40, 112.6), (-60, 110), (-70, 108))),
          A((-70, 108), (-104, 93)), spline(A((-104, 93), (-113, 91), (-123, 89.4), (-136, 87.8), (-150, 86), (-170, 83.5), (-185, 81), (-200, 80.3), (-207.5, 81.5))))
SF = soft(A((190, 53.5), (189, 44), (187, 36), (185, 30), (184.5, 22), (184.5, 12.5)), 3)[::-1]
SR = soft(A((-207.5, 81.5), (-207, 75), (-205, 66), (-201.5, 58), (-203, 53.5), (-209, 50), (-211.5, 47.2), (-207, 37), (-203, 29), (-198, 20), (-196, 14.2)), 3)
TF = spline(A((76, 53.5), (66, 51), (55, 49.5), (40, 48.4), (20, 47.8), (0, 47.6)))
TR = spline(A((83, 81.5), (75, 84), (62, 86.6), (40, 88.8), (20, 89.7), (0, 90)))
SEAM = dict(ST=("side", ST), SF=("side", SF), SR=("side", SR), TF=("front", TF), TR=("rear", TR))
ENDS = dict(TF=("ST", 0), TR=("ST", -1))
NARROW = True
EXACT_SEAM = True
SEAM_SMOOTH = dict(ST=5, TF=7, TR=8, SF=6, SR=4)

# ---------------------------------------------------------------- side
WF, WR = (114.0, 35.0, 37.6), (-139.0, 37.0, 39.6)
OPEN = [join(A((151.6, 0), (151.6, 35)), arc(*WF, 0, 180), A((76.4, 35), (76.4, 0))),
        join(A((-99.4, 0), (-99.4, 37)), arc(*WR, 0, 180), A((-178.6, 37), (-178.6, 0)))]
SILL = soft(A((74, 24), (70, 23.4), (59, 16.6), (0, 15.9), (-80, 16.6), (-103, 20.5)), 3)
NOSE = soft(A((188, 30.6), (178, 28.4), (168, 36), (158, 41.5), (148, 43.5)), 2)  # hidden behind the blade
UP = spline(A((84, 82.3), (70, 90), (60, 94.6), (50, 99), (40, 102.6), (20, 107), (0, 109.6), (-20, 110.2), (-38, 109.3), (-50, 108), (-61.5, 106.6)))
BELT = spline(A((-64, 92.3), (-55, 91.2), (-38, 89.6), (-30, 88.6), (0, 84.6), (30, 81.6), (46, 80.4), (60, 79.6), (72, 80.4), (84, 82.3)))
DLO = join(UP, BELT)[:-1]
SPLIT = join(at(BELT, 47)[None], at(UP, 38.5)[None])          # front quarter light | door glass
PILLAR = join(at(UP, -39.5)[None], at(BELT, -38.5)[None])      # door glass | centre pillar
GLASS = soft(join(A((44.8, 81.9)), at(UP, 37.6)[None] - [0, 1.5], np.array([at(UP, x) - [0, 1.4] for x in (28, 14, 0, -12, -24, -37.6)]),
                  np.array([at(BELT, x) + [0, 1.3] for x in (-37.3, -20, 0, 20)])), 1.2, True, 3)
QUARTER = soft(A((79, 83.6), (50, 81.6), (42.4, 100.2)), 0.8, True, 3)
REARQ = soft(A((-49, 92.4), (-49, 104.8), (-58, 103.6), (-61.8, 100), (-62, 94.2)), 1.2, True, 3)
TRI = join(A((-61.5, 106.6), (-62, 109.6)), ST[(ST[:, 0] < -62.2) & (ST[:, 0] > -104)], A((-104, 93), (-88, 92.7), (-72, 92.4), (-64, 92.3)))
SCOOP = join(spline(A((-36, 31.3), (-42, 35), (-50, 43), (-60, 53.2), (-68.5, 62.5), (-70.6, 70), (-69.7, 75.5), (-66, 78.6))),
             A((-66, 78.6), (-80, 76)), A((-80, 76), (-113, 64)))
BLADE = spline(A((-110, 61.5), (-100, 59.6), (-90, 57), (-83, 51.5), (-74, 44.5), (-60, 37), (-48, 33.2), (-36, 31.3)))
INTAKE = join(SCOOP, A((-113, 64), (-110, 61.5)), BLADE)[:-1]
GAP = soft(A((-103, 58.6), (-98.6, 50), (-95.2, 37), (-95.2, 34), (-98, 27), (-101, 20)), 1.5)
CORNER = soft(A((-176, 29), (-181, 29.6), (-188, 32), (-214, 48.4)), 1.5)
DOORF = soft(A((72, 27.2), (75.2, 66), (60.5, 77.6), tuple(at(BELT, 56))), 1.2)
DOORR = join(A((-38.5, float(at(BELT, -38.5)[1])), (-47.5, float(at(BELT, -47.5)[1])))[1:], spline(A((-47.5, float(at(BELT, -47.5)[1])), (-49, 79), (-44, 62), (-36.5, 38), (-31.5, 31)))[1:],
             spline(A((-31.5, 31), (0, 29), (40, 27.8), (72, 27.2)))[1:])
DOOR = join(DOORF, np.array([at(BELT, 47)]), SPLIT[1:], UP[(UP[:, 0] < 38.4) & (UP[:, 0] > -39.4)], PILLAR, DOORR)
FOOT = A((84, 82.3), (104.4, 83.65))
TRIL = TRI[TRI[:, 1] < 93.01]
TRIF = A((-61.5, 106.6), (-62, 110))
C_SHOULDER = spline(A((62, 69), (40, 70.5), (0, 75), (-45, 79.8), (-58, 79.3), (-67, 77.5)))
C_SILL = spline(A((-31.5, 31), (-36, 31.3)))
C_TAIL = spline(A((-180, 76), (-196, 79), (-206, 80.8)))

# ---------------------------------------------------------------- top
LENS = soft(A((160, 80), (175, 77.6), (188, 74.4), (194, 67.5), (197.3, 63.2), (193, 53.4), (186, 53.4), (174.5, 64.5)), 0.8, True, 3)
LED = A((166, 77.6), (177, 74.6), (190, 68.2), (190.4, 66.4), (185, 67.6), (188.6, 60.4), (186.8, 60), (181.6, 68.9), (175, 72.6), (166, 76.6))
VENT = soft(A((113, 77.4), (124.5, 74), (134, 60.6), (128.3, 56)), 0.8, True, 3)
SLOT = soft(A((205.2, 40.8), (209.6, 40.4), (217, 16.4), (212.6, 16.4)), 0.8, True, 3)
COWL = join(A((135, HALF), (135, 27)), spline(A((135, 27), (131, 37), (125.5, 46.5), (118.5, 58), (111, 70), (105, 78.2)))[1:], A((105, 78.2), (103, 86)))
HOOD = soft(A((135, 0), (135, 27), (136, 46), (137, 61), (150, 67), (171, 66.2), (175, 63.2), (185.6, 52.4), (193.4, 52.4), (196.4, 46), (200.4, 33), (204, 18), (205.4, 0)), 2)
SHIELD = join(A((118, HALF), (117, 20)), spline(A((117, 20), (113, 40), (107, 58), (100.6, 72)))[1:], spline(A((100.6, 72), (85, 67.8), (60, 60.8), (31, 52.6)))[1:],
              A((31, 52.6), (30.5, 30), (30, HALF)))
PANE = join(A((116.4, HALF), (115.4, 20)), spline(A((115.4, 20), (111.4, 39.4), (105.4, 57), (99.6, 69.2)))[1:], spline(A((99.6, 69.2), (85, 65.2), (60, 58.2), (36, 51.4)))[1:],
            A((36, 51.4), (36.6, 30), (37, HALF)))
ROOFR = join(A((-73, HALF), (-73, 42)), spline(A((-73, 42), (-72, 50), (-69, 57), (-66, 66)))[1:])
TRENCH = A((-79.5, HALF), (-79.5, 30), (-194, 30), (-194, HALF))
LIP = A((-79.5, 30), (-73, 30))
WSC = A((100.6, 72), (105, 78.2))
ENGINE = soft(A((-178, HALF), (-177, 9), (-168, 14.5), (-140, 16.3), (-92, 17.5), (-91, HALF)), 1.0)
POCKET = soft(A((-186, 66.6), (-170, 72), (-150, 75.6), (-133, 77.4), (-112, 65.6), (-93, 55.4), (-133, 54), (-150, 53.4), (-168, 57.2)), 1.0, True, 3)
_h = HOOD[np.argmin(np.linalg.norm(HOOD - [174.06, 63.9], axis=1)):np.argmin(np.linalg.norm(HOOD - [193.4, 52.4], axis=1)) + 1]
_l = LENS[np.argmin(np.linalg.norm(LENS - [193, 53.4], axis=1)):np.argmin(np.linalg.norm(LENS - [174.5, 64.5], axis=1)) + 1]
_h = np.vstack([[174.06, 63.9], _h[1:]])  # square to the corner of the lens: a slanting end leaves a dark thorn beside the shut line
GASKET = np.vstack([_h, _l])
RETURN = [np.vstack([_h[-1], _l[0]]), np.vstack([_l[-1], _h[0]])]  # its two short ends
STEP = A((-138.4, 77.4), (-134.4, 53.6))
LID = soft(A((-84, 0), (-84, 46), (-93, 55.4)), 2.5)
LIDR = soft(A((-186, 66.6), (-200, 67.6), (-212, 63.5), (-217.5, 54), (-223, 30), (-224.5, 0)), 3)
C_HAUNCH = spline(A((-117, 78.8), (-125, 78.4), (-133, 77.4)))
C_DECK = spline(A((-186, 66.6), (-196, 63.5), (-205, 60)))
C_ROOF = spline(A((-70, 30), (0, 34), (28, 37.5)))
C_BONNET = spline(A((140, 36), (165, 40), (190, 42)))

# ---------------------------------------------------------------- front
MOUTH = join(A((95, 28.6), (82, 29.6)), spline(A((82, 29.6), (79, 35), (75.4, 41.6)))[1:], A((75.4, 41.6), (73, 42.8), (57, 40.6), (23, 37.4), (HALF, 36.9)))
LIPT = soft(A((95, 21.6), (79, 21.4), (73, 19.7), (50, 19.4), (45, 20.6), (37, 25.4), (32, 26.4)), 1.5)
LIPB = soft(A((32, 26.4), (37.5, 21.4), (43, 17.9), (50, 16.1)), 1.5)
CHIN = A((95, 15.9), (50, 16.1), (HALF, 15.9))
C_CHEEK = A((58, 39.6), (72.5, 30.6))
FBOT = A((80, 12.5), (0, 12.5))
# ---------------------------------------------------------------- rear
CAVITY = soft(A((HALF, 82.7), (66, 82.9), (74, 80.8), (78.6, 76.5), (80.2, 73), (82.4, 66), (84, 58), (82, 54.9), (57, 54.9), (47, 57.3), (36, 58), (HALF, 58)), 1.2)
SHELF = soft(A((78.2, 74.6), (39, 73), (29, 76.5), (HALF, 76.5), (HALF, 69.4), (29, 69.4), (38, 66.6), (80.6, 66.6)), 1.0, True, 3)
LAMP = soft(A((76.6, 76.6), (73, 80.2), (66, 82), (55.6, 81.8), (60, 76.4)), 0.5, True, 2)
LAMPIN = A((29, 81.4), (18.4, 81.4), (19.8, 79.6), (26.4, 79.6))
UNDER = join(soft(A((95, 30.6), (61, 30), (54, 37.4), (50.4, 44), (45, 47.4), (30, 47.9)), 1.5), A((30, 47.9), (HALF, 47.9)))
RBOT = A((80, 14.2), (0, 14.2))

CRE = dict(side=[C_SHOULDER, C_SILL, C_TAIL], top=[C_HAUNCH, C_DECK, C_ROOF, C_BONNET], front=[C_CHEEK], rear=[A((82, 50.6), (57, 50.6), (46, 54.6), (0, 55.4))])
GRID = 0.85


def rail(sheet):
    """Extra rows beside the shoulder, where the skin turns from side to top: the highlight runs along them."""
    try:
        s = np.load("car/seams.npz")["ST"]
    except OSError:
        return []
    out = []
    for lo, hi in ((108, 184), (-200, -116)):
        q = s[(s[:, 0] > lo) & (s[:, 0] < hi)]
        out.append((q[:, [0, 2]] - [0, 3.2] if sheet == "side" else q[:, [0, 1]] - [0, 3.2], 5))
    return out


LINES = dict(side=[(OPEN[0], 5), (OPEN[1], 5), (SILL, 8), (NOSE, 6), (SPLIT, 6), (PILLAR, 6), (DOORF, 6), (DOORR, 6), (SCOOP, 5), (A((-113, 64), (-110, 61.5)), 5), (BLADE, 5), (GAP, 5), (CORNER, 6), (FOOT, 6), (TRIL, 6), (TRIF, 4)] + rail('side'),
             top=[(COWL, 7), (HOOD, 7), (ROOFR, 6), (TRENCH, 8), (STEP, 6), (LID, 6), (LIDR, 6), (SHIELD, 7), (PANE, 7), (ENGINE, 8), (LIP, 6), (WSC, 6)] + [(q, 5) for q in RETURN] + rail('top'),
             front=[(MOUTH, 5), (LIPT, 5), (LIPB, 5), (CHIN, 6)], rear=[(CAVITY, 5), (UNDER, 5)])
LOOPS = dict(side=[(DLO, 6), (GLASS, 6), (QUARTER, 6), (REARQ, 5)], top=[(LENS, 5), (LED, 5), (VENT, 5), (SLOT, 5), (POCKET, 6)], front=[], rear=[(SHELF, 7), (LAMP, 4), (LAMPIN, 4)])
CUT = dict(side=[DOORF, DOORR], top=[HOOD, LID, LIDR, np.vstack([LENS, LENS[:1]])], front=[], rear=[])


def shut(lod):
    return [DOORF, DOORR, SPLIT, PILLAR, HOOD, LID, LIDR, POCKET] + [DLO, OPEN[0], OPEN[1]] * (lod < 2)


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


# slots: 0 paint, 1 trim, 2 smoked lens, 3 mesh black, 4 light guide, 5 ruby, 6 window, 7 roof colour, 8 carbon
def classify(sheet, P, O):
    """Region, slot and part per point. Regions are smooth surfaces; a slot is only a colour on them."""
    n = len(P)
    r, slot, part = np.zeros(n, int), np.zeros(n, int), np.zeros(n, int)
    I = lambda Q: inside(P, Q)

    def area(mask, region, colour):
        r[mask] = region
        slot[mask] = colour

    if sheet == "side":
        x, z = P.T
        area((x < 90) & (x > -110) & (z < np.interp(-x, -SILL[:, 0], SILL[:, 1])) & I(np.vstack([[(100, 24)], SILL, [(-120, 20.5), (-120, 0), (100, 0)]])), 1, 1)
        area(I(np.vstack([[(200, 30.6)], NOSE, [(140, 43.5), (140, 0), (200, 0)]])), 2, 3)
        area(I(INTAKE), 3, 8)
        area(I(np.vstack([GAP, [(-125, 20), (-125, 58.6)]])) & ~I(INTAKE), 8, 1)
        area(I(np.vstack([[(-170, 29)], CORNER, [(-230, 48.4), (-230, 0), (-170, 0)]])), 7, 1)
        o = np.argsort(UP[:, 0])
        area((x > -62) & (x < 104.5) & (z > np.interp(x, np.r_[UP[o, 0], 104], np.r_[UP[o, 1], 83.6])) & (r == 0) & ((x < 84) | (z > np.interp(x, [84, 104], [82.3, 83.6]))), 5, 7)
        area(I(TRI), 6, 1)
        area(I(DLO), 4, 1)
        for q, colour in ((GLASS, 6), (QUARTER, 8), (REARQ, 8)):
            slot[I(q)] = colour
        part[I(DOOR)] = 1
        opened = np.logical_or.reduce([I(np.vstack([q, [[q[-1, 0], -5], [q[0, 0], -5]]])) for q in OPEN])
        r[~I(O) | opened] = -1
        return r, slot, part
    if sheet == "top":
        hood = I(np.vstack([HOOD, [[205.4, -9], [135, -9]]]))
        lid = I(np.vstack([LID, POCKET_IN, LIDR[1:], [[-224.5, -9], [-84, -9]]]))
        area(hood, 1, 0)
        area(I(np.vstack([ROOFR, [(-66, 99), (103, 99)], COWL[::-1]])), 7, 7)
        area(I(np.vstack([COWL, [(100.6, 72)], SHIELD[::-1]])) & (P[:, 0] > 99), 5, 1)
        area(I(SHIELD), 6, 1)
        area(I(GASKET), 2, 1)
        slot[I(PANE)] = 6
        area(lid, 9, 0)
        rear = (P[:, 0] < -73) & (P[:, 0] > -79.5) & (P[:, 1] < 30)
        area(rear, 7, 1)
        area(I(np.vstack([TRENCH, [(-194, HALF)]])), 8, 0)
        slot[I(ENGINE)] = 8
        area(I(LENS), 2, 2)
        slot[I(LED)] = 4
        area(I(VENT), 3, 3)
        area(I(SLOT), 4, 3)
        pocket = I(POCKET)
        front = P[:, 0] > np.interp(P[:, 1], [53.6, 77.4], [-134.4, -138.4])
        area(pocket & front, 10, 1)
        area(pocket & ~front, 11, 1)
        part[hood] = 2
        part[lid & ~pocket] = 3
    elif sheet == "front":
        area(I(np.vstack([MOUTH, [(HALF, 0), (95, 0)]])), 1, 3)
        area(I(np.vstack([LIPT, LIPB[1:], [(95, 16.1)]])), 2, 0)
        area(I(np.vstack([CHIN, [(HALF, 0), (95, 0)]])), 3, 1)
    else:
        area(I(CAVITY), 1, 3)
        area(I(SHELF), 3, 1)
        area(I(CAVITY) & (P[:, 1] > 73) & (r == 1), 2, 1)
        for q in (LAMP, LAMPIN):
            slot[I(q)] = 5
        area(I(np.vstack([UNDER, [(HALF, 0), (95, 0)]])), 5, 1)
    r[~I(O)] = -1
    return r, slot, part


_i = np.argmin(np.linalg.norm(POCKET - [-93, 55.4], axis=1)), np.argmin(np.linalg.norm(POCKET - [-186, 66.6], axis=1))
POCKET_IN = np.vstack([POCKET[_i[0]:], POCKET[:_i[1] + 1]]) if _i[1] < _i[0] else POCKET[_i[0]:_i[1] + 1]
LAM = dict(side={0: 300, 1: 200, 2: 60, 3: 200, 4: 3000, 5: 4000, 6: 60, 7: 200, 8: 30},
           top={0: 300, 1: 1500, 2: 900, 3: 30, 4: 5, 5: 200, 6: 9000, 7: 2000, 8: 300, 9: 300, 10: 60, 11: 100},
           front={0: 100, 1: 60, 2: 20, 3: 100}, rear={0: 100, 1: 60, 2: 20, 3: 40, 5: 100})


def seam_ok(k, P):
    x, z = P.T
    if k == "ST":
        return ~((x < -62) & (x > -100)) | (x < -104)
    if k == "SF":
        return z > 32
    return np.ones(len(P), bool)


def seam_depth(k, P, y):
    """The two upright corners are drawn in both views: the source has a step right on them."""
    if k == "SF":
        return np.interp(P[:, 1], [12.5, 18, 21, 28, 33, 40, 48, 53.5], [85, 82, 78.6, 77.6, 76.8, 76.6, 76, 74.6])
    if k == "SR":
        return np.interp(P[:, 1], [14, 20, 30, 47, 50, 58, 66, 75, 81.5], [88, 86, 85, 84, 84, 84.8, 83.4, 81.8, 82.6])
    if k == "ST":  # the roof rail and the pillar are one fair curve in plan
        m = (P[:, 0] > -58) & (P[:, 0] < 101)
        x = P[m, 0]
        y = y.copy()
        ease = np.clip(np.minimum(x + 58, 101 - x) / 14, 0, 1)
        y[m] += ease * ease * (3 - 2 * ease) * (np.polyval(np.polyfit(x, y[m], 4), x) - y[m])
        from scipy.ndimage import gaussian_filter1d
        y[3:-3] = gaussian_filter1d(y, 5, mode="nearest")[3:-3]
    return y


def wall(sheet, up, down, slot):
    """Colour of the step between two regions. None leaves it open."""
    if sheet == "top" and {up, down} == {7, 8}:
        return 6  # the rear window stands between the roof and the engine bay
    if sheet == "top" and 4 in (up, down):
        return 1  # bonnet slot: a pale wall over the dark floor reads as a black splinter at each end
    if sheet == "top" and 2 in (up, down):
        return 1  # one dark return all round the headlight
    if sheet == "top" and {up, down} == {5, 7}:
        return 7  # foot of the pillar
    return 0 if slot == 0 else 1


def valid(k, X, Z, d, R):
    """Pixels of the sheet that really show the skin."""
    w = np.ones(X.shape, bool)
    if k == "side":
        for h, r, _ in (WF, WR):
            w &= np.hypot(X - h, Z - r) > r + 2.6
        w &= ~((R == 4) & (d < 74.5 - (Z - 88) * 1.0))
        w &= ~((R == 0) & (d < np.interp(Z, [30, 80, 95], [74, 74, 62])))
        w &= ~((X > 45) & (X < 71) & (Z > 71) & (Z < 98))  # mirror foot
        w &= ~((abs(X + 31) < 11) & (abs(Z - 74.4) < 2))  # door handle
        w &= ~((R == 5) & (d < 44)) & ~((R == 7) & (d < 80)) & ~((R == 2) & (d < 70))
    if k == "top":
        w &= ~((R == 6) & (d < np.interp(X, [30, 118], [112.5, 83.5]) - 4.5 * (Z / 70) ** 2 - 3))
        w &= ~((X < -182) & (Z < 9)) & ~((X < -182) & (X > -200) & (Z > 24) & (Z < 48)) & ~((X < -186) & (X > -216) & (Z > 49) & (Z < 61))
        s = np.load("car/seams.npz")["ST"]
        o = np.argsort(s[:, 0])
        w &= ~((R == 7) & ((d < 80) | ((X < 92) & (Z > np.interp(X, s[o, 0], s[o, 1]) - 7))))  # the pillar is drawn: it only joins the roof to the rail
        w &= ~((R == 5) & (d < 72))
    if k == "front":
        w &= ~((R == 1) & ((d > 206) | (d < 150))) & ~((X < 24) & (Z > 22.5) & (Z < 39))
    if k == "rear":
        w &= ~((X < 24) & (Z > 57) & (Z < 71)) & ~((R == 5) & (d < 176)) & ~((R == 1) & (d < 185))
    return w


def settle(k, X, Z, R, Y):
    if k == "side":  # dark return in front of the rear wheel
        Y = np.where(R == 8, 89.0, Y)
        Y = np.where(R == 2, Y - 2.5, Y)  # the corner fin stands clear of the mesh behind it
        x, z = X[0], Z[:, 0]  # the shoulder overhangs the door towards the intake: a short ramp under it that ends above the handle, not a jump
        o = np.argsort(C_SHOULDER[:, 0])
        for i in np.flatnonzero((x > -67) & (x < -10)):
            edge = np.interp(x[i], C_SHOULDER[o, 0], C_SHOULDER[o, 1])
            low = np.flatnonzero((z < edge) & (z > edge - 2.5) & (R[:, i] == 0))
            up = np.flatnonzero((z > edge) & (z < edge + 2) & (R[:, i] == 0))
            if len(low) and len(up):
                Y[low, i] += (Y[up[0], i] - Y[low[-1], i]) * (1 - (edge - z[low]) / 2.5)
    if k == "front":  # the mouth has blades and mesh at many depths: one drawn back wall
        Y = np.where(R == 1, np.interp(X, [0, 45, 58, 68, 74, 82, 95], [203, 203, 200, 193, 187, 180, 178]), Y)
    if k == "rear":  # the shelf of the bumper is hidden from behind: a ramp from the cavity down to the edge
        x, z = X[0], Z[:, 0]
        for i in np.flatnonzero((x > 46) & (x < 82)):
            edge = np.interp(x[i], [46, 57, 82], [54.6, 50.6, 50.6])
            low = np.flatnonzero((z < edge) & (R[:, i] == 0))
            up = np.flatnonzero((z > edge) & (z < 58) & (R[:, i] == 0))
            if len(low) and len(up):
                Y[up, i] = np.interp(z[up], [edge, z[up[-1]]], [Y[low[-1], i], Y[up[-1], i]])
    return Y
