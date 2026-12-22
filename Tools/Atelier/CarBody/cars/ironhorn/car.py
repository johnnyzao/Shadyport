"""Design lines of the pickup, in game centimetres. side: (x,z), top: (x,y), front and rear: (y,z). y is positive here; assembly mirrors it.
Cab and bed are two shells with a real gap between them. The back of the cab, the bed inside its rails and the rear bumper are modelled in fit.py and bed.py."""
import numpy as np
from draw import *

A = lambda *q: np.array(q, float)
HALF = -3.0  # closed areas run past the centre line, so their edge never lies on it
RECT = dict(side=(-292.0, 26.0, 0.5, 1130, 346), top=(-84.0, 0.0, 0.5, 768, 200), front=(0.0, 26.0, 0.5, 204, 224), rear=(0.0, 82.0, 0.5, 204, 132))


def join(*parts):
    """Chain of lines whose shared end points count once."""
    out = [np.asarray(parts[0], float)]
    for q in parts[1:]:
        q = np.asarray(q, float)
        out.append(q[1:] if np.linalg.norm(q[0] - out[-1][-1]) < 1e-6 else q)
    return np.vstack(out)


# ---------------------------------------------------------------- seams between sheets
# ST: bonnet shut line, windscreen pillar, roof edge, back corner of the cab, then the rail of the bed
CORNER = A((-60, 193.5), (-65, 192.7), (-69, 190.4), (-71.6, 186.4), (-73.6, 180), (-76, 170), (-78, 160), (-79.4, 151), (-80.2, 144.5))
ST = join(spline(A((259, 123.6), (255, 126), (250, 127.9), (240, 129.6), (225, 131.2), (212, 132.2), (195, 133.4), (177, 134.9), (171, 138.2), (166, 142.6), (160, 145.4))),
          spline(A((160, 145.4), (155, 146.2), (150, 147.4), (145, 149.6), (140, 152.8), (130, 160.6), (120, 167.9), (110, 175), (100, 181.6), (90, 187.2), (80, 190.8), (70, 192.6), (60, 193.4), (30, 194.6), (0, 194.8), (-20, 194.8), (-45, 194.4), (-60, 193.5))),
          spline(CORNER), A((-80.2, 144.5), (-86.2, 139.9)), spline(A((-86.2, 139.9), (-140, 141), (-200, 141.7), (-250, 142.3), (-270, 142.2), (-280, 141.7), (-284, 141))))
SF = spline(A((259, 123.6), (261.6, 120.6), (263.6, 116), (264.4, 110), (264.4, 100), (264.2, 93), (264.8, 87), (265.8, 80), (265.8, 72), (265.2, 62), (264.4, 54), (263, 47), (259.6, 41), (254.6, 35), (251, 31)))[::-1]
SR = spline(A((-284, 141), (-283.2, 134), (-283.6, 128), (-284, 116), (-283.6, 106), (-283, 98), (-282, 92), (-281.6, 86)))
TF = spline(A((94.4, 123.6), (82, 123.4), (71.3, 123.4), (62, 124.2), (55, 127.6), (48, 130.7), (30, 132.4), (15, 133.4), (0, 133.7)))
TR = spline(A((86.6, 141), (83, 142.9), (78, 143.8), (60, 144.5), (30, 144.9), (0, 145)))
SEAM = dict(ST=("side", ST), SF=("side", SF), SR=("side", SR), TF=("front", TF), TR=("rear", TR))
ENDS = dict(TF=("ST", 0), TR=("ST", -1))
NARROW = True
EXACT_SEAM = True
SEAM_FIXED = ("TF", "TR", "ST", "SR")  # bonnet and tailgate shut lines run on these
SEAM_SMOOTH = dict(ST=6, TF=7, TR=8, SF=7, SR=6)

