"""Design lines of the Stern saloon, in game centimetres. side: (x,z), top: (x,y), front and rear: (y,z). y is positive here; assembly mirrors it.
Shape from the scan. Grille, lower intake, headlight outline, lamps and axles follow the photos and the published sizes, because the scan has them wrong."""
import numpy as np
from draw import *

A = lambda *q: np.array(q, float)
HALF = -3.0  # closed areas run past the centre line, so their edge never lies on it
RECT = dict(side=(-254.0, 12.0, 0.5, 1012, 274), top=(-254.0, 0.0, 0.5, 1016, 198), front=(0.0, 12.0, 0.5, 156, 146), rear=(0.0, 20.0, 0.5, 170, 180))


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
ST = spline(A((239.4, 79), (230, 81.6), (220, 84.4), (210, 86.2), (200, 87.4), (190, 88.6), (170, 91), (150, 92.9), (126, 95), (112, 97.4), (102, 101.2), (95, 105), (80, 113.8), (60, 125.2), (45, 132.6), (38, 135.4),
                (20, 140.6), (0, 143.3), (-30, 144.4), (-60, 143.8), (-90, 142), (-110, 139), (-125, 134.8), (-133, 130.6), (-150, 121.6), (-170, 112.2), (-180, 108.4), (-200, 103.4), (-215, 100.6), (-227, 98), (-235, 95.4)))
SF = spline(A((235.8, 18), (245, 21), (249, 24), (249.6, 27), (249.6, 30), (249.6, 33), (248.6, 37), (248.4, 43), (248.7, 50), (248, 55), (247.3, 60), (246.4, 65), (244.6, 70), (243, 75), (239.4, 79)))
SR = spline(A((-235, 95.4), (-237.6, 92), (-240.2, 88), (-241.3, 82), (-242, 77), (-245.3, 72), (-248.6, 66), (-250.2, 61), (-250.3, 55), (-249, 49), (-248.4, 43), (-248.4, 37), (-245.5, 32), (-240.5, 27.5)))
TF = spline(A((54.5, 79), (46, 80.2), (32, 81), (16, 81.6), (0, 81.8)))
TR = spline(A((71, 95.4), (69, 97.4), (66, 99.5), (60, 101.2), (45, 103), (25, 104.2), (0, 104.8)))
SEAM = dict(ST=("side", ST), SF=("side", SF), SR=("side", SR), TF=("front", TF), TR=("rear", TR))
ENDS = dict(TF=("ST", 0), TR=("ST", -1))
NARROW = True
EXACT_SEAM = True
SEAM_SMOOTH = dict(ST=8, TF=8, TR=8, SF=6, SR=6)

# ---------------------------------------------------------------- top
COWL = join(A((123.5, HALF), (123.2, 12)), spline(A((123.2, 12), (120.6, 33), (116.6, 50), (112, 63), (107.5, 74)))[1:])
HOODF = join(A((245.5, HALF), (245.5, 0)), spline(A((245.5, 0), (244.6, 20), (241.8, 38), (237.5, 51), (229.5, 64)))[1:])
HOODS = spline(A((206, 87), (199, 82.8), (190, 81), (175, 80), (150, 79.4), (128, 78.6), (116, 77), (107.5, 74)))
SHIELD = join(A((113.5, HALF), (113, 14)), spline(A((113, 14), (111, 32), (107.4, 50), (103.4, 63), (99.5, 72.6)))[1:], spline(A((99.5, 72.6), (80, 68), (60, 62.8), (38.5, 57.4)))[1:], spline(A((38.5, 57.4), (41.4, 35), (42.8, 14)))[1:], A((42.8, 14), (43, HALF)))
PANE = join(A((110.8, HALF), (110.3, 14)), spline(A((110.3, 14), (108.4, 32), (105, 49), (101.2, 61.4), (98, 69.4)))[1:], spline(A((98, 69.4), (80, 65.2), (60, 60), (42, 55.4)))[1:], spline(A((42, 55.4), (44.4, 35), (45.8, 14)))[1:], A((45.8, 14), (46, HALF)))
WSC = A((99.5, 72.6), (107.5, 74))
RWIN = join(A((-129.6, HALF), (-129.6, 28)), spline(A((-129.6, 28), (-130.6, 46), (-133.6, 57)))[1:], spline(A((-133.6, 57), (-150, 63.2), (-168, 66.6), (-182, 67.4)))[1:])
BOOTF = join(spline(A((-182, 67.4), (-189.5, 57), (-196, 38), (-199.8, 18), (-200.6, 0))), A((-200.6, 0), (-200.6, HALF)))
RPANE = join(A((-132.6, HALF), (-132.6, 28)), spline(A((-132.6, 28), (-133.6, 45), (-136.2, 54.6)))[1:], spline(A((-136.2, 54.6), (-150, 60.4), (-166, 63.6), (-179.8, 64.6)))[1:], spline(A((-179.8, 64.6), (-186.8, 54.6), (-193, 37), (-196.8, 18), (-197.6, 0)))[1:], A((-197.6, 0), (-197.6, HALF)))
BOOTS = join(spline(A((-182, 67.4), (-200, 67.4), (-218, 66.8), (-230, 66.2))), A((-230, 66.2), (-245, 66.2)))


