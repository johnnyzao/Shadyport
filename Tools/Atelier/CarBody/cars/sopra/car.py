"""Design lines of the Sopra coupe, in game centimetres. side: (x,z), top: (x,y), front and rear: (y,z). y is positive here; assembly mirrors it."""
import numpy as np
from draw import *

A = lambda *q: np.array(q, float)
HALF = -3.0  # closed areas run past the centre line, so their edge never lies on it
RECT = dict(side=(-226.0, 8.0, 0.5, 880, 260), top=(-226.0, 0.0, 0.5, 906, 176), front=(0.0, 10.0, 0.5, 184, 136), rear=(0.0, 12.0, 0.5, 184, 184))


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
    """Point of a line at a given horizontal position."""
    o = np.argsort(q[:, 0])
    return np.array([x, np.interp(x, q[o, 0], q[o, 1])])


def between(q, a, b):
    """The part of a line between two horizontal positions, ends included, in the order a to b."""
    o = np.argsort(q[:, 0])
    m = q[o][(q[o, 0] > min(a, b)) & (q[o, 0] < max(a, b))]
    out = np.vstack([at(q, min(a, b)), m, at(q, max(a, b))])
    return out if a < b else out[::-1]


# ---------------------------------------------------------------- seams between sheets
# ST: rear edge of the headlamp, wing shoulder, windscreen pillar, roof rail, rear pillar and rear haunch
ST = spline(A((192, 54.5), (190.1, 58.4), (188, 61.7), (184.8, 64.4), (180, 66.9), (174, 69.4), (166, 72), (158, 74.4), (150, 76.6), (140, 78.6), (130, 79.9), (118, 80.8), (106, 81.5), (94, 82), (82, 82.5), (72, 83),
                (64, 83.9), (58, 85.5), (53, 87.8), (46, 92.4), (38, 97.6), (26, 105), (14, 112.3), (5, 116.7), (-5, 120.1), (-15, 121.8), (-30, 122.5), (-45, 122.1), (-55, 121), (-65, 119.3), (-75, 116.9), (-85, 113.7), (-92, 110.9),
                (-98, 108.2), (-105, 104.6), (-112, 100.4), (-118, 96.2), (-124, 92.2), (-131, 89.1), (-139, 87.1), (-150, 85.4), (-162, 83.4), (-174, 81.2), (-185, 79.8), (-193, 79.6), (-200.5, 80.2)))
SF = spline(A((192, 54.5), (195, 53.2), (197.2, 51), (198.3, 47.5), (198.6, 43.5), (198.3, 39.5), (197, 35.5), (195, 31.6), (193, 28), (191.5, 24.4), (190.5, 21)), 2.)[::-1]
SR = spline(A((-200.5, 80.2), (-203, 77.6), (-205.4, 74.2), (-207.1, 70), (-208.2, 65), (-208.6, 58), (-208, 51), (-207.2, 45.5), (-207.6, 40.5), (-208.2, 37), (-206.8, 33.4), (-204, 30.2), (-200, 27.6)), 2.)
# TF: front edge of the bonnet, then round the inner and the lower edge of the headlamp
TFL = spline(A((74.7, 54.5), (70, 53.9), (60, 53.4), (50, 53.2), (40, 53.2), (35.6, 53.7), (32.9, 54.9), (31.8, 56.9), (32, 59.2), (32.7, 61.4), (33.6, 63.7)), 1.5)
TF = join(TFL, spline(A((33.6, 63.7), (28, 64.2), (20, 64.6), (10, 64.8), (0, 64.8)), 3.))
TR = spline(A((71.9, 82.8), (70.2, 85.4), (67.2, 87.9), (62, 90), (55, 92.2), (46, 94.3), (34, 96.1), (20, 97.2), (0, 97.6)), 2.)
SEAM = dict(ST=("side", ST), SF=("side", SF), SR=("side", SR), TF=("front", TF), TR=("rear", TR))
ENDS = dict(TF=("ST", 0), TR=("ST", -1))
NARROW = True
EXACT_SEAM = True
SEAM_FIXED = ("TF", "TR", "ST")  # bonnet and boot shut lines run on or cross these
SEAM_SMOOTH = dict(ST=6, TF=4, TR=6, SF=5, SR=4)