# ---------------------------------------------------------------- side
WHEEL = (199.1, -180.0)
ARCHF = join(A((248.4, 0), (248.4, 45)), spline(A((248.4, 45), (246.6, 55), (243.4, 66), (239.2, 77), (233.6, 87), (226, 95), (214, 100.6), (199, 102.6), (185, 101), (173, 95.4), (163.4, 86), (156, 74.6), (150.8, 61), (147, 46))), A((147, 46), (146.4, 0)))
ARCHR = join(A((-131, 0), (-131, 50.4)), spline(A((-131, 50.4), (-133, 62), (-137, 75), (-143, 87), (-152, 97.4), (-165, 103.8), (-179, 105.6), (-193, 103.6), (-205.4, 97), (-215, 87), (-222, 75), (-227, 63), (-229, 57.2))), A((-229, 57.2), (-231, 50), (-231, 0)))
OPEN = [ARCHF, ARCHR]
BOTTOM = lambda: join(dense(A((-281.6, 86), (-260, 86))), dense(A((-260, 86), (-258.4, 57.2))), dense(A((-258.4, 57.2), (-229, 57.2))), A((-229, 57.2), (-200, 50.4), (-131, 50.4)), dense(A((-131, 50.4), (-81.8, 50.4))),
                      A((-81.8, 50.4), (-76, 37.4)), dense(A((-76, 37.4), (146.8, 37.4))), A((146.8, 37.4), (200, 31), (248.4, 31), (251, 31)))
CABR = join(A((-80.2, 144.5), (-80.4, 138)), spline(A((-80.4, 138), (-80.7, 110), (-80, 90), (-78.6, 70), (-77.4, 56), (-76.4, 44), (-75.8, 34))))
BEDF = join(A((-86.8, 146), (-86.2, 139.9)), spline(A((-86.2, 139.9), (-86.2, 110), (-85.4, 90), (-83.8, 70), (-82.6, 58), (-81.6, 46))))
DLO = soft(join(spline(A((142.6, 140.4), (136, 147), (124, 156.8), (107, 168.4), (94, 176.8), (82, 182.4), (68, 185.8), (50, 187.4), (20, 188.4), (0, 188.5), (-20, 188.2), (-36, 187.2))),
                A((-36, 187.2), (-45.6, 185.6), (-48.6, 175)), spline(A((-48.6, 175), (-50.6, 160), (-51.4, 142.4))), A((-51.4, 142.4), (40, 139.6), (104, 137.6), (119, 135), (138.6, 134.8), (142.6, 140.4)))[:-1], 2.2, True, 4)
GLASSF = soft(A((103.6, 142.4), (103.6, 165.4), (92, 173.4), (80, 179), (66, 182.4), (50, 184), (40, 184.4), (44.6, 144.2)), 2, True, 4)
GLASSR = soft(A((21.4, 143.6), (20.4, 185.2), (0, 185.4), (-20, 185), (-35, 184), (-43, 182.4), (-45.8, 172), (-47.6, 159), (-48.4, 145.6)), 2.2, True, 4)
FRONT = join(spline(A((140, 56.6), (142.4, 66), (144.4, 80), (146.4, 95), (147.6, 112), (147.2, 128))), spline(A((147.2, 128), (146.6, 138), (143.6, 146.4), (137.6, 152.6))),
             spline(A((137.6, 152.6), (124, 163), (110, 172.4), (98, 180), (88, 185.4), (76, 189), (62, 191), (46, 191.8), (29.2, 192))))
SPLIT = spline(A((29.2, 192), (31, 165), (33.6, 140), (36, 118), (36.6, 100), (35.4, 78), (33, 56.6)))
LOW = A((140, 56.6), (33, 56.6), (-54, 56.6))
BACK = join(spline(A((-54, 56.6), (-61, 58.2), (-66.6, 64), (-69, 76), (-69.9, 98), (-69.7, 125), (-69, 145), (-66.6, 165), (-63.6, 181))), spline(A((-63.6, 181), (-61, 187.2), (-54, 190.2))), spline(A((-54, 190.2), (-40, 191.2), (-20, 191.8), (0, 192.1), (29.2, 192))))
ROCK = A((160, 46), (-90, 46))
JOINTS = A((286, 87), (264, 87), (234, 87), (228, 87))
DAMS = A((286, 44.6), (262, 44.6), (240, 44.6))
HEADU = join(A((286, 118.6), (262, 118.6)), soft(A((262, 118.6), (249, 117.6), (245.8, 109.2), (252, 108.8)), 2), A((252, 108.8), (286, 108.8)))
HEADL = join(A((286, 102.6), (262, 102.6)), soft(A((262, 102.6), (253.4, 102.6), (259, 94), (264, 94)), 1.5), A((264, 94), (286, 94)))
TAIL = join(A((-292, 130.6), (-284, 130.6)), soft(A((-284, 130.6), (-273.6, 130.6), (-269.6, 122), (-267, 110), (-265.6, 96), (-274, 96)), 2.6), A((-274, 96), (-292, 96)))

