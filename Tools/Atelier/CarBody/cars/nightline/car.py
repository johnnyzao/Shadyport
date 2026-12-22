"""Design lines of the Nightline coupe, in game centimetres. side: (x,z), top: (x,y), front and rear: (y,z). y is positive here; assembly mirrors it."""
import numpy as np
from draw import *

A = lambda *q: np.array(q, float)
HALF = -3.0  # closed areas run past the centre line, so their edge never lies on it
RECT = dict(side=(-226.0, 8.0, 0.5, 880, 260), top=(-224.0, 0.0, 0.5, 900, 176), front=(0.0, 10.0, 0.5, 184, 136), rear=(0.0, 12.0, 0.5, 184, 184))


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
# ST: wing shoulder, windscreen pillar, roof rail, rear pillar and boot shoulder
ST = spline(A((194.5, 73.4), (190, 73.8), (182, 75.3), (172, 77.8), (162, 80.2), (152, 82.2), (142, 83.8), (132, 85), (122, 86.3), (112, 87.7), (102, 89), (92, 90.3), (85, 91.4), (79.5, 92.8), (76, 94.4), (72, 96.9), (66, 100.6),
                (60, 104.1), (50, 110.2), (40, 115.6), (30, 120.6), (21, 124.9), (10, 128.5), (0, 130.0), (-12, 130.7), (-24, 131), (-36, 131.1), (-48, 130.9), (-60, 129.9), (-72, 128.2), (-84, 125.5), (-96, 121), (-108, 115),
                (-120, 108.6), (-130, 103.5), (-138, 100), (-146, 97.5), (-156, 95.7), (-168, 95.2), (-180, 95), (-192, 94.5), (-204, 93.8), (-211, 93.5)))
# SF follows the outer edge of the headlight, so the whole lens is in the front sheet
SF = join(spline(A((205.6, 12.5), (206.4, 16), (206.8, 20), (207.2, 25), (207.6, 30), (208.1, 37), (208.5, 44), (208.4, 49), (207.4, 53.2), (204, 55.8), (198.5, 57.6), (193.6, 59.3))), spline(A((193.6, 59.3), (192.2, 62), (191.8, 66), (192.4, 70.4), (194.5, 73.4)), 2.))
SR = spline(A((-211, 93.5), (-211.3, 90), (-211.8, 85), (-212.2, 80), (-212.4, 74), (-212.8, 69), (-213.8, 65.8), (-215.6, 63.2), (-217.8, 60.8), (-219, 57.5), (-219, 52), (-218.4, 47), (-217.3, 42), (-216.3, 37), (-215.6, 32), (-215, 28.3), (-213.8, 24), (-212, 19)))
# TF: front edge of the bonnet, which is also the upper edge of the headlight
TF = spline(A((72.5, 73.4), (67, 73.2), (60, 72.1), (52, 70.8), (46, 69.7), (42.5, 69.4), (39.5, 70.1), (36.5, 71.3), (32, 72.2), (24, 72.7), (12, 73.1), (0, 73.2)), 2.)
TR = spline(A((73, 93.5), (69, 94.9), (66, 95.6), (60, 96.2), (54, 96.6), (48, 96.9), (36, 97.3), (20, 97.7), (0, 97.9)))
SEAM = dict(ST=("side", ST), SF=("side", SF), SR=("side", SR), TF=("front", TF), TR=("rear", TR))
ENDS = dict(TF=("ST", 0), TR=("ST", -1))
NARROW = True
EXACT_SEAM = True
SEAM_FIXED = ("TF", "TR", "ST")  # bonnet and boot shut lines run on or cross these
SEAM_SMOOTH = dict(ST=6, TF=6, TR=7, SF=5, SR=3)