# ---------------------------------------------------------------- side
AXLES = (130.5, -124.5)  # 255 apart as in the real car
RADIUS = 31.8
WF, WR = (131.0, 29.0, 36.6), (-125.6, 29.0, 36.4)
OPEN = [join(A((w[0] + w[2], 0), (w[0] + w[2], w[1])), arc(*w, 0, 180), A((w[0] - w[2], w[1]), (w[0] - w[2], 0))) for w in (WF, WR)]
UP = spline(A((52.4, 85.2), (45, 90.4), (38, 95.1), (26, 102.9), (14, 110.6), (5, 114.9), (-5, 118.0), (-15, 119.6), (-30, 120.2), (-45, 119.7), (-55, 118.5), (-65, 116.6), (-75, 113.7), (-85, 109.8), (-92, 106.4)))
DLO_REAR = spline(A((-92, 106.4), (-96.6, 103.2), (-98.4, 99.8), (-97.4, 96.2), (-93.6, 92.8), (-87.6, 90.4), (-80, 89.3)), 1.5)
BELT = spline(A((-80, 89.3), (-65, 88.7), (-48, 88.3), (-30, 87.8), (-10, 87.2), (10, 86.6), (28, 85.8), (42, 85.3), (52.4, 85.2)))
DLO = join(UP, DLO_REAR, BELT)[:-1]
SPLIT_UP = join(at(BELT, -64.4)[None], at(UP, -63.4)[None])
FRONT = spline(A((52.4, 85.2), (57, 83.9), (61.4, 80.6), (64.6, 76), (66.9, 70), (68.2, 63), (68.7, 56), (68.2, 48), (66.8, 41), (64.8, 34.6), (62.8, 30.4), (60.4, 28.7), tuple(at(A((95, 27.2), (-52, 31.1)), 57))))
VALLEY = A((95, 27.2), (-52, 31.1))  # where the door ends over the side skirt
LOW = np.vstack([at(VALLEY, 57), VALLEY[1]])
BACK = spline(A((-52, 31.1), (-56, 31.9), (-59.4, 34.8), (-62.6, 40.2), (-65.6, 47), (-68.4, 54.6), (-70.6, 62), (-71.8, 69), (-71.6, 75.4), (-69.8, 81), (-67, 85.4), tuple(at(BELT, -64.4))))
DOOR = join(between(UP, 52.4, -63.4), SPLIT_UP[::-1], BACK[::-1], LOW[::-1], FRONT[::-1])[:-1]
GLASS = soft(join(between(UP, 41, -59.6) - [0, 2.9], between(BELT, -60.8, 45) + [0, 2.2]), 1.2, True, 3)
QUARTER = soft(A((-67.8, 112.7), (-74, 110.8), (-81, 108), (-87, 104.8), (-91.8, 101.3), (-93.2, 98.4), (-91.4, 95.2), (-87, 92.9), (-81, 92), (-68.6, 91.7)), 2.2, True, 4)
HANDLE = soft(A((-38.4, 70.6), (-63.6, 70.8), (-63.6, 77.6), (-38.4, 77.4)), 3.2, True, 5)
# hole of the brake duct in front of the rear wheel
DUCT = np.stack([-73.0 + 4.2 * np.cos(np.linspace(0, 2 * np.pi, 25)[:-1]) + .10 * 6.4 * np.sin(np.linspace(0, 2 * np.pi, 25)[:-1]), 41.4 + 6.4 * np.sin(np.linspace(0, 2 * np.pi, 25)[:-1])], 1)
BOTTOM = A((-200, 27.6), (-190, 24), (-180, 20.6), (-172, 18.6), (-167, 18.4), (-162, 21.2), (-150, 11), (-100, 11), (-89.2, 13.6), (-70, 14.2), (-50, 14.8), (-25, 15.7), (0, 16), (20, 15.5), (40, 14.8), (60, 14.4), (84, 14.2), (90.8, 14.9), (94.4, 18.4), (104, 9.5), (156, 9.5), (167.6, 21), (178, 21), (190.5, 21))
C_SILL = spline(A((94.3, 26.0), (60, 26.4), (30, 26.7), (0, 27.4), (-25, 28.2), (-44, 28.8), (-56, 28.9)))  # edge of the side skirt; the door ends in the valley above it

