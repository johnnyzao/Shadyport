"""Design lines of the rear-engined Rennard coupe, in game centimetres. side: (x,z), top: (x,y), front and rear: (y,z). y is positive here; assembly mirrors it."""
import numpy as np
from draw import *

A = lambda *q: np.array(q, float)
HALF = -3.0  # closed areas run past the centre line, so their edge never lies on it
RECT = dict(side=(-226.0, 6.0, 0.5, 880, 260), top=(-226.0, 0.0, 0.5, 906, 190), front=(0.0, 10.0, 0.5, 186, 100), rear=(0.0, 12.0, 0.5, 192, 164))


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
# ST: under the outer edge of the headlamp, front wing, windscreen pillar, roof rail, down behind the quarter window, crest of the haunch
ST = spline(A((184, 54.5), (181, 56.6), (177, 58.4), (172.5, 60.2), (168, 62.6), (163.5, 66), (159, 69.6), (154.5, 73), (150, 75.6), (143, 78), (135, 79.4), (125, 80.4), (112, 81), (100, 81.6), (90, 82.4), (82, 83.4), (75, 85),
                (69, 86.8), (64, 88.6), (59, 90.9), (54.5, 93.4), (50, 95.9), (40, 101.3), (30, 106.5), (20, 111.8), (10, 117), (0, 120.8), (-10, 122.9), (-22, 124), (-40, 123.7), (-60, 122.1), (-75, 120), (-90, 117), (-100, 114.4), (-110, 111.1), (-115, 109.1), (-120, 106.4), (-125, 102.6), (-130, 96.5), (-135, 92.1), (-140, 91.3), (-145, 90.2), (-150, 88.7), (-155, 86.8), (-160, 84.6), (-165, 83.0), (-170, 82.0), (-176.5, 80.8)))
SF = spline(A((184, 54.5), (182, 51), (180.3, 47), (179.6, 42), (179.4, 34), (179.6, 27), (180.6, 22), (183, 18.4), (186, 16)), 2.)[::-1]
SR = spline(A((-176.5, 80.8), (-176.2, 78), (-176.6, 73), (-178.4, 66), (-179.4, 58), (-179, 50), (-177.8, 44), (-176.8, 38), (-176, 30), (-175.6, 23), (-175.5, 18)), 2.)
TF = spline(A((77.4, 53.4), (73, 52.2), (66, 51.5), (55, 51.2), (40, 51.2), (20, 51.3), (0, 51.3)), 3.)
TR = spline(A((75, 80.2), (70, 80.9), (66, 81.4), (60, 81.9), (52, 82.7), (47, 83.6), (40, 84.3), (25, 84.7), (0, 84.8)), 2.)
SEAM = dict(ST=("side", ST), SF=("side", SF), SR=("side", SR), TF=("front", TF), TR=("rear", TR))
ENDS = dict(TF=("ST", 0), TR=("ST", -1))
NARROW = True
EXACT_SEAM = True
SEAM_FIXED = ("TF", "TR", "ST")  # the engine cover ends on TR, doors and bonnet reach ST
SEAM_SMOOTH = dict(ST=6, TF=5, TR=6, SF=5, SR=5)

