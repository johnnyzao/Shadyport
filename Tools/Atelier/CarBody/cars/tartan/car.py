"""Design lines of the hatchback, in game centimetres. side: (x,z), top: (x,y), front and rear: (y,z). y is positive here; assembly mirrors it."""
import numpy as np
from draw import *

A = lambda *q: np.array(q, float)
HALF = -3.0  # closed areas run past the centre line, so their edge never lies on it
RECT = dict(side=(-206.0, 12.0, 0.5, 800, 280), top=(-184.0, 0.0, 0.5, 800, 190), front=(0.0, 12.0, 0.5, 200, 150), rear=(0.0, 12.0, 0.5, 200, 260))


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
# ST: bonnet shut line, windscreen pillar, roof rail, tailgate shut line and the lower edge of the spoiler
ST = join(spline(A((170.8, 77), (160.6, 80), (151, 82.2), (135, 84.7), (119, 86.9), (108.8, 89.3), (104, 91.8), (101.4, 94.4))),
          A((101.4, 94.4), (96, 95.4)),
          spline(A((96, 95.4), (90, 97.7), (80, 102.8), (70, 108.6), (60, 114.2), (40.7, 124.2), (23.3, 131.3), (6, 136.2), (-20, 139.2), (-44.7, 140.1), (-79.3, 138.9), (-109.7, 136.9), (-130, 135.3), (-152.4, 133.6))),
          A((-152.4, 133.6), (-157.8, 125.6), (-167.5, 130.8)))
SF = join(A((171, 17), (171, 20.4), (171, 40), (171.2, 50), (172, 60.6)), soft(join(spline(A((172, 60.6), (167, 64), (162, 68.4), (157.4, 72.8))), spline(A((157.4, 72.8), (164.6, 76.4), (170.8, 77)))), 1.2))
SR = join(A((-167.5, 130.8), (-166.4, 126), (-166.2, 121.6)), spline(A((-166.2, 121.6), (-173, 110.5), (-180.6, 98.8))), A((-180.6, 98.8), (-186.8, 94.3)),
          spline(A((-186.8, 94.3), (-187.8, 89), (-186.6, 83), (-185, 77.6), (-181.8, 68.5), (-180, 60), (-179.6, 50), (-179.4, 41), (-179, 32), (-178.5, 24.4))), A((-178.5, 24.4), (-178.5, 19)))
TF = join(spline(A((74.6, 77), (67, 75.4), (60.3, 72.9), (51.7, 69.8), (47, 67.9))), A((47, 67.9), (0, 67.8)))
TR = spline(A((52.5, 130.8), (48, 132.2), (40, 133.2), (30, 133.8), (15, 134.2), (0, 134.4)))
SEAM = dict(ST=("side", ST), SF=("side", SF), SR=("side", SR), TF=("front", TF), TR=("rear", TR))
ENDS = dict(TF=("ST", 0), TR=("ST", -1))
NARROW = True
EXACT_SEAM = True
SEAM_FIXED = ("TF", "TR", "ST", "SR")  # bonnet and tailgate shut lines run on these
SEAM_SMOOTH = dict(ST=5, TF=7, TR=8, SF=6, SR=5)