# ---------------------------------------------------------------- side
AXLES = (136.6, -129.9)  # 266.5 apart as in the real car, the scan has 265.6
RADIUS = 32.65
WF, WR = (136.4, 31.8, 36.6), (-129.9, 31.2, 36.6)
OPEN = [join(A((w[0] + w[2], 0), (w[0] + w[2], w[1])), arc(*w, 0, 180), A((w[0] - w[2], w[1]), (w[0] - w[2], 0))) for w in (WF, WR)]
UP = spline(A((69.5, 92.2), (66, 94.8), (62, 97.8), (56, 102), (50, 106), (44, 109.9), (38, 113.6), (32, 117.2), (26, 120.4), (20, 123.2), (14, 125.4), (8, 126.9), (2, 127.9), (-4, 128.5), (-16, 129), (-34, 129.2), (-46, 129), (-54, 128.5),
                (-60, 127.5), (-66, 125.7), (-70, 123.6), (-76, 119.7), (-82, 115.6), (-88, 111.4), (-94, 107), (-98.4, 103.2)))
DLO_REAR = spline(A((-98.4, 103.2), (-100.6, 100.4), (-100.5, 97.6), (-97.8, 95.4)), 1.5)
BELT = spline(A((-97.8, 95.4), (-82, 94.8), (-64, 94.1), (-46, 93.3), (-28, 92.6), (-10, 91.9), (8, 91.3), (26, 90.9), (44, 90.8), (58, 91.2), (69.5, 92.2)))
DLO = join(UP, DLO_REAR, BELT)[:-1]
SPLIT_UP = join(at(BELT, -50.6)[None], at(UP, -41.6)[None])
FRONT = spline(A((69.5, 92.2), (72.8, 87), (75.6, 79.5), (77.2, 70), (77.6, 60), (77, 50), (75.4, 42), (72.8, 36.4), (69.6, 33), (65.6, 31.3), (61, 30.9)))
LOW = A((61, 30.9), (40, 30.9), (0, 30.9), (-34, 30.9))
BACK = spline(A((-34, 30.9), (-39, 31.7), (-43.4, 34.4), (-47, 39), (-50, 46), (-52.4, 55), (-54.6, 66), (-55.6, 77), (-55, 86), (-53, 91), tuple(at(BELT, -50.6))))
DOOR = join(between(UP, 69.5, -41.6), SPLIT_UP[::-1], BACK[::-1], LOW[::-1], FRONT[::-1])[:-1]
GLASS = soft(join(between(UP, 46.5, -37.6) - [0, 3.0], between(BELT, -46.2, 40.5) + [0, 2.4]), 1.2, True, 3)
QUARTER = soft(A((-51.4, 123.4), (-60.5, 122.7), (-67.5, 119.2), (-77, 112.2), (-87.4, 103.8), (-87.6, 100.9), (-84.5, 99.9), (-57.4, 98.6)), 2.2, True, 4)
CHIN = A((214, 23.4), (190, 23.4), (170, 23.4))
BLADE = A((214, 15.8), (190, 15.8), (170, 15.8))
SKIRT = spline(A((-164, 20.9), (-178, 22.8), (-192, 24.9), (-206, 27.1), (-215, 28.3), (-222, 29.0)))
BOTTOM = A((-212, 19), (-200, 18.4), (-184, 18), (-166.6, 18), (-166.3, 11), (-93.5, 11), (-93.2, 18.4), (-70, 18.7), (-40, 19.3), (0, 19.6), (40, 19.6), (70, 19.3), (99.7, 18.8), (100, 9.5), (172.7, 9.5), (173.1, 12.5), (190, 12.5), (205.6, 12.5))
C_LOW = spline(A((101, 51.9), (80, 52.2), (40, 52.8), (0, 53.0), (-40, 53.4), (-78, 53.6)))
C_SILL = spline(A((101, 25.1), (60, 25.1), (0, 25.1), (-50, 25.1), (-94, 25.1)))
C_SHELF = A((74, 27.9), (40, 27.9), (0, 27.9), (-40, 27.9), (-66, 27.9))
C_LIPS = spline(A((207.3, 26.4), (198, 26.6), (186, 27.2), (172.6, 28)))
C_NOSES = spline(A((207.4, 53.2), (200, 53.7), (190, 54.5), (178, 56), (166, 57.8), (160, 59)))
C_FLICK = spline(A((187.2, 29.4), (187, 34), (185.6, 40), (182.4, 44.4), (177, 47.2), (170, 49.4)))