# ---------------------------------------------------------------- side
AXLES = (122.2, -122.8)  # 245 apart as in the real car
RADII = (34.35, 36.1)  # 255/35 R20 in front, 315/30 R21 behind
WF, WR = (122.6, 35.4, 37.6), (-123.8, 36.6, 38.4)
OPEN = [join(A((w[0] + w[2], 0), (w[0] + w[2], w[1])), arc(*w, 0, 180), A((w[0] - w[2], w[1]), (w[0] - w[2], 0))) for w in (WF, WR)]
UP = spline(A((52.6, 89.5), (46, 92.2), (40, 95.5), (30, 101.3), (20, 107.1), (10, 112.6), (0, 116.9), (-10, 119), (-25, 119.8), (-40, 119.2), (-55, 117.6), (-70, 115), (-85, 111.8), (-100, 108.2), (-110, 105.3)))
DLO_REAR = spline(A((-110, 105.3), (-116, 102.9), (-119.6, 100.6), (-120.4, 98.6), (-118.4, 96.9), (-113, 95.4), (-105, 94.2)), 1.5)
BELT = spline(A((-105, 94.2), (-90, 93), (-70, 92), (-45, 91), (-20, 90.4), (0, 90), (20, 89.7), (40, 89.5), (52.6, 89.5)))
DLO = join(UP, DLO_REAR, BELT)[:-1]
SPLIT_UP = join(at(BELT, -55.4)[None], at(UP, -61.6)[None])
FRONT = spline(A((52.6, 89.5), (57.4, 88.7), (61.6, 86.4), (65.4, 82.4), (68.4, 77), (70.4, 70), (71.5, 62), (71.8, 54), (71.6, 46), (71, 38), (70.2, 31), (68.8, 26.9), (66, 25.5)), 2.5)
LOW = spline(A((66, 25.5), (40, 25.5), (15, 25.9), (0, 26.4), (-15, 27.3), (-24, 28.6)))
BACK = spline(A((-24, 28.6), (-30, 30.1), (-35.4, 32.3), (-40.6, 35.7), (-45.6, 40.6), (-50.4, 47.4), (-54.4, 55.6), (-57.4, 64.6), (-59, 73), (-59.2, 79), (-58.2, 85), tuple(at(BELT, -55.4))))
DOOR = join(between(UP, 52.6, -61.6), SPLIT_UP[::-1], BACK[::-1], LOW[::-1], FRONT[::-1])[:-1]
GLASS = soft(join(between(UP, 41, -54.4) - [0, 1.8], between(BELT, -48, 44.6) + [0, 1.4]), 1.2, True, 3)
QUARTER = soft(A((-72.4, 109.6), (-84, 107.4), (-95, 104.8), (-104, 102.2), (-107.4, 99.6), (-105, 97.2), (-96, 96.1), (-84, 95.3), (-70.4, 94.6)), 2.0, True, 4)
HANDLE = soft(A((-31, 68.4), (-52, 68.4), (-52.4, 74.6), (-31.4, 74.6)), 2.8, True, 5)
DUCT = soft(A((-71.2, 57.0), (-72.4, 61), (-76, 68), (-80, 75), (-83.4, 79.4), (-88, 81.8), (-92.4, 81.6), (-94, 78.8), (-92.6, 74.6), (-88, 68.6), (-83.6, 62.6), (-79, 58), (-74.4, 55.6)), 1.4, True, 3)
SKIRT = spline(A((87, 17.0), (60, 17.0), (30, 17.1), (0, 17.3), (-40, 17.7), (-90, 18.2)))  # painted sill above, black side skirt below
FLARE = spline(A((158, 32.4), (166, 32.1), (171, 31.1), (174.4, 29.2), (177, 26.6), (179.7, 24.2)), 2.)  # carbon corner of the front bumper
FOOT = A((-158, 22.2), (-176, 22.8))
LAMPSU = spline(A((-164.8, 77.9), (-170, 78.2), (-176.3, 78.6)))
LAMPSD = spline(A((-164.8, 77.9), (-168.4, 75.3), (-172.4, 73.1), (-176.8, 71.6)), 2.)
BOTTOM = A((-175.5, 18), (-169, 17.2), (-163.8, 16.6), (-160, 18.6), (-150, 9), (-96, 9), (-87.8, 15), (-84, 12.8), (-40, 12.6), (0, 12.6), (40, 12.6), (83, 12.5), (86.6, 15), (96, 8), (150, 8), (158.8, 15.4), (161.6, 12.9), (170, 13), (179, 14), (186, 16))