# ---------------------------------------------------------------- top
J = (187.9, 68.2)  # bonnet, wing and headlamp meet here
LAMPA = spline(A((208.6, 31.4), (206.2, 33.7), (201.4, 37.8), (197.4, 43.4), (194.2, 50.4), (191.4, 58.4), (189.2, 64.4), J), 2.)
LAMPB = spline(A(J, (187.2, 70.8), (187.3, 73), (188.4, 75.4), (190, 78)), 1.5)
HOODS = spline(A(J, (180, 69.5), (170, 71.2), (158, 73.2), (146, 74.8), (132, 75.8), (116, 76.1), (100, 75.8), (88, 75), (76, 73.2), (67.6, 70.9)))
HOODR = join(A((88.4, HALF), (88.4, 0)), spline(A((88.4, 0), (87.9, 14), (86.3, 28), (83.6, 41), (79.6, 53), (74.4, 63), (67.6, 70.9))))
SCREEN = join(A((67.6, 70.9), (64.4, 72.6)), spline(A((64.4, 72.6), (60.4, 73.9), (56.6, 74.2), (50, 71.8), (40, 68.0), (30, 64.0), (20, 59.8), (12.4, 56.2))), soft(A((12.4, 56.2), (5.0, 53.4), (5.8, 42)), 3.4), spline(A((5.8, 42), (7, 28), (8.4, 14), (9, 0))), A((9, 0), (9, HALF)))
GLASSB = join(A((76, HALF), (76, 0)), spline(A((76, 0), (75.5, 14), (73.9, 28), (71.2, 41), (67.2, 54), (62.4, 65.6), (57.6, 75.4))))
PANE = join(A((72.6, HALF), (72.6, 0)), soft(join(spline(A((72.6, 0), (72.1, 14), (70.5, 27.6), (67.8, 40.4), (63.8, 53), (59.6, 63.6), (57, 69.4))), spline(A((57, 69.4), (46, 66.2), (32, 61.6), (10.6, 52.4))), spline(A((10.6, 52.4), (9.6, 42), (11, 26), (12.4, 0)))), 2.5), A((12.4, 0), (12.4, HALF)))
RWIN = join(A((-89.4, HALF), (-89.4, 0)), spline(A((-89.4, 0), (-89.8, 20), (-90.6, 36))), soft(A((-90.6, 36), (-91.6, 47.6), (-103, 51)), 5), spline(A((-103, 51), (-112, 52.8), (-122, 54), (-132, 54.5), (-141, 54.1), (-149, 52.4), (-156, 49), (-162.4, 43.4), (-168, 35.6), (-172.6, 26), (-175.6, 14), (-176.6, 0))), A((-176.6, 0), (-176.6, HALF)))
RPANE = join(A((-92.8, HALF), (-92.8, 0)), spline(A((-92.8, 0), (-93.2, 20), (-94, 34))), soft(A((-94, 34), (-95, 44.6), (-105, 47.8)), 4), spline(A((-105, 47.8), (-114, 49.6), (-124, 50.7), (-133, 51), (-141, 50.5), (-148, 48.8), (-154, 45.8), (-159.6, 40.8), (-164.8, 33.4), (-169.2, 24), (-172, 12.6), (-172.9, 0))), A((-172.9, 0), (-172.9, HALF)))
BOOTF = join(A((-80.8, HALF), (-80.8, 0)), spline(A((-80.8, 0), (-81, 18), (-81.4, 34), (-82.4, 43), (-84.8, 49.6), (-89.4, 54.8), (-96, 58.6), (-105, 62.1), (-115, 64.7), (-126, 66.4), (-140, 67.8), (-155, 68.4), (-172, 68.8), (-188, 68.6), (-197, 67.8), (-203, 67.2))), A((-203, 67.2), (-236, 67.2)))
C_HOOD = spline(A((91, 49.4), (110, 49.6), (130, 48.4), (150, 46.8), (166, 45), (180, 42.4), (190, 39.6)))

# ---------------------------------------------------------------- front
MOUTH = join(A((HALF, 27.1), (34, 27.1)), soft(A((34, 27.1), (40.6, 27.4), (41, 39.8), (35, 40)), 2.6), A((35, 40), (HALF, 40)))
VENT = soft(A((54.4, 29.6), (55.6, 28.7), (60, 29.4), (65, 31.5), (68.4, 35), (70.3, 39), (71.6, 43), (71.6, 45.8), (69, 46.6), (64, 46.5), (58, 45.8), (54.6, 44.4), (53.6, 41.8), (54.5, 39)), 1.0, True, 3)
FBOT = A((75.4, 21), (60, 21), (45, 21), (30, 21), (15, 21), (0, 21))
C_LEDGE = spline(A((HALF, 47.6), (20, 47.8), (40, 48), (60, 48.6), (74.0, 49.4)))