# ---------------------------------------------------------------- top
HOODS = spline(A((207, 66.8), (200, 67.0), (190, 68.1), (180, 69.1), (165, 70.4), (150, 71.4), (130, 72.2), (110, 72.6), (98, 72.6), (88, 72.3), (82, 71.9)))
HOODR = join(A((99.6, HALF), (99.6, 0)), spline(A((99.6, 0), (99.2, 18), (97.8, 33), (95, 46), (91.2, 57), (87, 65), (82, 71.9))))
SCREEN = join(A((82, 71.9), (79, 72.2)), spline(A((79, 72.2), (69, 69.9), (59, 66.8), (49, 63.7), (39, 60.5), (30, 57.4))), soft(A((30, 57.4), (22.8, 54.6), (24.2, 44)), 2.4), spline(A((24.2, 44), (26.2, 32), (27.8, 17), (28.4, 0))), A((28.4, 0), (28.4, HALF)))
GLASSB = join(A((92.6, HALF), (92.6, 0)), spline(A((92.6, 0), (92, 18), (90, 33), (86.6, 46), (82, 57.6), (76.4, 68), (74, 72))))
PANE = join(A((89.4, HALF), (89.4, 0)), soft(join(spline(A((89.4, 0), (88.8, 17), (86.8, 32), (83.2, 45), (78.6, 56), (74, 64.6))), spline(A((74, 64.6), (59, 61.2), (44, 56.8), (28.6, 51.2))), spline(A((28.6, 51.2), (30, 40), (31.6, 24), (32.2, 0)))), 2.5), A((32.2, 0), (32.2, HALF)))
RWIN = join(A((-91.2, HALF), (-91.2, 38)), soft(A((-91.2, 38), (-91.8, 53.6), (-100, 57.6)), 3.5), spline(A((-100, 57.6), (-108, 60), (-116, 61.9), (-124, 63.4), (-131, 64.5), (-136, 64.4), (-140.6, 62.6), (-146, 58.4), (-151.6, 52), (-156, 44), (-159.4, 33), (-161.4, 18), (-162, 0))), A((-162, 0), (-162, HALF)))
RPANE = join(A((-95, HALF), (-95, 36)), soft(A((-95, 36), (-95.4, 50.4), (-104, 54.6)), 3.5), spline(A((-104, 54.6), (-112, 57), (-122, 59.3), (-131, 60.8), (-135.6, 60), (-141.6, 56.2), (-147.4, 49.6), (-152, 41.6), (-155.6, 31), (-157.6, 17), (-158.2, 0))), A((-158.2, 0), (-158.2, HALF)))
BOOTF = join(A((-167.6, HALF), (-167.6, 0)), soft(join(spline(A((-167.6, 0), (-167, 20), (-165.8, 38), (-164.4, 57.6))), spline(A((-164.4, 57.6), (-180, 57.3), (-196, 56.8), (-212, 56.2)))), 1.6), A((-212, 56.2), (-232, 55.8)))
C_HOOD = spline(A((93, 64.2), (110, 60.4), (130, 56.4), (150, 52.9), (170, 49.4), (190, 45.4), (206, 42.2), (222, 39.4)))

# ---------------------------------------------------------------- front
LENSI = spline(A((42.5, 72), (41.6, 69.4), (39.6, 67), (38.7, 63.5), (38.6, 58.6)), 2.)
LENSB = spline(A((38.6, 58.6), (50, 58.4), (60, 58.7), (70, 59.0), (77.2, 59.3), (84, 59.6)))
GRILLE = join(A((HALF, 57.0), (28, 57.0)), soft(A((28, 57), (32, 57.2), (32, 65.6), (28, 65.9)), 1.4), A((28, 65.9), (14, 66.3), (HALF, 66.4)))
MOUTH = join(A((HALF, 26.6), (22, 26.6)), soft(A((22, 26.6), (30, 27.4), (31.9, 34), (32.2, 46), (28, 46)), 2.2), A((28, 46), (HALF, 46)))
DUCT = soft(A((43.6, 30.2), (68, 30.2), (68.4, 32), (67.6, 37.6), (43.6, 37.6)), 1.0, True, 3)
BLINK = soft(A((58, 43.6), (69, 43.6), (69, 50), (58, 50)), 1.2, True, 3)
SLOTF = soft(A((37, 19), (66.4, 19), (69.4, 22.2), (36, 22.2)), .8, True, 3)
CHINF = A((HALF, 23.4), (90, 23.4))
BLADEF = A((HALF, 15.8), (90, 15.8))
FBOT = A((74, 12.5), (60, 12.5), (45, 12.5), (30, 12.5), (15, 12.5), (0, 12.5))
C_NOSE = A((0, 53.2), (30, 53.2), (56, 53.2), (72, 53.2), (76, 53.2))
C_LIP = A((36, 26.2), (56, 26.3), (74, 26.4))