# ---------------------------------------------------------------- top
CORNER = (78.6, 65.0)  # bonnet, wing and windscreen meet here
HOODS = spline(A(CORNER, (90, 64), (105, 62), (120, 59.9), (135, 57.8), (150, 55.2), (165, 51.6), (180, 47.5), (195, 43.1), (205, 40), (208.6, 38.6)))
HOODF = join(soft(A((208.6, 38.6), (212.4, 37.2), (214.2, 30)), 3), spline(A((214.2, 30), (215.6, 20), (216.5, 10), (216.8, 0))), A((216.8, 0), (216.8, HALF)))
HOODR = join(A((101.6, HALF), (101.6, 0)), spline(A((101.6, 0), (101.1, 12), (99.7, 24), (97.4, 34), (94, 43), (89.6, 51), (84.6, 58.4), CORNER)))
SCREEN = join(spline(A(CORNER, (74.8, 68), (70.6, 70), (66, 70.4), (60, 69.7), (50, 67.6), (40, 64.8), (30, 61.8), (22.4, 59.2)), 2.5), soft(A((22.4, 59.2), (16.6, 57.2), (16.2, 51.4)), 3.4), spline(A((16.2, 51.4), (17.6, 42), (19.4, 28), (20.6, 14), (21, 0))), A((21, 0), (21, HALF)))
GLASSB = join(A((93.8, HALF), (93.8, 0)), spline(A((93.8, 0), (93.2, 12), (91.7, 24), (89.4, 34), (86.2, 43.6), (82, 53), (77.4, 61.4), (72.4, 69.4))))
PANE = join(A((86.6, HALF), (86.6, 0)), soft(join(spline(A((86.6, 0), (86, 12), (84.2, 24), (81.2, 34.6), (77, 45), (71.6, 55), (66, 63.6), (63.6, 66.8))), spline(A((63.6, 66.8), (50, 64), (38, 60.4), (21.4, 54.6))), spline(A((21.4, 54.6), (22, 40), (24, 22), (25, 0)))), 2.5), A((25, 0), (25, HALF)))
ROOFS = spline(A((16.2, 51.4), (0, 50.8), (-30, 49.9), (-60, 49), (-94.4, 47.9)))
RWINF = A((-94.4, HALF), (-94.4, 0), (-94.4, 47.9))
RWINS = spline(A((-94.4, 47.9), (-98, 50.4), (-104, 51.6), (-114, 51.8), (-128, 51), (-144, 49.6), (-160, 47.8), (-174.2, 46)))
LIDF = join(A((-174.2, HALF), (-174.2, 0)), A((-174.2, 0), (-174.2, 46)))
LIDS = join(spline(A((-174.2, 46), (-175.4, 51), (-177.6, 58.4), (-181, 65.4), (-186, 71.4)), 2.5), A((-186, 71.4), (-194, 80)))
RPANE = join(A((-98, HALF), (-98, 0)), A((-98, 0), (-98, 43)), soft(A((-98, 43), (-98.4, 47), (-106, 48.2)), 3), spline(A((-106, 48.2), (-116, 48.2), (-130, 47.3), (-146, 45.8), (-160, 44.2), (-168.6, 43.2))), A((-168.6, 43.2), (-169.8, 0)), A((-169.8, 0), (-169.8, HALF)))
GRILLE = join(A((-177.6, HALF), (-177.6, 0)), soft(A((-177.6, 0), (-177.6, 42.6), (-190.4, 41.6), (-190.4, 0)), 1.6), A((-190.4, 0), (-190.4, HALF)))
LAMP = spline(A((155.8, 73), (157.6, 78), (162, 81), (167, 81.7), (173, 80.3), (178.2, 77), (182.4, 72.4), (184.6, 67), (184.2, 62), (181.2, 58.3), (176, 56.9), (169.5, 58.3), (163.5, 61.8), (158.6, 66.8), (155.8, 73)), 2.)[:-1]
C_HOOD = spline(A((103.4, 31.4), (120, 30.4), (140, 29.1), (160, 27.4), (180, 25.7), (190, 25.1)))