# ---------------------------------------------------------------- side
WF, WR = (127.9, 31.0, 35.4), (-134.2, 30.6, 35.4)
OPEN = [join(A((w[0] + w[2], 0), (w[0] + w[2], w[1])), arc(*w, 0, 180), A((w[0] - w[2], w[1]), (w[0] - w[2], 0))) for w in (WF, WR)]
SILL = A((178, 20.4), (160, 20.4), (92.4, 21.6), (-11, 22.3), (-98.8, 22.8), (-165, 24.4), (-186, 24.4))
UP = spline(A((87.6, 92.2), (84, 95.6), (75.3, 101.8), (58, 112.2), (40.7, 121.6), (23.3, 128.6), (6, 133.2), (-20, 136.0), (-44.7, 136.6), (-79.3, 135.5), (-109.7, 132.6), (-117, 131.2)))
DLO_REAR = spline(A((-117, 131.2), (-120.7, 128.6), (-124.8, 123), (-130, 112.7), (-132, 106.5), (-131.9, 101.5), (-130.5, 98.3)))
BELT = spline(A((-130.5, 98.3), (-96.7, 97.8), (-44.7, 95.9), (-10, 94.8), (23.3, 93.6), (50, 91.9), (79.7, 89.6), (87.4, 89.3)))
DLO = join(UP, DLO_REAR, BELT)
TIP = join(at(BELT, 80.5)[None], at(UP, 79.5)[None])  # the corner in front of the mirror stays on the body
SPLIT_UP = join(at(BELT, -27.8)[None], at(UP, -34.2)[None])
FRONT = join(spline(A(tuple(at(BELT, 80.5)), (82.4, 84.1), (84.2, 76.3), (84.8, 67), (84.8, 56.4), (84, 47.7), (82.4, 36.5), (81.2, 30.6))), spline(A((81.2, 30.6), (80.3, 28.2), (78, 27.2))))
SPLIT = spline(A(tuple(at(BELT, -27.8)), (-26, 85), (-24.7, 74), (-24.0, 62), (-24.2, 48), (-25.1, 35), (-25.8, 28.3)))
LOW = spline(A((78, 27.2), (40, 27.6), (0, 28.0), (-25.8, 28.3), (-60, 28.7), (-72, 28.9)))
BACK = spline(A((-72, 28.9), (-79, 30), (-86.3, 35.2), (-90.6, 41.2), (-96.9, 52), (-105.3, 63.3), (-114, 74.8), (-122.8, 86.7), (-128.7, 94.7), (-130.5, 98.3)))
GLASS = soft(join(A((57.5, 95.2)), between(UP, 52.5, -26.5) - [0, 3.0], A((-18.2, 98.0)), between(BELT, -17.5, 55) + [0, 2.6]), 1.2, True, 3)
REARG = soft(join(between(UP, -41.5, -95) - [0, 3.4], between(BELT, -95, -37.6) + [0, 2.4]), 1.2, True, 3)
QUARTER = soft(join(between(UP, -105, -113.5) - [0, 3.6], A((-120.4, 122.5), (-126.4, 111.5), (-128.3, 105.5), (-127.6, 100.9)), between(BELT, -126, -103) + [0, 2.6]), 1.2, True, 3)
FIN = A((-172, 98.8), (-184, 98.8))
LAMP_T = A((-176, 94.36), (-177.8, 94.4), (-186.8, 94.3), (-190, 94.27))
LAMP_F = A((-177.8, 94.4), (-166.8, 76.9))
LAMP_B = A((-166.8, 76.9), (-185, 77.6), (-190, 77.8))
TAIL = ST[(ST[:, 0] < -152.39)][:-1]  # tailgate shut line where it is a seam: upper part
TAILS = spline(A((-157.8, 125.6), (-163.8, 117), (-169.4, 109), (-175, 100.6), (-177.8, 94.4)))
C_SHOULDER = spline(A((96, 74), (84.6, 74.8), (40, 76.4), (0, 78.4), (-40, 79.8), (-75, 81), (-100, 81.6)))
C_LOW = spline(A((76, 36.2), (40, 37.4), (0, 38.8), (-40, 40.4), (-78, 42)))

# ---------------------------------------------------------------- top
HOODR = join(A((114.7, HALF), (114.5, 12)), spline(A((114.5, 12), (113.7, 24), (112.2, 37), (110.4, 47.5), (107.8, 57), (105, 64.2), (102.4, 69.6))), A((102.4, 69.6), (101.4, 75), (100.9, 80)))
SCREEN = join(soft(join(A((102.4, 69.6), (97, 71.6)), spline(A((97, 71.6), (89.5, 71.3), (80, 69.9), (70, 67.9), (60, 65.8), (45, 62.6), (31, 59.6))), spline(A((31, 59.6), (32.8, 47), (34.2, 34), (35.2, 18), (35.6, 0)))), 2.5), A((35.6, 0), (35.6, HALF)))
GLASSB = join(A((106, HALF), (106, 0)), spline(A((106, 0), (105.6, 28), (103.6, 42), (100.5, 55), (97.4, 64), (93.4, 73))))
PANE = join(A((102.6, HALF), (102.6, 0)), soft(join(spline(A((102.6, 0), (102.2, 27), (100.2, 41), (97.2, 53), (92.4, 66.2))), spline(A((92.4, 66.2), (80, 64.9), (60, 61), (38.6, 56.2))), spline(A((38.6, 56.2), (40, 45), (41.2, 32), (42, 16), (42.2, 0)))), 2.5), A((42.2, 0), (42.2, HALF)))
TAILT = A((-151.6, HALF), (-151.6, 46.5), (-152.4, 53), (-153, 62))
C_BONNET = spline(A((198.6, 47), (180, 55.4), (165, 61.6), (150, 66.5), (130, 71), (115, 73.4), (106, 74.6)))