# ---------------------------------------------------------------- rear
BOOTR = soft(A((56.2, 108), (56.2, 95.9), (48, 92.4), (40.6, 88.6), (38.4, 83), (37.2, 75), (36.8, 71.9), (30, 71.9), (HALF, 71.9)), 1.8)
RING1 = arc(66.3, 82.2, 9.6, 0, 360, 33)[:-1]
RING2 = arc(47.6, 80.3, 6.8, 0, 360, 25)[:-1]
RECESS = join(A((HALF, 34.4), (18, 34.4)), soft(A((18, 34.4), (20, 34.4), (20, 55), (18, 55)), .6), A((18, 55), (HALF, 55)))
FOG = soft(A((22.6, 49), (35.2, 49), (35.2, 54.8), (22.6, 54.8)), 1.2, True, 3)
VALANCE = A((20, 40.3), (62, 40.3), (66.4, 40.3), (66.4, 29.4))
VALI = A((20, 29.4), (19.83, 34.57))
DIFF = A((HALF, 29.4), (20, 29.4), (66.4, 29.4), (72, 29), (77.4, 28.4), (90, 28))
RBOT = A((72, 19), (60, 18), (45, 17.4), (30, 17), (15, 17), (0, 17))
C_RIDGE = A((0, 61.3), (40, 61.3), (74, 61.2))
C_FOOT = A((0, 64.9), (40, 64.9), (74, 65))

CRE = dict(side=[C_LOW, C_SILL, C_SHELF, C_LIPS, C_NOSES, C_FLICK], top=[C_HOOD], front=[C_NOSE, C_LIP], rear=[C_RIDGE, C_FOOT])
GRID = 0.85

# one line on each side of a crease: triangles then cross it in a regular band, and the highlight has no teeth
GUIDES = dict(side=[(between(C_LOW, a, b) + [0, d], 7) for a, b in ((96, 79.4), (75.4, -50.6), (-55, -76)) for d in (-1.6, 1.6)],
              top=[(between(C_HOOD, 102, 208) + [0, d], 7) for d in (-1.8, 1.8)],
              front=[(A((0.02, 53.2 + d), (30, 53.2 + d), (56, 53.2 + d), (71, 53.2 + d)), 7) for d in (-1.4,)] + [(between(TF, 44.6, 71) - [0, 1.8], 5)],
              rear=[(A((0.02, 61.3 + d), (40, 61.3 + d), (73.6, 61.2 + d)), 7) for d in (-1.6, 1.7)] + [(A((22, 41.8), (40, 41.8), (64.5, 41.8)), 7)])
LINES = dict(side=[(OPEN[0], 5), (OPEN[1], 5), (SPLIT_UP, 7), (FRONT, 7), (LOW, 9), (BACK, 7), (CHIN, 7), (BLADE, 7), (SKIRT, 7), *GUIDES["side"]],
             top=[(HOODS, 7), (HOODR, 7), (SCREEN, 7), (GLASSB, 8), (PANE, 8), (RWIN, 7), (RPANE, 8), (BOOTF, 7), *GUIDES["top"]],
             front=[(LENSI, 5), (LENSB, 5), (GRILLE, 7), (MOUTH, 7), (CHINF, 7), (BLADEF, 7), *GUIDES["front"]],
             rear=[(BOOTR, 6), (RECESS, 6), (VALANCE, 6), (VALI, 6), (DIFF, 6), *GUIDES["rear"]])