# ---------------------------------------------------------------- front
P1, P2 = (45.8, 42.2), (84.9, 21.8)
EDGE = join(A((HALF, 41.2), (36, 41.2)), spline(A((36, 41.2), (41, 41.4), P1), 2.))  # painted nose above, dark frame below
HOLE = join(spline(A(P1, (46.4, 45.2), (49.4, 47), (60, 47.6), (76, 48.1)), 2.), soft(A((76, 48.1), (80, 48.1), (83.8, 42)), 2.6), spline(A((83.8, 42), (84.4, 36), (84.7, 29), P2)))
INNER = join(spline(A(P1, (41, 38.6), (38.9, 34), (38.6, 29), (39.4, 24.6), (42.4, 22.3), (48, 21.9)), 1.6), A((48, 21.9), P2))
CHIN = spline(A(P2, (87, 22.4), (89.2, 24.4)), 1.5)
MOUTH = join(A((HALF, 21.4), (30, 21.4)), soft(A((30, 21.4), (33, 21.4), (33.6, 36), (30, 36.1)), 1.6), A((30, 36.1), (HALF, 36.1)))
FBOT = A((84, 15.8), (75, 15.4), (60, 15.2), (45, 15.4), (30, 15.9), (15, 16), (0, 16))

# ---------------------------------------------------------------- rear
LAMPT = join(A((HALF, 81.2), (0, 81.2)), spline(A((0, 81.2), (25, 81.1), (40, 80.9), (52, 80.4), (60, 79.9), (68, 79.3), (75, 78.8), (81, 78.4))))
LAMPU = join(A((HALF, 74.2), (0, 74.2)), spline(A((0, 74.2), (30, 74.2), (42, 74), (45.4, 73.2), (47.4, 71.9), (51, 71.2), (62, 71.1), (74, 71.2), (85, 71.6)), 2.5))
RECESS = join(A((HALF, 49.6), (24, 49.6)), soft(A((24, 49.6), (26.4, 49.6), (26.4, 61.4), (24, 61.4)), 1.2), A((24, 61.4), (HALF, 61.4)))
DIFF = join(A((HALF, 42.2), (0, 42.2)), spline(A((0, 42.2), (25, 42.2), (42, 41.8), (49, 40.8), (53, 38), (55.4, 33.2), (57.2, 27.6), (58.2, 23.4))))
BAND = A((58.2, 23.4), (94, 22.8))
VENT = soft(A((57.6, 42.6), (62, 43.1), (80, 43.2), (86, 42.5), (88.4, 40), (88.8, 37.6), (88.7, 28), (87.4, 25.2), (80, 25.1), (71.2, 25.5), (69, 29.4), (66.2, 37.8), (61.4, 38.7)), 1.0, True, 3)
DIV = A((66.2, 37.8), (88.8, 37.6))
RBOT = A((88.6, 18.4), (80, 19.2), (68, 20.2), (55, 21.0), (42, 21.6), (25, 22.8), (0, 23))
C_RIDGE = spline(A((HALF, 63.6), (20, 63.6), (40, 63.8), (52, 64.2)))

C_SILL = spline(A((80, 22.9), (30, 23), (0, 23.3), (-40, 23.9), (-80, 24.6)))  # crest of the painted sill
C_LIP = A((HALF, 18.7), (36, 18.7), (60, 18), (84, 18.6))
CRE = dict(side=[C_SILL], top=[C_HOOD], front=[C_LIP], rear=[C_RIDGE])
GRID = 0.85
GUIDES = dict(side=[(between(ST, 148, 84) - [0, 2.2], 7), (between(ST, -148, -172) - [0, 2.2], 6),
                    (spline(A((-62, 88.4), (-80, 88.6), (-95, 88.9), (-110, 89.4), (-122, 89.6), (-134, 88.6))), 7), (spline(A((-62, 84.6), (-78, 84.9), (-98, 85.7), (-112, 86.4), (-128, 86.4), (-142, 85.0))), 7)],
              top=[(between(C_HOOD, 105, 188) + [0, d], 7) for d in (-1.8, 1.8)] + [(spline(A((152, 79.6), (140, 81), (125, 81.4), (110, 80.8), (96, 79.6), (84, 78.4))), 7), (spline(A((-137, 62.6), (-148, 61), (-160, 58.8), (-172, 56.4))), 7), (spline(A((-146, 68.6), (-156, 68.4), (-166, 67.4), (-176, 65.4))), 7)],
              front=[(A((HALF, 46), (20, 46.1), (38, 46.6)), 6)],
              rear=[(between(C_RIDGE, HALF, 50) + [0, d], 6) for d in (-1.1, 1.6)] + [(A((55, 49.8), (70, 50), (88, 49.4)), 6), (A((56, 47.2), (70, 47.4), (88, 46.8)), 6), (A((HALF, 38.4), (26, 38.6)), 6)])