# ---------------------------------------------------------------- rear
LAMPT = spline(A((19, 80.5), (19.8, 82.4), (21.8, 84.4), (24.8, 85.7), (29, 86.1), (42, 86.1), (54, 85.9), (60, 85.6), (63.4, 84.9)), 2.)
LAMPU = spline(A((63.4, 84.9), (66.4, 83.1), (68.4, 80.8), (69.3, 78.4), (68.9, 76), (67, 74.2), (63.6, 73.5), (54, 73.5), (40, 73.6), (28, 73.7), (22.4, 73.8), (19.6, 74.9), (18.6, 77.2), (19, 80.5)), 2.)
LAMP = join(LAMPT, LAMPU)[:-1]
LIDLOW = A((HALF, 80.5), (19, 80.5))
BOOTR = join(A((67.2, 110), (67.2, 87.6)), spline(A((67.2, 87.6), (66, 86.2), (63.4, 84.9)), 1.))
RECESS = join(A((HALF, 50.8), (26, 50.8)), soft(A((26, 50.8), (31.4, 50.8), (32, 65.4), (26, 65.4)), 1.8), A((26, 65.4), (HALF, 65.4)))
RBOT = A((72.6, 27.6), (66, 27.5), (55, 27.5), (40, 27.6), (25, 27.8), (12, 28), (0, 28.1))
C_RIDGE = spline(A((HALF, 71.0), (40, 70.9), (60, 70.4), (71.6, 69.6)))
C_FOOT = spline(A((HALF, 36.6), (40, 36.6), (60, 36.8), (71.8, 37)))

CRE = dict(side=[C_SILL, VALLEY], top=[C_HOOD], front=[C_LEDGE], rear=[C_FOOT])
GRID = 0.85
SHOULDER = spline(A((180, 73), (170, 75.4), (160, 77), (148, 77.9), (132, 78.2), (116, 78.2), (100, 78.1), (84, 77.8), (72, 77.4)))
GUIDES = dict(side=[(between(C_SILL, a, b) + [0, d], 8) for d in (-1.8,) for a, b in ((92, -56),)] + [(between(ST, a, b) - [0, d], 7) for a, b, d in ((172, 66, 2), (-136, -190, 2))] + [(A((165.4, 54.6), (175, 54.2), (188, 53.8)), 6), (np.vstack([at(VALLEY, x) for x in (54, -50)]) + [0, 2.0], 9)],
              top=[(between(C_HOOD, 93, 188) + [0, d], 7) for d in (-1.8, 1.8)] + [(SHOULDER, 7)],
              front=[(np.array([(y, z0 + .0009 * y * y * k) for y in (HALF, 14, 28, 42, 56, 68)], float), 6) for z0, k in ((51.6, 0), (45.4, 1))] + [(A((HALF, 60.6), (12, 60.5), (24, 60.1), (30, 59.6)), 6), (A((HALF, 56), (14, 56), (28, 55.6)), 6), (A((HALF, 24.4), (30, 24.4), (56, 24.8), (73.6, 25.2)), 7)],
              rear=[(between(C_RIDGE, HALF, 70) + [0, d], 7) for d in (-1.6, 0, 1.4)] + [(between(C_FOOT, HALF, 70.6) + [0, d], 7) for d in (-1.7, 1.7)] + [(A((HALF, 76.6), (9, 76.6), (17, 76.6)), 5)])
LINES = dict(side=[(OPEN[0], 5), (OPEN[1], 5), (SPLIT_UP, 7), (FRONT, 7), (LOW, 9), (BACK, 7), *GUIDES["side"]],
             top=[(LAMPA, 3.5), (LAMPB, 2.5), (HOODS, 7), (HOODR, 7), (SCREEN, 7), (GLASSB, 8), (PANE, 8), (RWIN, 7), (RPANE, 8), (BOOTF, 7), *GUIDES["top"]],
             front=[(MOUTH, 7), *GUIDES["front"]],
             rear=[(BOOTR, 6), (LAMPT, 5), (LAMPU, 5), (LIDLOW, 7), (RECESS, 6), *GUIDES["rear"]])