def meet(line, x0):
    """Where a line of the top sheet crosses the seam to the side, as a point of the side sheet. The side continues from there."""
    try:
        s = np.load("car/seams.npz")["ST"]
    except OSError:
        return at(ST, x0)
    best = None
    for a, b in zip(line[:-1], line[1:]):
        for p, q in zip(s[:-1], s[1:]):
            d, e, w = b - a, q[:2] - p[:2], p[:2] - a
            k = d[0] * e[1] - d[1] * e[0]
            if abs(k) < 1e-9:
                continue
            t, u = (w[0] * e[1] - w[1] * e[0]) / k, (w[0] * d[1] - w[1] * d[0]) / k
            if 0 <= t <= 1 and 0 <= u <= 1:
                best = (p + (q - p) * u)[[0, 2]]
    return at(ST, x0) if best is None else best


# ---------------------------------------------------------------- side
AXLES = (168.3, -142.3)  # 310.6 apart as in the real car, the scan has 309.1
RADIUS, ARCH = 35.6, 38.8
OPEN = [join(A((h + ARCH, 0), (h + ARCH, RADIUS)), arc(h, RADIUS, ARCH, 0, 180), A((h - ARCH, RADIUS), (h - ARCH, 0))) for h in AXLES]
UP = spline(A((93, 98), (85, 104.2), (75, 111.2), (60, 120.8), (45, 128.8), (30, 134.6), (15, 138.2), (0, 140.2), (-20, 141.2), (-45, 140.7), (-70, 138.2), (-90, 133.8), (-105, 127.8), (-118, 119.8), (-128, 111), (-136, 102.3)))
BELT = spline(A((-136, 102.3), (-90, 101.7), (-30, 101.2), (0, 100.6), (50, 99.4), (93, 98)))
DLO = join(UP, BELT)[:-1]
SPLITU = join(at(UP, -19)[None], at(BELT, -13)[None])
SPLIT = spline(A(tuple(at(BELT, -13)), (-11.4, 88), (-10.4, 70), (-10.4, 50), (-12, 36), (-13.5, 27.2)))
FEDGE = spline(A((93, 98), (97.6, 95), (100.2, 88), (101.4, 75), (101.4, 55), (100.4, 38), (98, 25.6)))
REDGE = spline(A((-136, 102.3), (-137.4, 96), (-134.4, 89.4), (-125, 80.2), (-115.4, 72), (-107.4, 63), (-101.6, 50), (-97.6, 36), (-94.5, 29)))
DOORB = A((98, 25.6), (-13.5, 27.2), (-94.5, 29))
_u = lambda xs, d: np.array([at(UP, x) - [0, d] for x in xs])
_b = lambda xs, d: np.array([at(BELT, x) + [0, d] for x in xs])
GF = soft(join(_u((76, 68, 60, 50, 40, 30, 20, 10, 0, -9.5), 2.8), _b((-5.2, 20, 50, 76), 2.4)), 1.2, True, 3)
GR = soft(join(_u((-27, -40, -55, -70, -80, -88.5), 2.9), _b((-88.5, -60, -21.8), 2.4)), 1.2, True, 3)
GQ = soft(join(_u((-95, -103, -111, -118, -124), 3.2), _b((-128, -95), 2.4)), 1.2, True, 3)
LTOP = spline(A((241.4, 73.2), (235.5, 75.6), (222, 79), (212, 80.6), (205, 81)))
LBOT = soft(A((205, 81), (203.4, 79.8), (207, 76.6), (214, 71.4), (224, 67.2), (236, 65.8), (241.2, 67.6), (241.4, 73.2)), 1.2)
LENS = join(LTOP, LBOT)[:-1]
H1 = np.vstack([meet(HOODF, 231.5), [[235.5, 75.6]]])
H2 = np.vstack([meet(HOODS, 200.5), [[205, 81]]])
INLET = soft(A((244.6, 44.8), (240.6, 44.8), (236, 37.5), (231.8, 29.4), (238.6, 29), (242, 36)), 1.2, True, 3)
INBIG = A((251, 51), (242, 51), (234, 43), (227.6, 30), (228.6, 25.6), (241, 25.6), (246, 36), (251, 44))
LAMPS = join(A((-250, 78.6), (-241, 78.8)), spline(A((-241, 78.8), (-226, 82.2), (-207, 87.6)))[1:], A((-207, 87.6), (-207.4, 88.6)), spline(A((-207.4, 88.6), (-215, 90.6), (-225, 91.8), (-234, 92)))[1:], A((-234, 92), (-250, 92)))
C_BELT = spline(A((104, 92.6), (50, 94.6), (0, 96), (-50, 97), (-100, 97.6), (-150, 97.4), (-190, 96.4)))
BOTTOM = join(A((-240.5, 27.5), (-232, 26.6), (-222, 25.4), (-210, 24), (-198, 22.6), (-188, 21.6), (-180, 20.8)), A((-170, 14), (-112, 14)), A((-104, 17.4), (-94, 17.4), (-70, 17.3), (-45, 17.2), (-20, 17), (5, 16.8), (30, 16.6), (55, 16.5), (80, 16.4), (105, 16.4), (130, 16.4)), A((140, 14), (198, 14)), A((206.5, 17), (216, 17.2), (226, 17.6), (235.8, 18)))

