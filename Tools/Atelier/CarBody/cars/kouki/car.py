"""Design lines of the Kouki coupe, in game centimetres. side: (x,z), top: (x,y), front and rear: (y,z). y is positive here; assembly mirrors it."""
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
ST = spline(A((187.2, 66.2), (184, 67.6), (180, 69.1), (170, 72.0), (160, 74.4), (150, 76.4), (140, 78.0), (130, 79.2), (120, 80.2), (110, 81.0), (100, 81.7), (90, 82.3), (83, 82.9), (77, 83.9), (72, 85.4), (68, 87.0), (64, 89.0), (55, 94.2),
                (45, 100.4), (35, 106.5), (25, 112.4), (15, 117.8), (8, 120.7), (0, 122.6), (-10, 123.9), (-22, 124.5), (-36, 124.5), (-50, 123.9), (-60, 122.9), (-70, 121.4), (-80, 119.2), (-90, 115.8), (-100, 110.8),
                (-110, 104.4), (-118, 98.9), (-125, 94.6), (-132, 91.5), (-140, 89.4), (-150, 88.1), (-160, 87.2), (-172, 86.3), (-185, 85.3), (-195, 84.5), (-202.5, 83.7)))
# SF follows the outer edge of the fog lamp recess and of the headlight, so both are whole in the front sheet
SF = join(spline(A((198.5, 17.8), (198.6, 20), (198.0, 23.6), (196.4, 26.4))), spline(A((196.4, 26.4), (192.6, 28.9), (189.9, 32), (188.1, 35.2), (187, 38.2)), 2.), spline(A((187, 38.2), (190, 40.6), (195, 43.4), (198, 46.4), (198.4, 49.4), (196.6, 52.2), (193.2, 54.2), (190.2, 55.3))),
          spline(A((190.2, 55.3), (187.5, 58.6), (185.4, 61.8), (184.6, 64.0), (185.2, 65.5), (187.2, 66.2)), 2.))
SR = spline(A((-202.5, 83.7), (-204.4, 82), (-205.8, 79.6), (-206.8, 76), (-207.3, 72), (-207.5, 68.5), (-208.6, 66), (-210.8, 63.4), (-213.2, 60.6), (-214.4, 57), (-214.6, 50), (-213.8, 43.6), (-211.8, 37.4), (-209.6, 33), (-207.3, 29.6)))
# TF: front edge of the bonnet, which is also the upper edge of the headlight and of the grille
TF = spline(A((77.6, 66.2), (73, 66.2), (68, 66.0), (60, 65.6), (52, 64.9), (46, 64.2), (40, 63.5), (34, 63.0), (24, 62.7), (12, 62.6), (0, 62.6)), 2.)
TR = spline(A((72, 83.7), (69, 85.3), (65, 86.7), (60, 87.8), (54, 88.7), (46, 89.4), (34, 90), (20, 90.3), (0, 90.4)))
SEAM = dict(ST=("side", ST), SF=("side", SF), SR=("side", SR), TF=("front", TF), TR=("rear", TR))
ENDS = dict(TF=("ST", 0), TR=("ST", -1))
NARROW = True
EXACT_SEAM = True
SEAM_FIXED = ("TF", "TR", "ST")  # bonnet and boot shut lines run on or cross these
SEAM_SMOOTH = dict(ST=6, TF=6, TR=7, SF=5, SR=4)

# ---------------------------------------------------------------- side
AXLES = (129.2, -123.3)  # 252.5 apart as in the real car, the scan has 253.7
RADIUS = 31.6
WF, WR = (130.0, 29.9, 36.0), (-124.6, 30.0, 35.9)
OPEN = [join(A((w[0] + w[2], 0), (w[0] + w[2], w[1])), arc(*w, 0, 180), A((w[0] - w[2], w[1]), (w[0] - w[2], 0))) for w in (WF, WR)]
UP = spline(A((64, 84.7), (60, 87.2), (55, 90.4), (50, 93.8), (45, 97.4), (40, 100.8), (35, 104), (30, 107.2), (25, 110.2), (20, 113), (15, 115.5), (10, 117.7), (5, 119.2), (-2, 120.6), (-10, 121.6), (-20, 122.2), (-34, 122.2), (-46, 121.4),
                (-58, 120.1), (-68, 118.5), (-76, 116.7), (-84, 114.3), (-92, 110.9), (-100, 106.5), (-108, 101.2), (-114, 96.8)))