# ---------------------------------------------------------------- top
HOODR = join(A((176.4, HALF), (176.4, 0)), spline(A((176.4, 0), (175.4, 22), (172.6, 45), (168.6, 64), (163.8, 77), (159.6, 86), (156.6, 97))))
SCREEN = join(soft(join(A((166, 79.4), (157, 82.6)), spline(A((157, 82.6), (150, 83.8), (141, 82), (131, 79.4), (120, 75.9), (110, 72.4), (100.6, 68.8))), spline(A((100.6, 68.8), (103.4, 50), (106, 25), (107, 0)))), 2.5), A((107, 0), (107, HALF)))
GLASSB = join(A((167.4, HALF), (167.4, 0)), spline(A((167.4, 0), (166.4, 22), (163.4, 44), (159, 62), (154, 76), (150.4, 88))))
PANE = join(A((163.4, HALF), (163.4, 0)), soft(join(spline(A((163.4, 0), (162.4, 22), (159.4, 42), (155.2, 58), (149, 74))), spline(A((149, 74), (141, 77.4), (131, 75), (120, 71.8), (106.6, 67.4))), spline(A((106.6, 67.4), (109, 50), (111.4, 25), (112.4, 0)))), 3), A((112.4, 0), (112.4, HALF)))
ROOFR = join(A((-68.4, 90), (-70.2, 73)), spline(A((-70.2, 73), (-71.4, 66), (-72.6, 50), (-73.6, 25), (-74, 0))), A((-74, 0), (-74, HALF)))
VENT = soft(A((187, 77), (215, 74.4), (220, 68), (221, 48.6), (191, 48.6), (186, 54)), 3, True, 4)
SCOOP = join(A((256, HALF), (256, 25)), soft(A((256, 25), (256, 28.6), (266, 26.4), (272, 20), (274.4, 10), (275, 0)), 1.8), A((275, 0), (275, HALF)))
C_BULGE = spline(A((186, 47.2), (200, 47.6), (225, 46.8), (250, 43), (272, 37)))
C_BULGE2 = spline(A((172, 61), (180, 58.4), (186, 57)))

# ---------------------------------------------------------------- front
GRILLE = join(A((HALF, 126.4), (20, 126.2)), soft(A((20, 126.2), (38, 125.6), (46.4, 123.4), (52, 116.6), (55.4, 105), (57.8, 96), (55.4, 87.6), (36.6, 87.6), (27, 93.6), (18, 93.6)), 3, False, 5), A((18, 93.6), (HALF, 93.6)))
JOINT = join(A((HALF, 79.6), (44, 79.6)), soft(A((44, 79.6), (50, 79.8), (64, 85.4), (76, 86.4)), 3), A((76, 86.4), (92, 87), (110, 87)))
STRIP = join(A((HALF, 88.6), (22, 88.4)), soft(A((22, 88.4), (25.6, 87.6), (32.4, 79.6)), 1.5))
MOUTH = join(A((HALF, 70.8), (40, 70.6)), soft(A((40, 70.6), (54, 70.4), (56.8, 62), (55.8, 54), (39.6, 54), (33, 57.8), (22, 57.8)), 2.4), A((22, 57.8), (HALF, 57.8)))
FOG = soft(A((69.6, 71.4), (90.4, 72.8), (90.4, 67), (87.6, 59.4), (69, 58.6), (67.6, 63)), 2.4, True, 4)
LENSU = join(A((110, 118.6), (92, 118.6), (57, 118)), A((57, 118), (53.9, 111.4), (62.6, 111), (65, 108.8)), A((65, 108.8), (92, 108.8), (110, 108.8)))
LENSL = join(A((110, 102.6), (92, 102.6)), soft(A((92, 102.6), (66, 101), (66.6, 97), (71, 94), (92, 94)), 1.6), A((92, 94), (110, 94)))
DAM = join(A((HALF, 47), (34, 46.8)), soft(A((34, 46.8), (37, 46.6), (43.4, 43.6), (56, 43.6)), 2.4), A((56, 43.6), (90, 44.6), (110, 44.6)))
FBOT = A((88, 31), (60, 31), (30, 31), (0, 31))