LOOPS = dict(side=[(DLO, 7), (GLASS, 7), (QUARTER, 6)], top=[], front=[(DUCT, 6), (BLINK, 5), (SLOTF, 6)], rear=[(RING1, 5), (RING2, 5), (FOG, 5)])
CUT = dict(side=[SPLIT_UP, FRONT, LOW, BACK], top=[HOODS, HOODR, BOOTF], front=[TF], rear=[BOOTR])


def shut(lod):
    return [SPLIT_UP, FRONT, LOW, BACK, HOODS, HOODR, BOOTF, BOOTR, LENSI] + [DLO, OPEN[0], OPEN[1]] * (lod < 2)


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


# slots: 0 paint, 1 trim, 2 smoked lens, 3 mesh black, 4 clear lamp, 5 ruby, 6 window
def classify(sheet, P, O):
    """Region, slot and part per point. Regions are smooth surfaces; a slot is only a colour on them. Parts: body door hood boot."""
    n = len(P)
    r, slot, part = np.zeros(n, int), np.zeros(n, int), np.zeros(n, int)
    I = lambda Q: inside(P, Q)

    def area(mask, region, colour):
        r[mask] = region
        slot[mask] = colour

    if sheet == "side":
        x, z = P.T
        area(I(DLO), 1, 1)
        for q in (GLASS, QUARTER):
            slot[I(q)] = 6
        part[I(DOOR)] = 1
        area((x < -160) & (z < np.interp(-x, -SKIRT[:, 0], SKIRT[:, 1])), 2, 1)
        area((x > 160) & (z < 23.4), 3, 1)
        area((x > 160) & (z < 15.8), 4, 3)
        opened = np.logical_or.reduce([I(np.vstack([q, [[q[-1, 0], -5], [q[0, 0], -5]]])) for q in OPEN])
        r[~I(O) | opened] = -1
        return r, slot, part
    if sheet == "top":
        hood = I(np.vstack([HOODS, HOODR[::-1][1:], [(240, HALF), (240, 66.8)]]))
        lid = I(np.vstack([BOOTF, [(-232, HALF)]]))
        area(hood, 1, 0)
        glass = I(np.vstack([SCREEN, [(120, HALF), (120, 71.9)]])) & ~hood & (P[:, 0] < np.interp(P[:, 1], HOODR[:, 1], HOODR[:, 0]))
        behind = P[:, 0] < np.interp(P[:, 1], GLASSB[:, 1], GLASSB[:, 0])
        area(glass & behind, 3, 1)
        area(glass & ~behind, 2, 1)
        slot[I(PANE)] = 6
        area(I(RWIN), 5, 1)
        slot[I(RPANE)] = 6
        area(lid, 6, 0)
        part[hood] = 2
        part[lid] = 3
    elif sheet == "front":
        area(I(np.vstack([LENSI, LENSB[1:], [(95, 59.6), (95, 95), (42.5, 95)]])), 1, 2)
        area(I(GRILLE), 2, 3)
        area(I(MOUTH), 3, 3)
        area(I(DUCT), 4, 3)
        area(I(BLINK), 8, 4)
        area(P[:, 1] < 23.4, 6, 1)
        area(I(SLOTF), 5, 3)
        area(P[:, 1] < 15.8, 7, 3)
    else:
        lid = I(np.vstack([BOOTR, [(HALF, 115), (56.2, 115)]]))
        area(I(RECESS), 5, 0)
        area(I(np.vstack([VALANCE, [(20, 29.4)]])), 6, 0)
        area(P[:, 1] < np.interp(P[:, 0], DIFF[:, 0], DIFF[:, 1]), 7, 1)
        area(lid, 3, 0)
        area(I(RING1), 1, 5)
        area(I(RING2), 2, 5)
        area(I(FOG), 4, 5)
        part[lid] = 3
    r[~I(O)] = -1
    return r, slot, part


LAM = dict(side={0: 140, 1: 3000, 2: 60, 3: 100, 4: 100}, top={0: 300, 1: 500, 2: 200, 3: 9000, 5: 9000, 6: 600},
           front={0: 60, 1: 6000, 2: 100, 3: 100, 4: 100, 5: 60, 6: 60, 7: 60, 8: 200}, rear={0: 100, 1: 100, 2: 100, 3: 300, 4: 100, 5: 200, 6: 60, 7: 60})