# ---------------------------------------------------------------- front
SURR = join(A((HALF, 77.4), (26, 77)), soft(A((26, 77), (45, 75.6), (51.2, 71.4), (51.6, 67.6), (34.6, 41.8), (28.5, 39)), 2.4)[1:], A((28.5, 39), (HALF, 38.4)))
MOUTH = join(A((HALF, 74.9), (26, 74.5)), soft(A((26, 74.5), (43.8, 73.2), (48.8, 69.8), (48.8, 68.2), (32.8, 43.6), (27.6, 41.6)), 2)[1:], A((27.6, 41.6), (HALF, 41)))
LOWER = soft(A((HALF, 33.4), (38, 33), (45.5, 29.8), (51.4, 24.2), (47.5, 19.8), (HALF, 19.6)), 2.2)
FBOT = A((68, 18), (60, 17.4), (52, 17), (44, 17), (30, 17), (15, 17), (0, 17))
# ---------------------------------------------------------------- rear
BOOTR = soft(A((66.2, 105), (66.2, 98.4), (63.6, 93.2), (60.6, 86.6), (57, 79.6), (52.6, 73.2), (47.4, 69.8), (35, 67.8), (16, 65.8), (0, 65), (HALF, 65)), 2)
LAMP = join(A((84, 92), (32, 91.7)), soft(A((32, 91.7), (29.6, 90.4), (44, 86), (60, 81.6), (71, 78.7)), 1.0)[1:], A((71, 78.7), (84, 78.6)))
PLATE = soft(A((HALF, 87.6), (25.5, 87.6), (32, 82.5), (32, 76), (25.5, 71.6), (HALF, 70.4)), 2.5)
REFL = soft(A((50.6, 61), (66.4, 61), (67.4, 59.6), (66, 58.6), (52, 58.6)), 0.5, True, 2)
_e = lambda w, h, dy=0: soft(A((60 - w, 34.6 + h), (60 + w - 2.4, 34.6 + h), (60 + w, 34.6), (60 + w - 2.8, 34.6 - h), (60 - w + 4.5, 34.6 - h)), 2.2, True, 4)
EXHO, EXHI = _e(14.4, 4.7), _e(11.4, 2.5)
DIFF = soft(A((HALF, 35.6), (38, 35.6), (42.6, 33), (45.4, 29.4), (46.6, 24), (46.6, 15)), 2)
RBOT = A((72, 27.5), (62, 27.2), (52, 26.8), (46.6, 25), (40, 24), (28, 24), (14, 24), (0, 24))
STEPR = A((82, 63.4), (66, 63.4), (50, 63.4), (0, 63))