DLO_REAR = spline(A((-114, 96.8), (-118.2, 93.0), (-119.4, 90.2), (-117.4, 87.9), (-112, 87.0)), 1.5)
BELT = spline(A((-112, 87.0), (-98, 86.7), (-80, 86.5), (-60, 86.2), (-40, 85.8), (-20, 85.3), (0, 84.9), (20, 84.6), (40, 84.3), (54, 84.3), (64, 84.7)))
DLO = join(UP, DLO_REAR, BELT)[:-1]
SPLIT_UP = join(at(BELT, -52.6)[None], at(UP, -49.6)[None])
FRONT = spline(A((64, 84.7), (68.6, 82.8), (72, 79.4), (74.4, 74.4), (75.8, 68), (76.5, 60), (76.1, 51), (75, 43), (73.4, 36), (71.4, 30.8), (68.4, 28), (64, 27.0), (60, 26.9)))
LOW = A((60, 26.9), (40, 27.0), (0, 27.2), (-36, 27.5))
BACK = spline(A((-36, 27.5), (-40.4, 28.2), (-44, 30.6), (-47, 34.6), (-49.4, 40), (-51.3, 48), (-52.9, 57), (-53.6, 66), (-53.7, 76), (-53.2, 82), tuple(at(BELT, -52.6))))
DOOR = join(between(UP, 64, -49.6), SPLIT_UP[::-1], BACK[::-1], LOW[::-1], FRONT[::-1])[:-1]
GLASS = soft(join(between(UP, 48, -45.6) - [0, 3.0], between(BELT, -48.8, 52) + [0, 2.4]), 1.2, True, 3)
QUARTER = soft(A((-58.4, 116.8), (-67.5, 115.3), (-76, 113.3), (-84, 110.8), (-92, 107.2), (-100, 102.7), (-107, 98), (-112.8, 93.4), (-113.6, 90.6), (-110, 89.7), (-60.8, 89.0)), 2.2, True, 4)
HANDLE = soft(A((-26.4, 69.0), (-45.4, 69.2), (-45.4, 78), (-26.4, 77.8)), 4.4, True, 5)
BOTTOM = A((-207.3, 29.6), (-202, 28.2), (-190, 26.2), (-175, 23.8), (-160.5, 21.6), (-150, 11), (-99, 11), (-88.7, 16), (-66, 15.8), (-44, 16.2), (-20, 17.6), (0, 18), (30, 18), (50, 17.7), (70, 16.4), (94, 16.1), (104, 9.5), (156, 9.5), (166, 16.9), (182, 17.3), (198.5, 17.8))
C_CHAR = spline(A((108, 70.0), (92, 70.3), (60, 70.8), (20, 71.6), (-20, 72.5), (-60, 73.4), (-110, 74.3), (-150, 74.7), (-182, 74.8)))
C_SILL = spline(A((93.8, 23.7), (60, 24.5), (0, 24.9), (-50, 24.8), (-88.6, 24.0)))
C_SHELF = spline(A((93.6, 32.9), (40, 32.4), (0, 32.4), (-50, 32.9), (-88.8, 33.6)))
C_NOSES = spline(A((190.4, 55.0), (180, 54.8), (166, 54.7), (156, 54.8)))
C_LIPS = spline(A((187, 38.2), (180, 38.3), (172, 38.6), (164.2, 39)))
C_CHINS = spline(A((197.6, 24.8), (186, 24.6), (174, 24.8), (166.2, 25.2)))
# tail lamp: its two lines meet the ones of the rear sheet on the seam SR
LAMPT = join(A((-192.7, 68.4)), spline(A((-192.7, 68.4), (-192.8, 71.4), (-193.9, 74.2), (-196.4, 76.4), (-200, 78.1), (-203, 79.1), (-205.95, 79.2), (-212, 79.6)), 2.))
LAMPB = A((-192.7, 68.4), (-200, 68.4), (-207.55, 68.4), (-216, 68.4))
# dark frame of the lamp: a second line inside the first, on both sheets
FRAMET = spline(A((-194.0, 69.6), (-194.1, 71.3), (-195.0, 73.4), (-197.1, 75.3), (-200.4, 76.9), (-203.2, 77.8), (-206.31, 77.95), (-212, 78.3)), 2.)
FRAMEB = A((-194.0, 69.6), (-200, 69.6), (-216, 69.6))
AMBS = A((-201.4, 68.4), (-201.4, 78.6))