LOOPS = dict(side=[(DLO, 7), (GLASS, 7), (QUARTER, 6), (HANDLE, 5), (DUCT, 4)], top=[], front=[(VENT, 5)], rear=[])
CUT = dict(side=[SPLIT_UP, FRONT, LOW, BACK], top=[HOODS, HOODR, BOOTF], front=[TF], rear=[BOOTR, LIDLOW])


def preview():
    return [(k, np.vstack([q, q[:1]]) if c else q) for k in LINES for c, L in ((0, LINES[k]), (1, LOOPS[k])) for q, _ in L] + [("side", BOTTOM), ("side", ST), ("side", SF), ("side", SR), ("front", TF), ("front", FBOT), ("rear", TR), ("rear", RBOT)] + [(k, q) for k in CRE for q in CRE[k]]


def shut(lod):
    return [SPLIT_UP, FRONT, LOW, BACK, HOODS, HOODR, BOOTF, BOOTR, LAMPA, LAMPT, LIDLOW] + [DLO, OPEN[0], OPEN[1]] * (lod < 2)


def outline(S, sheet):
    h, v, *_ = AX[sheet]
    q = lambda k: S[k][:, [h, v]]
    if sheet == "side":
        return np.vstack([q("SF"), q("ST")[1:], q("SR")[1:], BOTTOM[1:-1]])
    if sheet == "top":
        return np.vstack([q("ST")[::-1], q("TF")[1:], q("TR")[::-1][:-1]])
    if sheet == "front":
        return np.vstack([q("SF")[::-1], FBOT[1:], q("TF")[::-1][:-1]])
    return np.vstack([q("SR"), RBOT[1:], q("TR")[::-1][:-1]])


# slots: 0 paint, 1 trim, 2 clear headlamp, 3 mesh black, 4 amber, 5 ruby, 6 window
LID = np.vstack([LIDLOW, LAMPT[1:], BOOTR[::-1][1:], [(HALF, 110)]])
HOOD = np.vstack([LAMPA, HOODS[1:], HOODR[::-1][1:], [(240, HALF), (240, 31.4)]])
HEADLAMP = np.vstack([LAMPA, LAMPB[1:], [(200, 92), (240, 92), (240, 31.4)]])


def classify(sheet, P, O):
    """Region, slot and part per point. Regions are smooth surfaces; a slot is only a colour on them. Parts: body door hood boot."""
    n = len(P)
    r, slot, part = np.zeros(n, int), np.zeros(n, int), np.zeros(n, int)
    I = lambda Q: inside(P, Q)

    def area(mask, region, colour):
        r[mask] = region
        slot[mask] = colour

    if sheet == "side":
        area(I(DLO), 1, 1)
        for q in (GLASS, QUARTER):
            slot[I(q)] = 6
        area(I(HANDLE), 2, 0)
        area(I(DUCT), 3, 3)
        part[I(DOOR)] = 1
        opened = np.logical_or.reduce([I(np.vstack([q, [[q[-1, 0], -5], [q[0, 0], -5]]])) for q in OPEN])
        r[~I(O) | opened] = -1
        return r, slot, part
    if sheet == "top":
        hood = I(HOOD)
        lid = I(np.vstack([BOOTF, [(-236, HALF)]]))
        area(I(HEADLAMP) & ~hood, 4, 2)
        area(hood, 1, 0)
        glass = I(np.vstack([SCREEN, [(120, HALF), (120, 70.9)]])) & ~hood & (P[:, 0] < np.interp(P[:, 1], HOODR[:, 1], HOODR[:, 0]))
        behind = P[:, 0] < np.interp(P[:, 1], GLASSB[:, 1], GLASSB[:, 0])
        area(glass & behind, 3, 1)
        area(glass & ~behind, 2, 1)
        slot[I(PANE)] = 6
        area(lid, 6, 0)
        area(I(RWIN), 5, 1)
        slot[I(RPANE)] = 6
        part[hood] = 2
        part[lid] = 3
    elif sheet == "front":
        area(I(MOUTH), 1, 3)
        area(I(VENT), 2, 3)
    else:
        lid = I(LID)
        area(I(LAMP), 1, 1)
        area(I(RECESS), 5, 0)
        area(lid, 3, 0)
        part[lid] = 3
    r[~I(O)] = -1
    return r, slot, part