# ---------------------------------------------------------------- rear
GATE = join(A((81.6, 160), (81.6, 94)), A((81.6, 94), (81.6, 90)), A((81.6, 90), (76, 90)), A((76, 90), (HALF, 90)))
POST = A((81.6, 90), (81.6, 80))  # below the tailgate the corner ends here
TAILT, TAILL = A((81.6, 130.6), (92, 130.6), (110, 130.6)), A((81.6, 96), (92, 96), (110, 96))
RBOT = A((92, 86), (81.6, 86), (60, 86), (30, 86), (0, 86))

CRE = dict(side=[A((-250, 30), (-240, 30))], top=[A((-83, 1), (-83, 9))], front=[A((60, 27), (70, 27))], rear=[A((10, 83), (20, 83))])
GRID = 1.0
LINES = dict(side=[(ARCHF, 5), (ARCHR, 5), (CABR, 8), (BEDF, 8), (FRONT, 7), (SPLIT, 8), (LOW, 9), (BACK, 8), (ROCK, 9), (JOINTS, 7), (DAMS, 7), (HEADU, 6), (HEADL, 6), (TAIL, 7)],
             top=[(HOODR, 7), (SCREEN, 7), (GLASSB, 8), (PANE, 8), (ROOFR, 7), (SCOOP, 6)],
             front=[(GRILLE, 6), (JOINT, 7), (STRIP, 7), (MOUTH, 7), (LENSU, 7), (LENSL, 7), (DAM, 7)],
             rear=[(GATE, 7), (POST, 7), (TAILT, 7), (TAILL, 7)])
LOOPS = dict(side=[(DLO, 7), (GLASSF, 7), (GLASSR, 7)], top=[(VENT, 7)], front=[(FOG, 6)], rear=[])
CUT = dict(side=[FRONT, SPLIT, LOW, BACK, JOINTS, HEADU, HEADL, TAIL, ST[ST[:, 0] > 158]], top=[HOODR], front=[LENSU, LENSL, JOINT, TF, DAM], rear=[GATE, POST, TAILT, TAILL])


def shut(lod):
    return [FRONT, SPLIT, LOW, BACK, HOODR, GATE] + [DLO, ARCHF, ARCHR] * (lod < 2)


def outline(S, sheet):
    h, v, *_ = AX[sheet]
    q = lambda k: S[k][:, [h, v]]
    if sheet == "side":
        return np.vstack([q("SF"), q("ST")[1:], q("SR")[1:], BOTTOM()[1:-1]])
    if sheet == "top":
        return np.vstack([q("ST")[::-1], q("TF")[1:], q("TR")[::-1][:-1]])
    if sheet == "front":
        return np.vstack([q("SF")[::-1], FBOT[1:], q("TF")[::-1][:-1]])
    return np.vstack([q("SR"), RBOT[1:], q("TR")[::-1][:-1]])