# ---------------------------------------------------------------- top
HOODS = spline(A((210, 67.1), (198, 68.2), (186, 69.7), (170, 71.2), (155, 72.2), (140, 72.7), (125, 72.6), (110, 72.3), (98, 71.9), (88, 71.4), (79.5, 70.4)))
HOODR = join(A((95.2, HALF), (95.2, 0)), spline(A((95.2, 0), (94.8, 14), (93.6, 27), (91.4, 39), (88.4, 50), (84.4, 60.6), (79.5, 70.4))))
SCREEN = join(A((79.5, 70.4), (76, 71.4)), spline(A((76, 71.4), (70, 71.0), (60, 68.6), (50, 65.7), (40, 62.6), (30, 59.4), (24, 57.3))), soft(A((24, 57.3), (16.8, 54.6), (18.3, 44)), 2.4), spline(A((18.3, 44), (20, 32), (21.4, 17), (22, 0))), A((22, 0), (22, HALF)))
GLASSB = join(A((87.4, HALF), (87.4, 0)), spline(A((87.4, 0), (86.8, 14), (84.8, 28), (81.6, 42), (77.6, 55), (73.4, 66), (71.0, 71.2))))
PANE = join(A((84.2, HALF), (84.2, 0)), soft(join(spline(A((84.2, 0), (83.6, 14), (81.6, 27.6), (78.4, 41), (74.4, 54), (70.6, 63.4), (69, 67.6))), spline(A((69, 67.6), (58, 64.9), (44, 60.8), (22.4, 53.6))), spline(A((22.4, 53.6), (22.4, 43), (24.4, 26), (25.8, 0)))), 2.5), A((25.8, 0), (25.8, HALF)))
RWIN = join(A((-91.4, HALF), (-91.4, 34)), soft(A((-91.4, 34), (-89.6, 57), (-101, 62.8)), 5), spline(A((-101, 62.8), (-108, 65.5), (-116, 68), (-124, 69.5), (-131, 69.8), (-138, 68.6), (-144.4, 65), (-150, 59.4), (-154.6, 52), (-158, 42), (-160.6, 28), (-162, 14), (-162.4, 0))), A((-162.4, 0), (-162.4, HALF)))
RPANE = join(A((-95, HALF), (-95, 34)), soft(A((-95, 34), (-94, 53.4), (-104, 59.8)), 4), spline(A((-104, 59.8), (-112, 63.2), (-120, 65.3), (-128, 66.2), (-135, 65.4), (-141, 62.4), (-146.4, 57), (-150.8, 50), (-154.2, 40.4), (-156.8, 27), (-158.2, 13), (-158.6, 0))), A((-158.6, 0), (-158.6, HALF)))
BOOTF = join(A((-166.2, HALF), (-166.2, 0)), soft(join(spline(A((-166.2, 0), (-165.6, 16), (-164, 32), (-161, 46), (-157, 57), (-153.4, 65.6))), spline(A((-153.4, 65.6), (-170, 65.3), (-186, 64.3), (-195, 63.4), (-200, 63.0)))), 1.6), A((-200, 63.0), (-232, 63.0)))
C_HOOD = spline(A((95, 67.6), (110, 63.6), (130, 57.8), (150, 52.6), (170, 47.7), (190, 43), (206, 39.4), (222, 36)))

# ---------------------------------------------------------------- front
BAND = spline(A((HALF, 54.6), (10, 54.6), (30, 54.6), (50, 54.9), (70, 55.2), (78.6, 55.3), (90, 55.4)))
LENSI = spline(A((36.6, 63.8), (35.6, 62.2), (33.8, 59.6), (31.8, 56.8), (30.2, 54.6)), 2.)
MOUTH = join(A((HALF, 26.5), (30, 26.5)), soft(A((30, 26.5), (35, 26.6), (35.2, 34.4), (30, 34.4)), 2.2), A((30, 34.4), (HALF, 34.4)))
DT = spline(A((45.4, 35.7), (54, 36.0), (64, 36.6), (74, 37.5), (82.6, 38.2), (90, 38.8)))
DI = A((45.4, 35.7), (46.6, 27.3), (48.2, 26.5))
DB = spline(A((48.2, 26.5), (60, 26.2), (72, 26.2), (80, 26.4), (90, 26.6)))
FBOT = A((78.5, 17.8), (70, 18.4), (60, 18.6), (45, 18.6), (30, 18.6), (15, 18.6), (0, 18.6))
SHINE = np.vstack([between(TF, 34, 77.4) - [0, 1.2], [(90, 65)]])  # dark joint between bonnet and headlamp
C_UNDER = spline(A((HALF, 37.6), (20, 37.6), (36, 37.5), (44.6, 36.9)))