LAM = dict(side={0: 140, 1: 3000, 2: 60, 3: 60}, top={0: 300, 1: 500, 2: 200, 3: 9000, 4: 60, 5: 3000, 6: 500},
           front={0: 40, 1: 100, 2: 100}, rear={0: 40, 1: 1500, 3: 300, 5: 200})


def seam_ok(k, P):
    x, z = P.T
    if k == "SF":
        return z > 22.4
    if k == "SR":
        return z > 28.6
    if k == "ST":
        return ~((x < -156) & (z > 88))
    if k == "TR":
        return ~((x > 55) & (x < 69.5))
    return np.ones(len(P), bool)


def seam_depth(k, P, y):
    if k == "ST":
        # windscreen pillar: the sheets see it too steeply there, so the edge takes the measured half width
        x = P[:, 0]
        pin = np.interp(x, [-4, 2, 8, 14, 20, 25, 30, 36, 45, 50], [52.4, 54.6, 57, 59.4, 61.9, 64, 66.1, 68.6, 71.9, 73.8])
        f = np.clip((x + 10) / 8, 0, 1) * np.clip((58 - x) / 8, 0, 1)
        y = y * (1 - f) + pin * f
        # the rail from the wing to the haunch is one fair curve in plan
        from scipy.ndimage import gaussian_filter1d
        f = np.clip((P[:, 0] + 170) / 12, 0, 1) * (P[:, 0] < 176)  # not over the tight corner at the tail
        y = y * (1 - f) + gaussian_filter1d(y, 15, mode="nearest") * f
    return y


def wall(sheet, up, down, slot):
    """Colour of the step between two regions."""
    if sheet == "rear" and 1 in (up, down) or sheet == "top" and 4 in (up, down):
        return 1  # one dark return round the lamps
    if sheet == "front" and 2 in (up, down):
        return 1
    if sheet == "side" and 3 in (up, down):
        return 3
    return 0 if slot == 0 else 1


def valid(k, X, Z, d, R):
    """Pixels of the sheet that really show the skin."""
    w = np.ones(X.shape, bool)
    if k == "side":
        for h, r, q in (WF, WR):
            w &= np.hypot(X - h, Z - r) > q + 1.6
        w &= ~((X > 18) & (X < 47) & (Z > 79) & (Z < 101.5) & ((d > 74) | (Z < 93)))  # mirror and the tip behind it
        w &= ~((R == 0) & (X > -179.5) & (X < -156) & (Z > 63.6) & (Z < 80) & (np.maximum(abs(X + 167.6) - 8.6, abs(Z - 71.7) - 5.8) > 0))  # groove of the fuel flap
        w &= ~((abs(X - 173) < 9.5) & (abs(Z - 45.7) < 4.8)) & ~((abs(X + 187.2) < 10) & (abs(Z - 53) < 5)) & (np.hypot(X - 80, Z - 69) > 4.4)  # side lamps
        w &= ~((R == 0) & (Z < 60) & (d < 72)) & ~((R == 0) & (X < 170) & (d < np.interp(Z, [30, 78, 90, 100, 124], [72, 68, 60, 54, 44])))
        up = lambda q: np.interp(X, q[::-1, 0], q[::-1, 1])
        w &= ~((X > -56) & (X < 95) & (Z > up(C_SILL) - .2) & (Z < up(VALLEY) + .9))
        w &= ~((R == 0) & (X < -156) & (Z > 86)) & (R != 2) & (R != 1)
    if k == "top":
        w &= ~((R == 3) & (X > 56) & (Z < 72)) & ~((R == 5) & (((X > -149) & (X < -108) & (Z > 43)) | ((X < -132) & (abs(Z - np.interp(X, [-172, -136], [27.6, 43])) < 4))))  # wipers
        w &= ~((X < -155) & (Z > 53) & (Z < 71)) & ~((R == 6) & (X < -206))  # wing feet
        w &= ~((R == 0) & (X < 56) & (d < 80)) & ~((R == 6) & (d < 88)) & ~((R == 1) & (d < 58)) & ~((R == 0) & (X > -100) & (X < 50) & (d < np.interp(X, [-100, -60, 0, 40, 50], [96, 110, 108, 92, 80])))
    if k == "front":
        w &= ~((R == 0) & (d < 172))
    if k == "rear":
        w &= ~((R == 0) & (d < 178)) & ~((R == 3) & (d < 198)) & ~((R == 0) & (np.hypot(X - 54.4, Z - 27.6) < 11.6)) & ~((R == 3) & (X < 20) & (abs(Z - 92.4) < 2.6)) & ~((R == 3) & (X > 52) & (Z > 88))
    return w