CRE = dict(side=[C_BELT], top=[A((150, 97), (152, 97))], front=[A((54, 30), (54.5, 30))], rear=[A((80, 42), (80.5, 42))])
GRID = 0.85


def rail(sheet):
    """Extra rows where the skin rolls from side to top or round a corner: the highlights run along them and not along random triangles."""
    try:
        s = dict(np.load("car/seams.npz"))
    except OSError:
        return []
    t, f, b = s["ST"], s["SF"], s["SR"]
    cut = lambda q, a, lo, hi: q[(q[:, a] > lo) & (q[:, a] < hi)]
    if sheet == "side":
        return [(cut(t, 0, 113, 190)[:, [0, 2]] - [0, 3.2], 6), (cut(t, 0, -221, -146)[:, [0, 2]] - [0, 3.2], 6), (cut(b, 2, 44, 75)[:, [0, 2]] + [3.4, 0], 6), (cut(f, 2, 53, 62)[:, [0, 2]] - [3.4, 0], 5),
                (A((196, 78.6), (-203, 78.6)), 8), (A((192, 83.6), (-201, 83.6)), 8)]
    if sheet == "top":
        return [(cut(t, 0, -118, 34)[:, [0, 1]] - [0, 3.2], 7)]
    if sheet == "rear":
        return [(cut(b, 2, 44, 57)[:, [1, 2]] - [3.2, 0], 6)]
    return [(cut(f, 2, 42, 60)[:, [1, 2]] - [3.2, 0], 6)]


LINES = dict(side=[(OPEN[0], 5), (OPEN[1], 5), (SPLITU, 6), (SPLIT, 6), (FEDGE, 6), (REDGE, 6), (DOORB, 9), (H1, 4), (H2, 4), (LAMPS, 6)] + rail('side'),
             top=[(COWL, 7), (HOODF, 7), (HOODS, 7), (SHIELD, 8), (PANE, 8), (WSC, 6), (RWIN, 7), (BOOTF, 7), (RPANE, 7), (BOOTS, 7)] + rail('top'),
             front=[(SURR, 6), (MOUTH, 6), (LOWER, 6)] + rail('front'), rear=[(BOOTR, 6), (LAMP, 6), (PLATE, 6), (DIFF, 6)] + rail('rear'))
LOOPS = dict(side=[(DLO, 6), (GF, 6), (GR, 6), (GQ, 5), (LENS, 5), (INLET, 4)], top=[], front=[], rear=[(REFL, 6), (EXHO, 4), (EXHI, 4)])
CUT = dict(side=[FEDGE, SPLIT, REDGE, DOORB, H1, H2], top=[HOODF, HOODS, COWL, BOOTS, BOOTF], front=[], rear=[BOOTR])


def shut(lod):
    return [FEDGE, SPLIT, SPLITU, REDGE, DOORB, DLO, H1, H2, LENS, COWL, HOODF, HOODS, BOOTF, BOOTS, BOOTR] + [OPEN[0], OPEN[1]] * (lod < 2)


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