# ---------------------------------------------------------------- rear
SRY = 72.49  # y of the seam SR at the upper edge of the tail lamp, checked against car/seams.npz
SRL = 73.18  # the same at its lower edge
SRF, SRG = 72.66, 73.22  # and at the two lines of its dark frame
LAMPI = spline(A((24.6, 68.4), (25.0, 72), (26.0, 76), (27.4, 79.6), (29.4, 81.6), (32.6, 82.3), (40, 82.2), (52, 81.8), (63, 81.2)), 2.)
LAMPO = spline(A((63, 81.2), (68, 80.6), (SRY, 79.2), (77, 77.7)), 2.)
LAMPU = A((HALF, 68.4), (24.6, 68.4), (50, 68.4), (SRL, 68.4), (90, 68.4))
FRAMEI = spline(A((25.9, 69.6), (26.3, 72), (27.2, 75.6), (28.5, 78.8), (30.1, 80.4), (32.8, 81.0), (40, 80.9), (52, 80.5), (63, 79.9)), 2.)
FRAMEO = spline(A((63, 79.9), (68, 79.3), (SRF, 77.95), (77, 76.6)), 2.)
FRAMEU = A((25.9, 69.6), (50, 69.6), (SRG, 69.6), (90, 69.6))
BOOTR = A((63, 110), (63, 81.2))
AMBR = A((63.2, 68.4), (63.2, 81.17))
RECESS = join(A((HALF, 31.8), (18, 31.8)), soft(A((18, 31.8), (20.6, 31.8), (20.6, 52.4), (18, 52.4)), 1.6), A((18, 52.4), (HALF, 52.4)))
RBOT = A((69.5, 29.6), (66, 28.4), (58, 27.9), (45, 27.7), (30, 27.5), (15, 27.3), (0, 27.2))
C_RIDGE = A((HALF, 60.4), (40, 60.4), (75.4, 60.3))
C_FOOT = A((20.8, 35.8), (45, 35.8), (70, 35.6))

# the nose has no hard crease: the builder needs one line, so it gets one off the sheet
CRE = dict(side=[C_CHAR, C_SILL, C_SHELF, C_NOSES, C_LIPS, C_CHINS], top=[C_HOOD], front=[A((0, 300), (1, 300))], rear=[C_RIDGE, C_FOOT])
GRID = 0.85

# inside of the wing shoulder: the seam lies between two lines and the highlight on it stays straight
SHOULDER = spline(A((180, 75.2), (170, 75.8), (160, 76.2), (150, 76.3), (140, 76.1), (130, 76.0), (120, 75.9), (110, 76.0), (100, 76.1), (90, 75.8), (84, 75.3)))
# one line on each side of a crease: triangles then cross it in a regular band, and the highlight has no teeth
GUIDES = dict(side=[(between(C_CHAR, a, b) + [0, d], 8) for a, b in ((104, 78.4), (73, -23.6), (-56.2, -180)) for d in (-1.7, 1.7)] + [(between(ST, a, b) - [0, d], 7) for a, b, d in ((180, 84, 2), (-136, -186, 2))],
              top=[(between(C_HOOD, 99, 204) + [0, d], 7) for d in (-1.8, 1.8)] + [(SHOULDER, 7)],
              front=[(A((HALF, z0), (30, z0), (56, z0), (68, z0), (76, z0)), 6) for z0 in (53.4, 52.2, 50.6)] + [(C_UNDER, 6), (A((35, 60.6), (50, 60.8), (66, 60.9), (78, 61)), 5), (A((33.4, 57.6), (60, 57.6), (79, 57.8)), 5)],
              rear=[(A((HALF, 60.4 + d), (40, 60.4 + d), (74.4, 60.3 + d)), 7) for d in (-1.6, 1.8)] + [(A((22.6, 37.6), (45, 37.6), (69, 37.4)), 7), (A((HALF, 66), (24, 66), (50, 66), (71.8, 66)), 6)])