NOSE = lambda y: np.interp(y, [0, 10, 20, 28, 34, 40, 46, 52, 58, 64, 68, 72, 75, 78, 80, 82, 84], [225, 224.7, 224.1, 223.4, 222.6, 221.5, 219.7, 217.3, 214.0, 209.6, 205.8, 201.2, 197.6, 193.6, 191, 187.8, 183.7])


def settle(k, X, Z, R, Y):
    """Recessed floors and the glass of the doors are drawn: the source has open windows there."""
    if k == "side":
        from scipy.ndimage import gaussian_filter1d
        n = X.shape[1]
        col = np.flatnonzero((R == 1).any(0))
        tip = np.argmin(DLO_REAR[:, 0])
        lift = lambda *q: np.interp(X[0], *np.vstack(sorted(map(tuple, np.vstack(q)))).T)
        z1, z0 = lift(UP, DLO_REAR[:tip + 1]), lift(DLO_REAR[tip:], BELT)
        a0, b0, h = RECT["side"][:3]
        skin = lambda z: np.array([np.interp(v, Z[ok, i], Y[ok, i]) if (ok := (R[:, i] == 0) & np.isfinite(Y[:, i])).any() else np.nan for i, v in enumerate(z)])
        lo, hi = skin(z0 - 1), skin(z1 + 1)
        s = slice(col[0], col[-1] + 1)
        lo[s], hi[s] = gaussian_filter1d(lo[s], 12, mode="nearest"), gaussian_filter1d(hi[s], 12, mode="nearest")
        span = np.maximum(z1 - z0, 1)
        t = ((Z - z0) / span).clip(0, 1)
        k_ = np.clip(span / 14, 0, 1)  # at the two tips the pane is flush
        glass = lo - 1.5 * k_ + (hi - .3 - lo + 1.5 * k_) * t + .9 * k_ * 4 * t * (1 - t)
        Y = np.where(R == 1, glass, Y)
        Y = np.where(R == 2, 86.6 - (Z - 70) * .36 - 2.4, Y)
        up = lambda q: np.interp(X[0], q[::-1, 0], q[::-1, 1])
        c, v = up(C_SILL), up(VALLEY)  # underside of the door over the skirt
        for i in np.flatnonzero((X[0] > -58) & (X[0] < 94)):
            y0, y1 = (np.interp(q, Z[:, i], Y[:, i]) for q in (c[i] - .6, v[i] + .3))
            j = (Z[:, i] > c[i] - .05) & (Z[:, i] < v[i] + .05)
            f = np.clip((X[0, i] + 58) / 6, 0, 1)
            Y[j, i] = Y[j, i] * (1 - f) + f * np.interp(Z[j, i], [c[i], v[i]], [y0, y1])
        Y = np.where(R == 3, 81.4 + np.clip(-72 - X, 0, 6) * .1, Y)
    if k == "top":  # plain slope from the bonnet to the glass, without wipers
        for j in range(R.shape[0]):
            i = np.flatnonzero(R[j] == 2)
            if len(i) > 2 and i[0] > 4 and i[-1] < R.shape[1] - 5:
                lo, hi = Y[j, i[0] - 2], Y[j, i[-1] + 2]
                Y[j, i] = np.interp(i, [i[0], i[-1]], [lo - .3, min(hi - 1.4, lo - .1)])
        Y = np.where(R == 4, Y, Y)
    if k == "front":
        n = NOSE(X)
        Y = np.where(R == 1, n - np.interp(X, [0, 36, 41], [20, 19, 16]), Y)
        Y = np.where(R == 2, n - np.interp(X, [54, 60, 66, 70, 72], [16, 15, 12, 7, 5]), Y)
    if k == "rear":
        Y = np.where(R == 5, 217.7 - .0009 * X * X, Y)
    return Y