def seam_ok(k, P):
    x, z = P.T
    if k == "SF":
        return z > 17
    if k == "SR":
        return z > 36
    return np.ones(len(P), bool)


def seam_depth(k, P, y):
    if k == "SR":  # under the bumper the scan has a deep, torn diffuser
        y = y.copy()
        low = P[:, 1] < 36
        y[low] = np.interp(P[low, 1], [19, 24, 28.3, 32, 36], [71.5, 75, 77.0, 77.8, y[~low][np.argmin(P[~low, 1])]])
    if k == "ST":  # the rail from the windscreen pillar to the boot is one fair curve in plan
        from scipy.ndimage import gaussian_filter1d
        y = np.where((P[:, 0] > -200) & (P[:, 0] < 186), gaussian_filter1d(y, 15, mode="nearest"), y)
    return y


def wall(sheet, up, down, slot):
    """Colour of the step between two regions."""
    if sheet == "front" and {1, 2, 8} & {up, down}:
        return 1  # one dark return round the lamps
    if sheet == "rear" and (1 in (up, down) or 2 in (up, down) or 4 in (up, down)):
        return 1
    return 0 if slot == 0 else 1


def valid(k, X, Z, d, R):
    """Pixels of the sheet that really show the skin."""
    w = np.ones(X.shape, bool)
    if k == "side":
        for h, r, q in (WF, WR):
            w &= np.hypot(X - h, Z - r) > q + 1.4
        w &= ~((X > 34) & (X < 66) & (Z > 88.6) & (Z < 107))  # mirror
        w &= ~((X > -49.5) & (X < -24) & (Z > 77.6) & (Z < 88.4)) & ~(np.hypot(X + 47, Z - 69.6) < 3) & ~((X > 84.6) & (X < 95) & (Z > 65) & (Z < 72.6))  # handle, lock, repeater
        w &= ~((R == 0) & (Z < 60) & (d < 70)) & ~((R == 0) & (X < 180) & (d < np.interp(Z, [30, 78, 90, 100, 131], [70, 66, 62, 56, 46]))) & ~((R == 1) & (d < 52))
        w &= ~((R == 0) & (abs(Z - 31.6) < 1.6) & (X > -40) & (X < 72))
        w &= ~((R == 0) & (X < -200) & (d < 66)) & ~((R == 0) & (Z < 20))
        w &= ~((R == 1) & (X < -36) & (X > -52)) & ~((R == 1) & (X > 28) & (X < 47))  # post and mirror foot stand proud of the panes
    if k == "top":
        w &= ~((R == 3) & (X > 84)) & ~((R == 5) & (X < -146)) & ~((R == 2) & (X < 98))  # wipers
        w &= ~((X > -214) & (X < -181) & (Z > 33) & (Z < 53)) & ~((R == 6) & (X > -172))  # feet of the wing
        w &= ~((R == 0) & (X > -214) & (d < 88) & (X < 100)) & ~((R == 6) & (d < 94)) & ~((R == 1) & (d < 66))
        for x in (112, 125, 146.4):
            w &= np.hypot(X - x, Z - 28.6) > 2.6
    if k == "front":
        w &= ~((R == 0) & (Z > 45.5) & (Z < 51.6) & (X < 20)) & ~((R == 0) & (d < 160)) & ~((R == 0) & (X < 34) & (Z > 26.4) & (Z < 47))
    if k == "rear":
        w &= ~((X < 11) & (Z > 91.4) & (Z < 97)) & ~((R == 0) & (d < 190)) & ~((R == 3) & (d < 205)) & ~((X > 22) & (X < 29) & (Z < 39)) & ~((R == 0) & (np.hypot(X - 66.3, Z - 82.2) < 11)) & ~((R == 0) & (np.hypot(X - 47.6, Z - 80.3) < 8))
        w &= ~((R == 6) & (X > 25) & (X < 58) & (Z < 36))
    return w


NOSE = lambda y: np.interp(y, [0, 10, 20, 28, 34, 38, 44, 50, 56, 62, 68, 74, 80, 86], [229.2, 229, 228.4, 227.7, 226.6, 225, 222.2, 220.2, 218, 215.4, 212, 207.6, 197.6, 177])