LINES = dict(side=[(OPEN[0], 5), (OPEN[1], 5), (SPLIT_UP, 7), (FRONT, 7), (LOW, 9), (BACK, 7), (LAMPT, 5), (LAMPB, 5), (FRAMET, 5), (FRAMEB, 5), (AMBS, 5), *GUIDES["side"]],
             top=[(HOODS, 7), (HOODR, 7), (SCREEN, 7), (GLASSB, 8), (PANE, 8), (RWIN, 7), (RPANE, 8), (BOOTF, 7), *GUIDES["top"]],
             front=[(BAND, 6), (SHINE, 5), (LENSI, 5), (MOUTH, 7), (DT, 6), (DI, 5), (DB, 6), *GUIDES["front"]],
             rear=[(BOOTR, 6), (LAMPI, 5), (LAMPO, 5), (LAMPU, 6), (FRAMEI, 5), (FRAMEO, 5), (FRAMEU, 6), (AMBR, 5), (RECESS, 6), *GUIDES["rear"]])
LOOPS = dict(side=[(DLO, 7), (GLASS, 7), (QUARTER, 6), (HANDLE, 5)], top=[], front=[], rear=[])
CUT = dict(side=[SPLIT_UP, FRONT, LOW, BACK], top=[HOODS, HOODR, BOOTF], front=[TF], rear=[BOOTR])


def shut(lod):
    return [SPLIT_UP, FRONT, LOW, BACK, HOODS, HOODR, BOOTF, BOOTR, LAMPI, LAMPU, LENSI] + [DLO, OPEN[0], OPEN[1]] * (lod < 2)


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
LAMPS = np.vstack([LAMPT, LAMPB[::-1]])
LID = np.vstack([[(HALF, 68.4)], LAMPI, [(63, 110), (HALF, 110)]])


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
        area(I(HANDLE), 2, 0)
        part[I(DOOR)] = 1
        lamp = I(LAMPS)
        area(lamp, 3, 5)
        slot[lamp & (x < -201.4)] = 4
        slot[lamp & ~I(np.vstack([FRAMET, FRAMEB[::-1]]))] = 1
        opened = np.logical_or.reduce([I(np.vstack([q, [[q[-1, 0], -5], [q[0, 0], -5]]])) for q in OPEN])
        r[~I(O) | opened] = -1
        return r, slot, part
    if sheet == "top":
        hood = I(np.vstack([HOODS, HOODR[::-1][1:], [(240, HALF), (240, 67.1)]]))
        lid = I(np.vstack([BOOTF, [(-232, HALF)]]))
        area(hood, 1, 0)
        glass = I(np.vstack([SCREEN, [(120, HALF), (120, 70.4)]])) & ~hood & (P[:, 0] < np.interp(P[:, 1], HOODR[:, 1], HOODR[:, 0]))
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
        y, z = P.T
        band = z > np.interp(y, BAND[:, 0], BAND[:, 1])
        lens = y > np.interp(z, LENSI[::-1, 1], LENSI[::-1, 0])
        area(band & lens, 1, 2)
        slot[band & lens & (z > np.interp(y, *SHINE[np.argsort(SHINE[:, 0])].T))] = 1
        area(band & ~lens, 2, 3)
        area(I(MOUTH), 3, 3)
        area(I(np.vstack([DT[::-1], DI[1:], DB[1:]])), 4, 3)
    else:
        lid = I(LID)
        lamp = I(np.vstack([LAMPI, LAMPO[1:], [(90, 77.4), (90, 68.4)]]))
        area(lamp, 1, 5)
        slot[lamp & (P[:, 0] > 63.2)] = 4
        slot[lamp & ~I(np.vstack([FRAMEI, FRAMEO[1:], [(90, 74), (90, 69.6)]]))] = 1
        area(I(RECESS), 5, 0)
        area(lid, 3, 0)
        part[lid] = 3
    r[~I(O)] = -1
    return r, slot, part


LAM = dict(side={0: 140, 1: 3000, 2: 60, 3: 300}, top={0: 300, 1: 500, 2: 200, 3: 9000, 5: 400, 6: 600},
           front={0: 40, 1: 40, 2: 100, 3: 100, 4: 100}, rear={0: 40, 1: 1500, 3: 300, 5: 200})


def seam_ok(k, P):
    x, z = P.T
    if k == "SF":
        return z > 19
    if k == "SR":
        return z > 31
    return np.ones(len(P), bool)


def seam_depth(k, P, y):
    if k == "ST":  # the rail from the windscreen pillar to the boot is one fair curve in plan
        from scipy.ndimage import gaussian_filter1d
        y = np.where((P[:, 0] > -196) & (P[:, 0] < 180), gaussian_filter1d(y, 15, mode="nearest"), y)
    return y


def wall(sheet, up, down, slot):
    """Colour of the step between two regions."""
    if sheet == "front" and {1, 2} & {up, down} or sheet in ("rear", "side") and slot in (4, 5):
        return 1  # one dark return round the lamps
    return 0 if slot == 0 else 1