# ---------------------------------------------------------------- front
LENSB = join(A((85, 60.75), (81, 60.55)), spline(A((81, 60.55), (79.4, 59.7), (74.9, 58.9), (67, 58.1), (59.2, 57.7), (50.3, 58.1), (42.5, 59.2))))
LENSI = A((42.5, 59.2), (47, 67.9), (47.4, 68.7))
GRILLE = A((HALF, 59.2), (42.5, 59.2))
MOUTH = join(A((HALF, 42.7), (57.6, 42.8)), soft(join(A((57.6, 42.8), (55, 40.6)), spline(A((55, 40.6), (51.7, 36.3), (48, 32.1), (44.7, 29.5), (41, 28.4), (35.8, 28))), A((35.8, 28), (30, 28))), 1), A((30, 28), (HALF, 28)))
FRAME_O = join(A((HALF, 23.3), (50.3, 23.6), (79.9, 24.2)), soft(A((79.9, 24.2), (85.9, 24.8), (85.8, 38.3), (84.6, 48.2), (74.9, 47.8), (68.2, 47)), 2.4, False, 5), A((68.2, 47), (63.1, 45.6), (60.3, 43.7)))
FRAME_I = A((60.3, 43.7), (73.4, 43.8), (73.4, 41), (66, 40.4), (57.7, 39.4), (57.9, 38.7), (73.4, 38.5), (73.2, 37.8), (62, 35.4), (56.6, 34.5), (54.2, 33.7), (54.6, 33.1), (66.5, 33.1), (70, 31.2), (74, 29.5), (82.8, 29.3), (82.8, 26.5), (65, 25.7), (50, 25.3), (30, 25.4), (HALF, 25.5))
CAVITY = A((73.4, 43.8), (82.8, 44.4), (82.8, 29.3))
CHIN = A((92, 20.4), (HALF, 20.4))
FBOT = A((83, 17), (0, 17))
C_NOSE = spline(A((80, 56.6), (72, 55.4), (55, 54.2), (30, 53), (0, 53)))

# ---------------------------------------------------------------- rear
SHELF = join(A((HALF, 132), (0, 132)), spline(A((0, 132), (14, 131.95), (25, 131.7), (38, 130.9), (46, 129.8), (51, 128.4), (58, 125.4))))
GLASSL = A((HALF, 98.8), (76, 98.8))
RPANE = join(A((HALF, 101.8), (30, 101.8)), soft(A((30, 101.8), (63, 101.8), (54.4, 125.6), (30, 129)), 4, False, 5)[1:], A((30, 129), (HALF, 129.4)))
LAMP_UP = spline(A((70.6, 94.3), (66.5, 94.25), (57, 93.8), (47.5, 93.2), (41, 91.6), (37.6, 89.6), (34.9, 86.3)))
LAMP = join(A((79, 94.27), (70.6, 94.3)), LAMP_UP,
            spline(A((34.9, 86.3), (38, 84), (44.3, 82.4), (50.7, 80.9), (58.9, 79.1), (64, 78.4), (72, 77.8), (77, 77.6))), A((77, 77.6), (84, 77.6)))
SPLIT_L = join(at(LAMP_UP, 60.9)[None], A((60.2, 87.2), (58.9, 79.1)))
TAILB = join(spline(A((58.9, 79.1), (58.4, 74.5), (57.2, 69.2), (54.5, 65.8), (50.7, 63.3), (46.5, 62.1), (38, 61.7))), A((38, 61.7), (HALF, 61.4)))
RECESS = join(A((HALF, 55.9), (23, 55.9)), spline(A((23, 55.9), (27.5, 54.9), (30.6, 51.9), (33.6, 47.3), (36.4, 42.6))), A((36.4, 42.6), (36.8, 40), (HALF, 39.8)))
REFLECTOR = soft(join(spline(A((60.4, 43.3), (72.8, 43.3), (80.4, 42.6), (83.6, 41.3), (85.2, 39.7))), A((85.2, 39.7), (66, 40.1), (62.6, 41.2))), .4, True, 2)
DIFFUSER = join(A((HALF, 36.3), (40.5, 36.3)), spline(A((40.5, 36.3), (49.4, 36.5), (58.9, 36.1), (65.9, 34.8), (70.9, 31.8), (74.1, 28), (76.9, 25.2), (79, 24.4))), A((79, 24.4), (90, 24.4)))
RBOT = A((79, 19), (0, 19))