def settle(k, X, Z, R, Y):
    """Recessed floors are drawn: the source shows mesh, blades and exhausts at many depths there."""
    if k == "side":
        x = X[0]
        edge = np.interp(-x, -SKIRT[:, 0], SKIRT[:, 1])
        for i in np.flatnonzero(x < -160):  # black skirt of the rear bumper, set back under the paint
            up = np.flatnonzero((R[:, i] == 0) & (Z[:, 0] > edge[i]))
            if len(up):
                low = R[:, i] == 2
                Y[low, i] = Y[up[0], i] - .7 - .5 * (edge[i] - Z[low, i])
        for i in np.flatnonzero(x > 160):  # black lip, then the blade that stands out below it
            up = np.flatnonzero((R[:, i] == 0) & (Z[:, 0] > 23.4))
            if len(up):
                base = Y[up[0], i]
                a, b = R[:, i] == 3, R[:, i] == 4
                Y[a, i] = base - .5 - .12 * (23.4 - Z[a, i])
                Y[b, i] = base + 1.2
        # flush with the roof along the upper edge: a step there shows the painted jamb over the glass
        from scipy.ndimage import distance_transform_edt, gaussian_filter
        o = np.argsort(BELT[:, 0])
        frame = (R == 0) & (Z > np.interp(X, BELT[o, 0], BELT[o, 1]) + 1)
        glass = R == 1
        far, (jo, io) = distance_transform_edt(~frame, return_indices=True)
        _, (ji, ii) = distance_transform_edt(~(glass & (far < 2.5)), return_indices=True)
        jump = Y[jo, io] - Y[ji, ii]
        jump = np.where(np.isfinite(jump), jump, 0).clip(-.5, 2)
        keep = glass * np.exp(-(far / 2 / 7) ** 2)
        Y = np.where(glass, Y + gaussian_filter(jump * keep, 3) / np.maximum(gaussian_filter(glass * 1., 3), .3), Y)
    if k == "top":  # plain slope from the bonnet to the glass, without wipers
        for j in range(R.shape[0]):
            i = np.flatnonzero(R[j] == 2)
            if len(i) > 2 and i[0] > 4 and i[-1] < R.shape[1] - 5:
                lo, hi = Y[j, i[0] - 2], Y[j, i[-1] + 2]
                Y[j, i] = np.interp(i, [i[0], i[-1]], [lo - .3, hi - 1.6])
    if k == "front":
        n = NOSE(X)
        Y = np.where(R == 2, n - 7, Y)
        Y = np.where(R == 8, np.interp(X, [56, 62, 68, 70], [218.9, 215.9, 212.7, 211.3]) - .6, Y)
        Y = np.where(R == 3, n - 8, Y)
        Y = np.where(R == 4, n - 9, Y)
        lip = np.interp(X, [0, 20, 28, 34, 44, 56, 68, 74, 80, 86], [226.6, 225.8, 225, 223.6, 220, 215.6, 210.4, 206, 196.4, 178])
        Y = np.where(R == 6, lip - .12 * (23.4 - Z), Y)
        Y = np.where(R == 5, lip - 8, Y)
    if k == "rear":
        lip = np.interp(X, [0, 40, 56, 66, 72, 78, 84], [217.4, 216.8, 216, 215.4, 215, 214.4, 208])
        edge = np.interp(X, DIFF[:, 0], DIFF[:, 1])
        Y = np.where(R == 7, lip - .5 - .28 * (edge - Z), Y)
        tail = np.interp(X, [20, 28, 34, 44, 56, 62, 67], [226.4, 226, 225.8, 224.9, 223.6, 222.6, 221.4])
        Y = np.where(R == 6, tail - 1.7 - .35 * (40.3 - Z), Y)
        panel = lambda y: np.interp(y, [0, 38, 44, 50, 56, 62, 68, 74, 80], [222.6, 221.2, 220.6, 219.8, 218.9, 217.8, 216.4, 215, 211.6])
        fall = np.interp(Z, [70, 74, 80, 86, 90, 94], [0, -.1, -.6, -1.7, -2.6, -4])
        Y = np.where((R == 1) | (R == 2), panel(X) + fall - .5, Y)
    return Y