LINES = dict(side=[(OPEN[0], 5), (OPEN[1], 5), (SPLIT_UP, 7), (FRONT, 7), (LOW, 9), (BACK, 7), (SKIRT, 9), (FLARE, 5), (FOOT, 7), (LAMPSU, 5), (LAMPSD, 5), *GUIDES["side"]],
             top=[(HOODS, 7), (HOODF, 6), (HOODR, 7), (SCREEN, 7), (GLASSB, 8), (PANE, 8), (ROOFS, 9), (RWINF, 8), (RWINS, 7), (RPANE, 8), (LIDF, 7), (LIDS, 5), (GRILLE, 8), *GUIDES["top"]],
             front=[(EDGE, 6), (HOLE, 5), (INNER, 5), (CHIN, 4), (MOUTH, 6), *GUIDES["front"]],
             rear=[(LAMPT, 6), (LAMPU, 5), (RECESS, 6), (DIFF, 6), (BAND, 6), (DIV, 5), *GUIDES["rear"]])
LOOPS = dict(side=[(DLO, 7), (GLASS, 7), (QUARTER, 6), (HANDLE, 5), (DUCT, 4)], top=[(LAMP, 3.5)], front=[], rear=[(VENT, 5)])
CUT = dict(side=[SPLIT_UP, FRONT, LOW, BACK], top=[HOODS, HOODF, HOODR, LIDF, LIDS], front=[], rear=[])


def preview():
    return [(k, np.vstack([q, q[:1]]) if c else q) for k in LINES for c, L in ((0, LINES[k]), (1, LOOPS[k])) for q, _ in L] + [("side", BOTTOM), ("side", ST), ("side", SF), ("side", SR), ("front", TF), ("front", FBOT), ("rear", TR), ("rear", RBOT)] + [(k, q) for k in CRE for q in CRE[k]]


def shut(lod):
    return [SPLIT_UP, FRONT, LOW, BACK, HOODS, HOODF, HOODR, LIDF, LIDS, LAMP] + [DLO, OPEN[0], OPEN[1]] * (lod < 2)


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


# slots: 0 paint, 1 trim, 2 clear headlamp, 3 mesh black, 4 smoked tail lamp, 5 ruby, 6 window, 7 roof colour, 8 carbon
HOOD = np.vstack([HOODR, HOODS[1:], HOODF[1:]])
LID = np.vstack([LIDF, LIDS[1:], [(-240, 80), (-240, HALF)]])
RWIN = np.vstack([RWINF, RWINS[1:], LIDF[::-1][1:]])
ROOF = np.vstack([SCREEN[np.argmin(np.hypot(*(SCREEN - (16.2, 51.4)).T)):], RWINF, ROOFS[::-1][1:-1]])