CRE = dict(side=[C_SHOULDER, C_LOW], top=[C_BONNET], front=[C_NOSE],
           rear=[A((79, 68.9), (0, 68.9)), spline(A((80, 60.4), (72, 59), (55, 58.4), (0, 58.2)))])
GRID = 0.8

# one line on each side of a crease: triangles then cross it in a regular band, and the highlight has no teeth
GUIDES = dict(side=[(between(q, a, b) + [0, d], 7) for q, a, b in ((C_SHOULDER, 82, -98), (C_LOW, 72, -76)) for d in (-1.7, 1.7)],
              top=[(between(C_BONNET, 116, 192) + [0, d], 7) for d in (-1.9, 1.9)] + [(A((204 - d, .02), (203.4 - d, 14), (202 - d, 28), (199.6 - d, 41)), 7) for d in (4, 9)], front=[(between(C_NOSE, 4, 76) + [0, d], 7) for d in (-1.3, 1.3)])
LINES = dict(side=[(OPEN[0], 5), (OPEN[1], 5), (SILL, 9), (TIP, 6), (SPLIT_UP, 7), (FRONT, 7), (SPLIT, 7), (LOW, 9), (BACK, 7), (FIN, 5), (LAMP_T, 5), (LAMP_F, 6), (LAMP_B, 6), (TAILS, 7), *GUIDES["side"]],
             top=[(HOODR, 7), (SCREEN, 7), (GLASSB, 8), (PANE, 8), (TAILT, 8), *GUIDES["top"]],
             front=[(LENSB, 5), (LENSI, 5), (GRILLE, 8), (MOUTH, 6), (FRAME_O, 6), (FRAME_I, 6), (CAVITY, 6), (CHIN, 7), *GUIDES["front"]],
             rear=[(SHELF, 7), (GLASSL, 8), (RPANE, 8), (LAMP, 5), (SPLIT_L, 6), (TAILB, 6), (RECESS, 6), (DIFFUSER, 6)])
LOOPS = dict(side=[(DLO, 7), (GLASS, 7), (REARG, 7), (QUARTER, 6)], top=[], front=[], rear=[(REFLECTOR, 6)])
CUT = dict(side=[TIP, SPLIT_UP, FRONT, SPLIT, LOW, BACK, TAILS, LAMP_F, ST[ST[:, 0] > 101.3], TAIL], top=[HOODR, TAILT], front=[], rear=[TAILB, SPLIT_L])