# slots: 0 paint, 1 trim, 2 smoked lens, 3 mesh black, 4 chrome, 5 ruby, 6 window
def classify(sheet, P, O):
    """Region, slot and part per point. Regions are smooth surfaces; a slot is only a colour on them. Parts: body front rear hood boot."""
    n = len(P)
    r, slot, part = np.zeros(n, int), np.zeros(n, int), np.zeros(n, int)
    I = lambda Q: inside(P, Q)

    def area(mask, region, colour):
        r[mask] = region
        slot[mask] = colour

    if sheet == "side":
        x, z = P.T
        doors = I(np.vstack([FEDGE, DOORB[1:], REDGE[::-1][1:], UP[::-1][1:]]))
        line = join(SPLITU, SPLIT)
        front = x > np.interp(z, line[::-1, 1], line[::-1, 0])
        part[doors & front] = 1
        part[doors & ~front] = 2
        part[I(np.vstack([H1[:1] + [0, 6], H1, LTOP[(LTOP[:, 0] < 235.4) & (LTOP[:, 0] > 205.1)], H2[::-1], H2[:1] + [0, 6]]))] = 3
        area(I(DLO), 1, 1)
        for q in (GF, GR, GQ):
            slot[I(q)] = 6
        area(I(LENS), 2, 2)
        part[I(LENS)] = 0
        area(I(INLET), 3, 3)
        area(I(LAMPS), 4, 5)
        opened = np.logical_or.reduce([I(np.vstack([q, [[q[-1, 0], -5], [q[0, 0], -5]]])) for q in OPEN])
        r[~I(O) | opened] = -1
        return r, slot, part
    if sheet == "top":
        hood = I(np.vstack([HOODF, [[206, 99]], HOODS, COWL[::-1]]))
        boot = I(np.vstack([BOOTS[::-1], BOOTF, [[-262, HALF], [-262, 66.2]]]))
        area(hood, 1, 0)
        part[hood] = 3
        area(I(np.vstack([COWL, WSC[:1], SHIELD[SHIELD[:, 0] > 99.4][::-1]])), 5, 1)
        area(I(SHIELD), 6, 1)
        slot[I(PANE)] = 6
        area(I(np.vstack([RWIN, BOOTF[1:]])), 8, 1)
        slot[I(RPANE)] = 6
        area(boot, 9, 0)
        part[boot] = 4
    elif sheet == "front":
        area(I(SURR), 2, 4)
        area(I(MOUTH), 1, 3)
        area(I(LOWER), 3, 3)
    else:
        lid = I(np.vstack([BOOTR, [(HALF, 112), (66.2, 112)]]))
        area(lid, 6, 0)
        area(I(PLATE), 5, 0)
        area(I(LAMP), 1, 5)
        slot[I(REFL)] = 5
        area(I(EXHO), 3, 4)
        area(I(EXHI), 4, 3)
        area(I(np.vstack([DIFF, [(HALF, 0)]])), 2, 3)
        part[lid] = 4
    r[~I(O)] = -1
    return r, slot, part


LAM = dict(side={0: 300, 1: 3000, 2: 700, 3: 200, 4: 300}, top={0: 250, 1: 1000, 5: 300, 6: 9000, 8: 9000, 9: 800},
           front={0: 250, 1: 100, 2: 100, 3: 100}, rear={0: 250, 1: 200, 2: 100, 3: 60, 4: 60, 5: 300, 6: 250})


def seam_ok(k, P):
    a, b = P.T
    if k == "SF":
        return (b < 44) | (b > 50)
    return np.ones(len(P), bool)


def seam_depth(k, P, y):
    if k == "TF":
        return np.interp(P[:, 0], [0, 8, 16, 24, 32, 40, 46, 50, 54.5], [250.6, 250.4, 249.8, 248.7, 247.1, 244.9, 242.9, 241.4, 239.4])
    if k == "SF":  # the corner is drawn: chrome, lamp and grille of the scan end right on it
        return np.interp(P[:, 1], [18, 21, 24, 27, 30, 33, 37, 43, 50, 55, 60, 65, 70, 75, 79], [68, 65.6, 63.4, 61, 58.6, 56.6, 55, 54.4, 55, 55, 54.8, 54.6, 54.3, 54.2, 54.5])
    if k == "SR":
        return np.interp(P[:, 1], [27.5, 32, 37, 43, 49, 55, 61, 66, 72, 77, 82, 88, 92, 95.4], [72, 72.6, 72.6, 73, 73.8, 74.6, 75, 75, 75.4, 76.4, 77.4, 77, 75, 71])
    return y


def wall(sheet, up, down, slot):
    """Colour of the step between two regions."""
    if sheet in ("front", "rear") and slot == 4:
        return 4
    if sheet == "front" and 3 in (up, down):
        return 1
    return 0 if slot == 0 else 1


GRILLE_SCAN = A((-1, 80.4), (46, 79.4), (52.8, 72), (52.6, 62), (45, 49), (36, 43.6), (-1, 42))
LOWER_SCAN = A((-1, 36), (42, 36), (62, 27.4), (64, 10), (-1, 10))