def classify(sheet, P, O):
    """Region, slot and part per point. Regions are smooth surfaces; a slot is only a colour on them. Parts: body door hood boot."""
    n = len(P)
    r, slot, part = np.zeros(n, int), np.zeros(n, int), np.zeros(n, int)
    I = lambda Q: inside(P, Q)
    under = lambda q, x: P[:, 1] < np.interp(x, *q[np.argsort(q[:, 0])].T)

    def area(mask, region, colour):
        r[mask] = region
        slot[mask] = colour

    x = P[:, 0]
    if sheet == "side":
        area(I(DLO), 1, 1)
        for q in (GLASS, QUARTER):
            slot[I(q)] = 6
        area(I(HANDLE), 2, 0)
        area(I(DUCT), 3, 3)
        area((abs(x) < 100) & under(SKIRT, x), 4, 8)
        area((x > 150) & under(FLARE, x), 5, 8)
        slot[(x < -150) & under(FOOT, x)] = 8
        slot[I(np.vstack([LAMPSU, [(-190, 78.8), (-190, 71)], LAMPSD[::-1][:-1]]))] = 4
        part[I(DOOR)] = 1
        opened = np.logical_or.reduce([I(np.vstack([q, [[q[-1, 0], -5], [q[0, 0], -5]]])) for q in OPEN])
        r[~I(O) | opened] = -1
        return r, slot, part
    if sheet == "top":
        hood, lid = I(HOOD), I(LID)
        area(hood, 1, 0)
        glass = I(np.vstack([SCREEN, [(120, HALF), (120, 65)]])) & ~hood & (x < np.interp(P[:, 1], HOODR[:, 1], HOODR[:, 0]))
        behind = x < np.interp(P[:, 1], GLASSB[:, 1], GLASSB[:, 0])
        area(glass & behind, 3, 1)
        area(glass & ~behind, 2, 1)
        slot[I(PANE)] = 6
        area(I(LAMP), 4, 2)
        area(I(ROOF), 8, 7)
        area(I(RWIN), 5, 1)
        slot[I(RPANE)] = 6
        area(lid, 6, 0)
        area(I(GRILLE), 7, 3)
        part[hood] = 2
        part[lid] = 3
    elif sheet == "front":
        area(under(join(EDGE, HOLE, CHIN), x) | (P[:, 1] < 21.8), 3, 8)
        area(I(np.vstack([HOLE, INNER[::-1][1:-1]])), 2, 3)
        area(I(MOUTH), 1, 3)
    else:
        area(~under(LAMPU, x) & under(LAMPT, x), 1, 4)
        area(I(RECESS), 2, 0)
        area(I(np.vstack([DIFF, [(58.2, 0), (HALF, 0)]])), 3, 8)
        slot[(x > 58.2) & under(BAND, x)] = 8
        vent = I(VENT)
        slot[vent] = 5
        area(vent & under(DIV, x) & (P[:, 1] < 37.8), 4, 3)
    r[~I(O)] = -1
    return r, slot, part


LAM = dict(side={0: 100, 1: 3000, 2: 60, 3: 60, 4: 300, 5: 60}, top={0: 150, 1: 400, 2: 200, 3: 9000, 4: 60, 5: 3000, 6: 400, 7: 1000, 8: 3000},
           front={0: 40, 1: 100, 2: 100, 3: 40}, rear={0: 40, 1: 60, 2: 200, 3: 200, 4: 100})


def seam_ok(k, P):
    x, z = P.T
    if k == "SR":
        return z > 20
    return np.ones(len(P), bool)


CROSS = ([-174, -168, -162, -157, -152, -147, -142, -137, -132, -127, -122, -116, -110, -105], [76.7, 78.4, 79.4, 78.8, 76.6, 73.4, 69.4, 65.3, 61.9, 59.3, 57.5, 56.1, 55.3, 54.9])  # plan of ST from the roof rail over the flat shoulder to the crest: the side sheet cannot tell y there


def seam_depth(k, P, y):
    if k == "ST":
        from scipy.interpolate import PchipInterpolator
        x = P[:, 0]
        pin = PchipInterpolator(*CROSS)(np.clip(x, -174, -105))
        f = np.clip((-106 - x) / 8, 0, 1) * np.clip((x + 173) / 8, 0, 1)
        y = y * (1 - f) + pin * f
    return y


def wall(sheet, up, down, slot):
    """Colour of the step between two regions."""
    if sheet == "top" and 4 in (up, down) or sheet == "rear" and 1 in (up, down) or sheet == "front":
        return 1
    if sheet == "side" and 3 in (up, down) or sheet == "rear" and 4 in (up, down):
        return 3
    return slot if slot in (0, 8) else 1


def valid(k, X, Z, d, R):
    """Pixels of the sheet that really show the skin."""
    w = np.ones(X.shape, bool)
    if k == "side":
        for h, r, q in (WF, WR):
            w &= np.hypot(X - h, Z - r) > q + 1.6
        w &= ~((X > 15) & (X < 50) & (Z > 78) & (Z < 103))  # mirror
        w &= ~((R == 0) & (X > 148) & (X < 172) & (Z > 55.4) & (Z < 62.4))  # indicator
        w &= (R != 1) & (R != 2) & (R != 3)
        w &= ~((R == 0) & (X < -176) & (Z < 45))
    if k == "top":
        w &= ~((R == 2) | (R == 7)) & ~((R == 6) & (X < -177.5) & (Z < 50))
        w &= ~((R == 3) & (X > 82))  # wipers
    if k == "front":
        w &= ~((R == 0) & (d < 172)) & (R != 1) & (R != 2)
    if k == "rear":
        w &= ~((R == 0) & (d < 165)) & (R != 4)
        w &= ~((R == 1) & (X < 78) & (Z > 76.2) & (Z < 80))  # light bar
        w &= ~((R == 3) & ((np.hypot(X - 41.5, Z - 31) < 9) | (X < 30) & (Z > 28.6) & (Z < 37.4)))
    return w