# slots: 0 paint, 1 trim, 2 smoked lens, 3 mesh black, 4 light guide, 5 ruby, 6 window
SPLIT_ = SPLIT
DOORF = join(FRONT, SPLIT, LOW[1::-1])
DOORR = join(SPLIT, LOW[1:], BACK)
at = lambda q, v: np.interp(v, *q[np.argsort(q[:, 1])][:, ::-1].T)  # first coordinate of a line at a given second one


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
        area((x < -83) & (z < 150), 7, 0)
        area(I(DLO), 1, 1)
        for q in (GLASSF, GLASSR):
            slot[I(q)] = 6
        area((x > -90) & (x < 180) & (z < 46), 2, 1)
        area((x > 200) & (z < 87), 6, 0)
        area((x > 200) & (z < 44.6), 3, 1)
        area(I(HEADU), 4, 2)
        area(I(HEADL), 5, 2)
        area(I(TAIL), 8, 5)
        part[I(DOORF)] = 1
        part[I(DOORR)] = 2
        opened = np.logical_or.reduce([I(q) for q in OPEN]) | ((z < 150) & (x < at(CABR, z)) & (x > at(BEDF, z)) & (z < 145))
        r[~I(O) | opened] = -1
        return r, slot, part
    if sheet == "top":
        hood = x > at(HOODR, z)
        area(hood, 1, 0)
        glass = I(np.vstack([SCREEN, [(185, HALF), (185, 79.4)]])) & ~hood
        behind = x < at(GLASSB, z)
        area(glass & ~behind, 3, 1)
        area(glass & behind, 2, 1)
        slot[I(PANE)] = 6
        slot[I(VENT)] = 3
        area(I(SCOOP), 4, 3)
        part[hood] = 3
        r[x < at(ROOFR, z)] = -1
    elif sheet == "front":
        area(z < np.interp(x, JOINT[:, 0], JOINT[:, 1]), 6, 0)
        area(z < np.interp(x, DAM[:, 0], DAM[:, 1]), 7, 1)
        area(I(GRILLE), 1, 3)
        area(I(np.vstack([STRIP, [(HALF, 79.6)]])), 2, 3)
        area(I(MOUTH), 3, 3)
        area(I(FOG), 8, 2)
        area(I(LENSU), 4, 2)
        area(I(LENSL), 5, 2)
    else:
        lid = (x < 81.6) & (z > np.interp(x, GATE[::-1][:, 0], GATE[::-1][:, 1]))
        area(~lid & (x < 81.6), 2, 1)
        area((x > 81.6) & (z < 130.6) & (z > 96), 3, 5)
        area(lid, 1, 0)
        part[lid] = 4
    r[~I(O)] = -1
    return r, slot, part


LAM = dict(side={0: 2500, 1: 3000, 2: 500, 3: 500, 4: 4000, 5: 4000, 6: 2500, 7: 7000, 8: 9000}, top={0: 12000, 1: 3000, 2: 1000, 3: 200, 4: 2000},
           front={0: 1200, 1: 200, 2: 200, 3: 200, 4: 6000, 5: 6000, 6: 1500, 7: 800, 8: 800}, rear={0: 4000, 1: 2000, 2: 500, 3: 9000})


def seam_ok(k, P):
    x, z = P.T
    if k == "ST":
        return ~((x < -79) & (x > -88)) & ~((x > 150) & (x < 166)) & (x > -282)
    if k == "SF":
        return (z > 33) & ~((z > 92) & (z < 120.6))
    if k == "SR":
        return (z > 90) & (z < 139)
    return np.ones(len(P), bool)


def seam_depth(k, P, y):
    # the points of a drawn seam are not evenly spaced: smooth along its real length or it gets small steps
    from scipy.ndimage import gaussian_filter1d
    t = np.r_[0, np.cumsum(np.hypot(*np.diff(P, axis=0).T))]
    g = np.linspace(0, t[-1], int(t[-1] / .4) + 2)
    f = lambda s: np.interp(t, g, gaussian_filter1d(np.interp(g, t, y), s, mode="nearest"))
    if k == "TR":
        return 290.2 - 6. * (P[:, 0] / P[:, 0].max()) ** 2.4
    if k == "SR":  # drawn: the lamp in the source breaks the corner
        q = spline(A((141, 85.7), (137.6, 88.8), (133.6, 91.8), (128, 95.2), (122, 97.6), (115, 99.0), (108, 99.2), (100, 98.4), (92, 97), (84, 95.6)), .5)
        return np.interp(P[:, 1], q[::-1, 0], q[::-1, 1])
    if k == "ST":  # the rail of the bed and the roof edge are fair curves in plan; the cab ends where the bed begins
        x = P[:, 0]
        z = f(7)
        z[(x < 70) & (x > -60)] = f(30)[(x < 70) & (x > -60)]
        k = (x < -95) & (x > -262)
        rail = np.polyval(np.polyfit(x[k] / 100, y[k], 3), x / 100)
        m = np.clip((x + 278) / 20, 0, 1)
        m = m * m * (3 - 2 * m)
        b = x < -83
        z[b] = (rail * m + z * (1 - m))[b]
        return z
    return f(7)


def wall(sheet, up, down, slot):
    """Colour of the step between two regions."""
    if sheet == "top" and up == 0 and down in (2, 3):
        return 1
    if sheet == "front" and {up, down} == {0, 6} or sheet == "side" and {up, down} == {0, 6}:
        return 1
    return 0 if slot == 0 and not (sheet == "top" and down == 4) else 1