def shut(lod):
    return [TIP, SPLIT_UP, FRONT, SPLIT, LOW, BACK, TAILS, LAMP_T, HOODR, TAILT, LAMP, SPLIT_L, TAILB] + [DLO, OPEN[0], OPEN[1]] * (lod < 2)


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
DOORF = join(TIP, between(UP, 79.5, -34.2), SPLIT_UP[::-1], SPLIT, between(LOW, -25.8, 78), FRONT[::-1])
DOORR = join(SPLIT_UP, between(UP, -34.2, -117), DLO_REAR, BACK[::-1], between(LOW, -72, -25.8), SPLIT[::-1])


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
        area(z < np.interp(-x, -SILL[:, 0], SILL[:, 1]), 2, 1)
        area(I(DLO), 1, 1)
        for q in (GLASS, REARG, QUARTER):
            slot[I(q)] = 6
        part[I(DOORF)] = 1
        part[I(DOORR)] = 2
        lid = I(join(TAILS, A((-190, 94.27), (-190, 135), (-157.8, 135))))
        part[lid] = 4
        area(lid & (z > 98.8), 3, 1)
        area(I(join(LAMP_F[::-1], A((-190, 94.27), (-190, 77.8), (-185, 77.6)))), 4, 5)
        opened = np.logical_or.reduce([I(np.vstack([q, [[q[-1, 0], -5], [q[0, 0], -5]]])) for q in OPEN])
        r[~I(O) | opened] = -1
        return r, slot, part
    if sheet == "top":
        hood = I(np.vstack([HOODR, [(100.9, 99), (230, 99), (230, HALF)]]))
        lid = I(np.vstack([TAILT, [(-153, 99), (-190, 99), (-190, HALF)]]))
        area(hood, 1, 0)
        glass = I(np.vstack([SCREEN, [(120, HALF), (120, 69.6)]])) & ~hood
        behind = P[:, 0] < np.interp(P[:, 1], GLASSB[:, 1], GLASSB[:, 0])
        area(glass & behind, 3, 1)
        area(glass & ~behind, 2, 1)
        slot[I(PANE)] = 6
        area(lid, 5, 0)
        part[hood] = 3
        part[lid] = 4
    elif sheet == "front":
        lens = I(np.vstack([LENSB, LENSI[1:], [(47.4, 95), (95, 95), (95, 60.75)]]))
        area(I(np.vstack([GRILLE, LENSI[1:], [(HALF, 68.7)]])), 2, 3)
        area(lens, 1, 2)
        area(I(MOUTH), 3, 3)
        area(I(np.vstack([FRAME_O, FRAME_I[1:]])), 4, 1)
        j = np.argmin(np.linalg.norm(FRAME_I - [82.8, 29.3], axis=1))
        area(I(np.vstack([CAVITY, FRAME_I[1:j][::-1]])), 5, 3)
        area(P[:, 1] < 20.4, 6, 1)
    else:
        lamp = I(LAMP)
        inner = P[:, 0] < np.interp(P[:, 1], SPLIT_L[::-1, 1], SPLIT_L[::-1, 0])
        lid = I(np.vstack([TAILB, [(HALF, 140), (95, 140), (95, 94.27)], LAMP[LAMP[:, 0] > 60.95][:np.argmax(LAMP[:, 0] < 60.95)], SPLIT_L[:-1]])) | (lamp & inner)
        area(lid, 3, 0)
        area(P[:, 1] > 98.8, 2, 1)
        slot[I(RPANE)] = 6
        area(P[:, 1] > np.interp(P[:, 0], SHELF[:, 0], SHELF[:, 1]), 1, 1)
        area(I(RECESS), 5, 0)
        area(lamp, 4, 5)
        area(I(REFLECTOR), 6, 5)
        area(P[:, 1] < np.interp(P[:, 0], DIFFUSER[:, 0], DIFFUSER[:, 1]), 7, 1)
        part[lid] = 4
    r[~I(O)] = -1
    return r, slot, part


LAM = dict(side={0: 300, 1: 3000, 2: 60, 3: 300, 4: 300}, top={0: 400, 1: 1000, 2: 200, 3: 9000, 5: 400},
           front={0: 100, 1: 400, 2: 100, 3: 100, 4: 40, 5: 60, 6: 60}, rear={0: 150, 1: 40, 2: 6000, 3: 300, 4: 200, 5: 200, 6: 20, 7: 60})


def seam_ok(k, P):
    x, z = P.T
    if k == "SF":
        return z > 22
    if k == "SR":
        return z > 26
    if k == "ST":
        return ~((x < 103) & (x > 95))
    return np.ones(len(P), bool)


def seam_depth(k, P, y):
    if k == "TR":  # the trailing edge of the spoiler, from the plan view
        return np.interp(P[:, 0], [0, 20, 30, 40, 48, 52.5], [176.5, 175.9, 175.2, 174, 171.9, 167.5])
    if k == "SF":  # below the lip the source has no skin at this station
        low = P[:, 1] < 28
        y = y.copy()
        y[low] = np.interp(28, P[~low, 1][np.argsort(P[~low, 1])], y[~low][np.argsort(P[~low, 1])]) - .12 * (28 - P[low, 1])
    if k == "ST":  # the rail from the bonnet to the tailgate is one fair curve in plan
        from scipy.ndimage import gaussian_filter1d
        m = (P[:, 0] > -150) & (P[:, 0] < 100)
        y = y.copy()
        y[m] = gaussian_filter1d(y[m], 12, mode="nearest")
    return y


def wall(sheet, up, down, slot):
    """Colour of the step between two regions."""
    if sheet == "front" and (1 in (up, down) or 2 in (up, down)):
        return 1  # one dark return round lamps and grille
    if sheet in ("rear", "side") and 4 in (up, down):
        return 1
    return 0 if slot == 0 else 1