def valid(k, X, Z, d, R):
    """Pixels of the sheet that really show the skin."""
    w = np.ones(X.shape, bool)
    if k == "side":
        for h, r, q in (WF, WR):
            w &= np.hypot(X - h, Z - r) > q + 1.6
        w &= ~((X > 27) & (X < 56) & (Z > 82.4) & (Z < 101.5))  # mirror and the tip behind it
        w &= ~((R == 0) & (X > -165.5) & (X < -146) & (Z > 64) & (Z < 81.6) & (np.maximum(abs(X + 155.8) - 7, abs(Z - 72.9) - 6.4) > 0))  # groove of the fuel flap
        w &= ~((R == 0) & (Z < 60) & (d < 70)) & ~((R == 0) & (X < 180) & (d < np.interp(Z, [30, 78, 90, 100, 124], [70, 68, 62, 56, 46])))
        w &= ~((R == 1) & (d < np.interp(Z, [86, 100, 120], [70, 63, 52])))
        w &= ~((R == 0) & (X < -168) & (Z > 85.2)) & (R != 2)
    if k == "top":
        w &= ~((R == 3) & (X > 78)) & ~((R == 5) & (X < -148)) & ~((R == 2) & (X < 96))  # wipers
        w &= ~((X > -207) & (X < -168) & (Z > 55) & (Z < 71.6)) & ~((R == 6) & (X < -186.6)) & ~((R == 6) & (X > -165) & (Z < 60))  # wing and its feet
        w &= ~((R == 0) & (X < 60) & (d < 80)) & ~((R == 6) & (d < 88)) & ~((R == 1) & (d < 60))
        for x, y in ((112.3, 28.9), (125.8, 28.9), (-148, 74.4), (-174.2, 73.4)):
            w &= np.hypot(X - x, Z - y) > 3
    if k == "front":
        w &= ~((R == 0) & (Z > 30) & (Z < 50) & (X < 21)) & ~((R == 0) & (d < 160)) & ~((R == 0) & (X < 37) & (Z > 24.6) & (Z < 36.4))
    if k == "rear":
        w &= ~((X < 17.4) & (Z > 85) & (Z < 90)) & ~((R == 0) & (d < 180)) & ~((R == 3) & (d < 203)) & ~((R == 0) & (X < 23.6) & (Z < 54.6)) & ~((R == 0) & (X > 28) & (X < 53) & (Z < 37.6))
        w &= ~((X > 56) & (X < 71) & (Z > 85.4))
    return w


NOSE = lambda y: np.interp(y, [0, 10, 20, 28, 34, 40, 46, 52, 58, 64, 68, 72, 75, 78, 80, 82, 84], [224.8, 224.6, 224.1, 223.3, 222.3, 220.9, 219.3, 217.5, 215.5, 213.1, 211.1, 208.8, 206.6, 203.2, 199.7, 193.2, 184.2])


def settle(k, X, Z, R, Y):
    """Recessed floors are drawn: the source shows mesh, blades and exhausts at many depths there."""
    if k == "side":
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
        skin = R == 0  # bowl of the door handle
        _, (js, is_) = distance_transform_edt(~skin, return_indices=True)
        Y = np.where(R == 2, 84.5 - (Z - 69) * .14 - 2.4, Y)
    if k == "top":  # plain slope from the bonnet to the glass, without wipers
        for j in range(R.shape[0]):
            i = np.flatnonzero(R[j] == 2)
            if len(i) > 2 and i[0] > 4 and i[-1] < R.shape[1] - 5:
                lo, hi = Y[j, i[0] - 2], Y[j, i[-1] + 2]
                Y[j, i] = np.interp(i, [i[0], i[-1]], [lo - .3, hi - 1.6])
    if k == "front":
        n = NOSE(X)
        # behind the number plate the scan shows no skin: hold the nose to its own curve there
        Y = np.where((R == 0) & (Z > 33) & (X < 32), np.minimum(Y, n + .8 - np.clip(39 - Z, 0, 6) * .35), Y)
        Y = np.where(R == 2, n - 17, Y)
        Y = np.where(R == 3, n - 9, Y)
        Y = np.where(R == 4, n - np.interp(X, [44, 60, 74, 80, 84], [10, 9.5, 8, 6, 2]), Y)
    if k == "rear":
        Y = np.where(R == 5, 214.6 + .05 * (Z - 42), Y)
    return Y