def valid(k, X, Z, d, R):
    """Pixels of the sheet that really show the skin."""
    w = np.ones(X.shape, bool)
    if k == "side":
        for h in WHEEL:
            w &= ~((np.hypot(X - h, Z - 42.1) < 47)) & ~((abs(X - h) < 47) & (Z < 46))
        w &= ~((X > 116) & (X < 142) & (Z > 132) & (Z < 152))  # foot of the mirror
        w &= ~((X > 40) & (X < 73) & (Z > 118) & (Z < 129)) & ~((X < -34) & (X > -68) & (Z > 118) & (Z < 130))  # handles
        w &= ~(abs(np.hypot(X + 126.7, Z - 108.7) - 8.7) < 1.6)  # filler
        w &= ~((R == 7) & (Z < 52)) & ~((R == 7) & (d < 92) & (X > -270))
        w &= ~((R == 0) & (X < 150) & (Z < 47.4)) & ~((R == 0) & (d < 60))
        w &= ~((R == 6) & (Z > 85.4))
    if k == "top":
        w &= ~((R == 0) & (X > 70) & (X < 100) & (Z < 62)) & ~((R == 0) & (X < 95) & (abs(Z - 68) < 2.8)) & ~((R == 0) & (X < -70))  # lamps, roof channel, back edge
        w &= ~((R == 0) & (d < np.interp(X, [-70, 90, 110, 160], [178, 176, 165, 138])))
        w &= ~((R == 2) & (d < 140)) & ~((R == 1) & (d < 116))
        w &= ~((R == 0) & (X > 24) & (X < 28))
        g = np.stack([X.ravel(), Z.ravel()], 1)
        c = VENT.mean(0)
        w &= ~inside(g, c + (VENT - c) * 1.12).reshape(X.shape)
        w &= ~((R == 4) & (d < 130)) & ~((R == 1) & (X > 250) & (X < 257) & (Z < 30)) & ~((R == 1) & (X > 274) & (X < 277) & (Z < 24))
        w &= ~((R == 0) & (X < 24) & (X > -52) & (((Z > 6) & (Z < 14)) | (abs(Z - 34) < 5) | (abs(Z - 57) < 5)))
    if k == "front":
        w &= ~((R == 0) & (d < 235)) & ~((R == 7) & (d < 240)) & ~((R == 6) & (d < 245)) & (Z > 32)
        w &= ~((R == 0) & (X < 60) & (Z < 93) & (Z > 86) & (X > 24) & (d < 292))
    if k == "rear":
        w &= ~((X < 19) & (Z > 125) & (Z < 140)) & ~((R == 1) & (Z > 111) & (Z < 128) & (X > 60) & (d < 288))  # handle
        w &= ~((R == 0) & (d < 255)) & ~((R == 1) & (d < 283)) & ~((R == 3) & (d < 270)) & ~((R == 0) & (Z < 88))
    return w


def nose(y):
    return np.interp(y, [0, 20, 40, 50, 60, 70, 80, 95], [298, 297.2, 295, 293, 290, 285.5, 278.6, 263])


def settle(k, X, Z, R, Y):
    """Recessed floors are drawn: the source shows bars and shadows at many depths there."""
    if k == "side":
        Y = np.where(Y > 105.4, 105.4 + 1.0 * np.tanh((Y - 105.4) / 1.0), Y)  # never wider than the real truck
    if k == "front":
        for r, back in ((1, 6.5), (2, 5)):
            Y = np.where(R == r, nose(X) - back, Y)
        Y = np.where(R == 3, nose(X) + 4.6 - 8, Y)
    if k == "rear":
        Y = np.where(R == 2, 287.4 - 1.6 * (X / 80) ** 2, Y)
    return Y


def preview():
    """Every line with its sheet, to lay over the pictures of the source."""
    close = lambda q: np.vstack([q, q[:1]])
    for k in LINES:
        for q, _ in LINES[k]:
            yield k, q
        for q, _ in LOOPS[k]:
            yield k, close(q)
    yield from (("side", ST), ("side", SF), ("side", SR), ("front", TF), ("rear", TR), ("side", BOTTOM()))