def valid(k, X, Z, d, R):
    """Pixels of the sheet that really show the skin."""
    w = np.ones(X.shape, bool)
    if k == "side":
        for h, r, q in (WF, WR):
            w &= np.hypot(X - h, Z - r) > q + 1.2
        w &= ~((X > 36) & (X < 82) & (Z > 87.5) & (Z < 109.5))  # mirror
        w &= ~((X > -25.5) & (X < 3.5) & (abs(Z - 85) < 5)) & ~((X > -120.5) & (X < -92) & (abs(Z - 86.6) < 5))  # handles
        w &= ~((X > -120) & (X < -92) & (abs(Z - 75) < 2))
        w &= ~((R == 0) & (d < np.interp(Z, [30, 86, 100, 140], [80, 74, 66, 46]))) & ~((R == 1) & (d < 58)) & ~((R == 2) & (d < 70))
    if k == "top":
        w &= ~((X < -122) & (X > -144) & (Z < 6)) & ~((X > 104) & (X < 116) & (R == 3))  # aerial and wipers
        w &= ~((R == 0) & (X > -150) & (d < 88)) & ~((R == 5) & (d < 121))
    if k == "front":
        w &= ~((Z < 9.5 + 0 * X) | ((X < 8.5) & (Z > 58) & (Z < 69)))  # plain disc in the grille
        w &= ~((R == 0) & (d < 140))
    if k == "rear":
        w &= ~((X < 7.5) & (Z > 80) & (Z < 93)) & ~((R == 2) & (X < 36) & (Z < 107))  # plain disc and wiper
        w &= ~((R == 0) & (d < 165)) & ~((R == 3) & (d < 170))
    return w


def settle(k, X, Z, R, Y):
    """Recessed floors are drawn: the source shows mesh, lamps and exhausts at many depths there."""
    if k == "side":
        x = X[0]
        sill = np.interp(-x, -SILL[:, 0], SILL[:, 1])
        for i in range(len(x)):
            up = np.flatnonzero((R[:, i] == 0) & (Z[:, 0] > sill[i]))
            if len(up):
                low = R[:, i] == 2
                Y[low, i] = Y[up[0], i] - .6 - .8 * (sill[i] - Z[low, i])
        # flush with the roof along the upper edge: a step there shows the painted jamb over the glass
        from scipy.ndimage import distance_transform_edt, gaussian_filter
        frame = (R == 0) & (Z > np.interp(X, BELT[::1, 0][np.argsort(BELT[:, 0])], BELT[np.argsort(BELT[:, 0]), 1]) + 1)
        glass = R == 1
        far, (jo, io) = distance_transform_edt(~frame, return_indices=True)
        _, (ji, ii) = distance_transform_edt(~(glass & (far < 2.5)), return_indices=True)
        jump = Y[jo, io] - Y[ji, ii]
        jump = np.where(np.isfinite(jump), jump, 0).clip(-.5, 2)
        keep = glass * np.exp(-(far / 2 / 7) ** 2)
        Y = np.where(glass, Y + gaussian_filter(jump * keep, 3) / np.maximum(gaussian_filter(glass * 1., 3), .3), Y)
    if k == "front":
        skin = np.interp(X, [0, 20, 40, 48, 52, 57, 60, 66, 72, 78, 83, 90], [212, 211.6, 209, 206.8, 205, 202, 200, 195.8, 190.5, 185, 181, 175])
        Y = np.where(R == 3, skin - 4.5, Y)
        Y = np.where(R == 5, skin - 5.0, Y)
        Y = np.where(R == 2, np.interp(X, [0, 20, 40, 48], [201.8, 201, 198.8, 196.4]), Y)
        lip = np.interp(X, [0, 20, 30, 40, 48, 56, 64, 72, 80, 86], [213, 212.4, 211.6, 210.2, 208.6, 202.6, 196.2, 189.4, 181.4, 172])
        Y = np.where(R == 6, lip - 1 - 1.6 * (20.4 - Z), Y)
    if k == "rear":
        lip = np.interp(X, [0, 30, 40, 52, 60, 68, 76, 84], [211.5, 210.7, 209.8, 207.7, 204.6, 199.4, 193, 185])
        edge = np.interp(X, DIFFUSER[:, 0], DIFFUSER[:, 1])
        Y = np.where(R == 7, lip - .8 - .55 * (edge - Z) - .3 * (36.3 - edge), Y)
    return Y