def settle(k, X, Z, R, Y):
    """Recessed floors and the glass of the doors are drawn."""
    from scipy.ndimage import gaussian_filter1d
    if k == "side":
        col = np.flatnonzero((R == 1).any(0))
        tip = np.argmin(DLO_REAR[:, 0])
        lift = lambda *q: np.interp(X[0], *np.vstack(sorted(map(tuple, np.vstack(q)))).T)
        z1, z0 = lift(UP, DLO_REAR[:tip + 1]), lift(DLO_REAR[tip:], BELT)
        skin = lambda z: np.array([np.interp(v, Z[ok, i], Y[ok, i]) if (ok := (R[:, i] == 0) & np.isfinite(Y[:, i])).any() else np.nan for i, v in enumerate(z)])
        lo, hi = skin(z0 - 1), skin(z1 + 1)
        s = slice(col[0], col[-1] + 1)
        lo[s], hi[s] = gaussian_filter1d(lo[s], 12, mode="nearest"), gaussian_filter1d(hi[s], 12, mode="nearest")
        span = np.maximum(z1 - z0, 1)
        t = ((Z - z0) / span).clip(0, 1)
        k_ = np.clip(span / 14, 0, 1)  # at the two tips the pane is flush
        Y = np.where(R == 1, lo - 1.4 * k_ + (hi - .5 - lo + 1.4 * k_) * t + 1.2 * k_ * 4 * t * (1 - t), Y)
        for region, deep in ((2, lambda i, j: 2.4), (3, lambda i, j: 1.2 + 8 * np.clip((np.interp(Z[j, i], [56, 60, 68, 75, 81], [-71, -72, -76, -80, -86]) - X[0, i]) / 9, 0, 1))):
            for i in np.flatnonzero((R == region).any(0)):
                j = np.flatnonzero(R[:, i] == region)
                ok = (R[:, i] == 0) & np.isfinite(Y[:, i])
                Y[j, i] = np.interp(Z[j, i], Z[ok, i], Y[ok, i]) - deep(i, j)
    if k == "top":  # plain slope from the bonnet to the glass, without wipers
        for j in range(R.shape[0]):
            i = np.flatnonzero(R[j] == 2)
            if len(i) > 2 and i[0] > 4 and i[-1] < R.shape[1] - 5:
                lo, hi = Y[j, i[0] - 2], Y[j, i[-1] + 2]
                Y[j, i] = np.interp(i, [i[0], i[-1]], [lo - .3, min(hi - 1.6, lo - .1)])
            i = np.flatnonzero(R[j] == 7)
            if len(i) > 2:
                Y[j, i] = np.interp(i, [i[0] - 2, i[-1] + 2], [Y[j, i[0] - 2], Y[j, i[-1] + 2]]) - 1.6
    if k == "front":
        n = NOSE(X)
        Y = np.where(R == 1, n - np.interp(X, [0, 24, 34], [21, 20, 15]), Y)
        Y = np.where(R == 2, n - np.interp(X, [38, 44, 70, 78, 85], [15, 18, 16, 11, 6]), Y)
    if k == "rear":
        Y = np.where(R == 4, np.interp(X, [66, 72, 80, 86, 89], [190, 187, 179, 172, 169]), Y)
    return Y


NOSE = lambda y: np.interp(y, [0, 10, 20, 30, 38, 46, 54, 62, 70, 76, 80, 84, 88], [226, 225.6, 224.4, 222.4, 219.8, 216, 210.6, 204, 196.2, 190.4, 186.8, 183.4, 180])