def valid(k, X, Z, d, R):
    """Pixels of the sheet that really show the skin."""
    w = np.ones(X.shape, bool)
    P = np.stack([X.ravel(), Z.ravel()], 1)
    I = lambda Q: inside(P, Q).reshape(X.shape)
    skin = R == 0
    if k == "side":
        for h in (167.8, -141.3):
            w &= np.hypot(X - h, Z - 35.2) > ARCH + 1.6
        for x in (6, -103.5):
            w &= ~((abs(X - x) < 14.5) & (abs(Z - 86.8) < 4.4))
        w &= ~((abs(X - 116) < 13) & (abs(Z - 82) < 3.6))
        w &= ~((X > -234) & (X < -181) & (abs(Z - np.interp(X, [-231, -186], [43, 37.6])) < 3.6))
        w &= ~((X > -99) & (X < 104) & (abs(Z - np.interp(X, [-94, 98], [30, 26.4])) < 3.4))
        w &= ~((X > 48) & (X < 94) & (Z > 94) & (Z < 117) & (d > np.interp(Z, [94, 98, 104, 117], [88, 86, 78.5, 74])))
        w &= ~(skin & (X > 239) & (Z > 63) & (Z < 77)) & ~(skin & I(INBIG))
        w &= ~(skin & (X < 246) & (X > 194) & I(A((194, 82), (246, 75), (246, 63.6), (214, 66), (194, 78)))) | (R == 2)
        w &= ~((Z < 60) & (d < 55)) & ~((R == 1) & (d < 55))
    if k == "top":
        w &= ~((R == 0) & (d < 66)) & ~((R == 0) & (X > 40) & (X < 106) & (d < np.interp(X, [40, 106], [130, 98]) - .55 * (Z - 60)))
    if k == "front":
        w &= ~(skin & (I(GRILLE_SCAN) | I(LOWER_SCAN))) & ~((Z > 44.6) & (Z < 50)) & ~(skin & (Z < 24)) & ~((X < 13) & (Z > 78))
    if k == "rear":
        w &= ~(skin & (Z > 57) & (Z < 62.4) & (X > 47)) & ~(skin & (Z < 41.6)) & ~((R == 6) & (X < 42) & (Z < 89.4)) & ~((R == 6) & (Z > 91) & (Z < 95)) & ~(skin & (Z > 62.6) & (Z < 68) & (X < 50))
    return w


NOSE = lambda y: np.interp(y, [0, 8, 16, 24, 32, 40, 46, 52, 56], [258.6, 258, 257, 255.8, 254.6, 253, 251.6, 249.6, 247.8])


def settle(k, X, Z, R, Y):
    if k == "side":  # the opening of the bumper is a drawn hollow
        Y = np.where(R == 3, Y - 1.5, Y)
        k1 = (R == 1) & np.isfinite(Y)  # pillars stand proud of the panes in the scan: one fair pane for the whole side
        u, v = X / 100, (Z - 120) / 20
        base = np.stack([np.ones_like(u), u, v, u * u, u * v, v * v, u * u * v], 2)
        Y = np.where(R == 1, base @ np.linalg.lstsq(base[k1], Y[k1], rcond=None)[0] + .8, Y)
        from scipy.interpolate import RBFInterpolator
        from scipy.ndimage import binary_dilation
        lens, known = R == 2, np.isfinite(Y)  # the glass is flush: one fair skin from the paint all round it
        ring = binary_dilation(lens, iterations=4) & (R == 0) & known | lens & known & binary_dilation(R < 0, iterations=1)
        q = np.stack([X[ring], Z[ring]], 1)[::3]
        Y = Y.copy()
        Y[lens] = RBFInterpolator(q, Y[ring][::3], smoothing=.5, kernel="thin_plate_spline")(np.stack([X[lens], Z[lens]], 1))
    if k == "top":  # the scan has a torn channel under the windscreen: a plain slope from the bonnet to the glass
        for j in range(R.shape[0]):
            i = np.flatnonzero(R[j] == 5)
            if len(i) > 2 and i[0] > 4 and i[-1] < R.shape[1] - 5:
                lo, hi = Y[j, i[0] - 2], Y[j, i[-1] + 2]
                Y[j, i] = np.interp(i, [i[0], i[-1]], [lo - .3, hi - 1.6])
    if k == "front":
        face = NOSE(X) - .27 * np.maximum(Z - 60, 0)
        Y = np.where(R == 1, face - 4.5, np.where(R == 2, face + .7, Y))
        Y = np.where(R == 3, NOSE(X) - 5 - .1 * np.maximum(30 - Z, 0), Y)
    if k == "rear":
        tail = np.interp(X, [0, 16, 30, 40, 46, 52, 58, 64, 70, 75], [259.2, 258.9, 258.4, 257.6, 256.9, 256, 254.8, 253, 251, 248.6])
        Y = np.where(R == 3, tail + .4, np.where(R == 4, tail - 9, np.where(R == 2, tail - 4 - .5 * np.maximum(35.6 - Z, 0), Y)))
    return Y
