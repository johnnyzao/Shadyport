"""How the coupe shell becomes the game car: two long doors, bonnet, a tailgate that carries the rear window and the wing, wells, cabin and wheels."""
import sys

sys.path.insert(0, "../../Tools/Atelier")
import numpy as np
from soup import *
from extras import box, extras, loft, whole
from cabin import cabin, held
from car import AXLES, RADIUS, WF, WR
from wheel import wheel

NAMES = ["Body", "Front", "Hood", "Boot"]
PAIRED = ("Front",)
LINING = "Bay242932"
FOLD_FOLLOWS = True
JAMB = "onyx"
FOLD_BACK = True
SLOT = ["paint", "Bay121820", "Bay343B43", "Bay131920", "amber", "ruby", "window"]
TRACK = (76.0, 76.0)  # 152 cm between wheel centres as in the real car
WHEELS = {"Roda_" + ("D", "T")[i] + ("E" if s < 0 else "D"): (x, s * TRACK[i], RADIUS) for i, x in enumerate(AXLES) for s in (-1, 1)}
PIVOTS = {"Body": (0, 0, 0), **WHEELS, "Hood": (83.6, 0, 87), "Front-1": (66.2, -85.5, 58), "Front1": (66.2, 85.5, 58), "Boot": (-79, 0, 122)}
BAY = {"Body": (0, 0, 0)}
for side in (-1, 1):
    BAY[f"base{side}"] = (128, side * 41, 54)
    BAY[f"rod{side}"] = (128, side * 41, 81.5)
ARCHES = ((*WF, 45.5), (*WR, 60))  # centre, radius, depth of the inner wall
WELLS = [(h, r, w + 5, d) for h, r, w, d in ARCHES]


def split(key, x):
    return [(key, x)]


def backed(centre):
    return centre[:, 0] < 180


def mapped(part, slot):
    return False


def back(p):
    """1 on the tail face, 0 on the deck."""
    return np.clip((97.5 - p[:, 2]) / 7, 0, 1) * np.clip((-p[:, 0] - 196) / 10, 0, 1)


def inset(label, p):
    q = p.copy()
    if label == "Hood":
        q[:, 2] -= 2.2
    elif label == "Boot":
        k = back(p)  # the tail face goes forward, deck and window frame go down
        q[:, 0] += 3.0 * k
        q[:, 2] -= 2.0 * (1 - k)
    else:
        q[:, 1] += np.clip((99 - p[:, 2]) * .27, 1.8, 8.)
    return q


def twosided(t):
    back = t[:, ::-1].copy()
    back[:, :, 3:6] *= -1
    return np.vstack([t, back])


def wall(e, *rings):
    """Bands that carry a border through one shape after the other."""
    a, b = e.transpose(1, 0, 2)
    return np.vstack([twosided(strip(f(a), f(b), g(b), g(a))) for f, g in zip(rings, rings[1:])])


def wells(fixed, shell, near):
    a, b = edges(shell).transpose(1, 0, 2)
    for h, r, wide, deep in ARCHES:
        on = lambda p: (abs(np.hypot(p[:, 0] - h, p[:, 2] - r) - wide) < near) & (p[:, 2] > r - 1) | (abs(abs(p[:, 0] - h) - wide) < near) & (p[:, 2] < r + 1)
        k = on(a) & on(b)

        def out(p, y, more):
            q = p.copy()
            d = p[:, [0, 2]] - [h, r]
            up = d[:, 1] > 0
            n = np.maximum(np.hypot(*d.T), 1)
            q[:, 0] = np.where(up, h + d[:, 0] * (wide + more) / n, h + np.sign(d[:, 0]) * (wide + more))
            q[:, 2] = np.where(up, r + d[:, 1] * (wide + more) / n, p[:, 2])
            q[:, 1] = np.sign(p[:, 1]) * np.minimum(abs(p[:, 1]) - 1.5, y)
            return q
        e = np.stack([a[k], b[k]], 1)
        add(fixed, "Bay15181C", wall(e, lambda p: p, lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * np.minimum(abs(p[:, 1]) - .5, 85.6), p[:, 2]], lambda p: out(p, 83.6, 5), lambda p: out(p, deep, 5)))
        add(fixed, "Bay131920", wall(e, lambda p: out(p, deep, 5), lambda p: np.c_[out(p, deep, 5)[:, :2], np.full(len(p), 18.4)]))


def post(side):
    """Pillar behind the door, under the dark band between the two side windows."""
    R = [np.array([(x - 4.5, side * (y - 7), z), (x + 4.5, side * (y - 7), z), (x + 4.5, side * y, z), (x - 4.5, side * y, z)], float)
         for x, y, z in ((-59, 78, 19), (-67, 79, 40), (-75.5, 79, 57), (-78, 77, 75), (-71, 70, 90), (-69, 62, 104), (-67.5, 54, 115))]
    out = []
    for p, q in zip(R, R[1:]):
        mid = (p.mean(0) + q.mean(0)) / 2
        for i in range(4):
            j = (i + 1) % 4
            out.append(faces([[p[i], p[j], q[j]], [p[i], q[j], q[i]]], mid))
    t = np.vstack(out)
    return faces(held(t[:, :, :3].reshape(-1, 3), WELLS, 3).reshape(-1, 3, 3))


def engine(under, lod):
    """Straight six along the car: ribbed dark cam covers, plug cover, intake on the left, two turbos and their pipe on the right."""
    B = lambda slot, lo, hi: add(under, slot, box(lo, hi))
    B("Bay414D59", (98, -13, 46), (172, 13, 68))
    B("Bay252D38", (100, -13.5, 68), (170, 13.5, 72))
    B("Bay2F6A8C", (103, -3, 72), (167, 3, 73.4))
    for y in (-11.4, 5.4):
        B("Bay9EAAB6", (101, y, 72), (168, y + 6, 74.2))
    B("Bay9EAAB6", (106, -34, 58), (162, -25, 68))
    for x in np.arange(108, 160, 9.2 * (1 + (lod > 0))):
        B("Bay9EAAB6", (x, -26, 61), (x + 5, -12, 66))
    for x in (118, 138):
        B("Bay7C828A", (x, 18, 50), (x + 13, 30, 62))
    B("aluminium", (112, 13, 62), (158, 18, 68))
    B("aluminium", (150, 20, 56), (184, 26, 62))
    B("Bay121820", (184, -32, 42), (190, 32, 64))
    B("Bay252D38", (193, -38, 42), (198, 38, 60))
    B("Bay131920", (100, 26, 58), (116, 41, 72))
    B("BayD8DFE4", (168, -41, 50), (182, -33, 64))


def tidy(main):
    """Hair-thin faces lie the same on the skin and on its back: the game would show the wrong one."""
    turn = lambda t: [tuple(sorted(map(tuple, f))) for f in t[:, :, :3].round(2).tolist()]
    thin = lambda t: np.linalg.norm(np.cross(t[:, 1, :3] - t[:, 0, :3], t[:, 2, :3] - t[:, 0, :3]), axis=1) < .25
    skin = {f for f, small in zip(turn(main["paint"]), thin(main["paint"])) if small}
    main[LINING] = main[LINING][~np.array([small and f in skin for f, small in zip(turn(main[LINING]), thin(main[LINING]))])]


def finish(body, groups, shell, lod):
    main = body["Body"]
    tidy(main)
    rim = wheel(lod)
    for name, pv in WHEELS.items():
        for key, t in rim.items():
            t = (t if pv[1] > 0 else flip(t)).copy()
            t[:, :, :3] += pv
            add(body[name], key, t)
    for part, slot, t in whole(lod):
        add(body[part], slot, t)
    wells(main, shell, 2.4 if lod == 2 else .5)
    # door openings: dark walls from the shut lines to the cabin
    e = edges(groups["Front"])
    e = e[e[:, :, 2].max(1) < 92]
    add(main, "Bay1C2026", wall(e, lambda p: p - np.sign(p) * [0, 1.2, 0], lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * 62, p[:, 2]]))
    for side in (-1, 1):
        add(main, LINING, post(side))
    for lo, hi in (((-158, -58, 18.4), (-86, 58, 19.6)), ((-88, -79, 18.4), (93, 79, 19.6)), ((92, -45, 18.0), (167, 45, 19.2)), ((166, -66, 16.4), (203, 66, 17.6))):
        add(main, "Bay131920", box(lo, hi))
    # dark floor behind the rear bumper: it climbs with the edge of the paint
    R = [[(x, -y, z), (x, y, z), (x, y, z + 4), (x, -y, z + 4)] for x, y, z in ((-157, 58, 18.4), (-165, 71, 20.6), (-185, 70, 23.4), (-203, 67, 26.6))]
    add(main, "Bay131920", loft(R, (True, True)))
    items = [(k, pv, body[k]) for k, pv in PIVOTS.items()]
    bay = [(k, v, {}) for k, v in BAY.items()]
    under = bay[0][2]
    whole_edge = lambda e: e[np.linalg.norm(e[:, 0, :2] - e[:, 1, :2], axis=1) > .05]
    # bonnet: inward first, the wheel well stands right beside the bay
    e = whole_edge(edges(groups["Hood"]))
    ledge = lambda p, z=None: np.c_[np.clip(p[:, 0], 92, 200), np.clip(p[:, 1], -43.5, 43.5), p[:, 2] - 2.6 if z is None else np.full(len(p), z)]
    add(under, LINING, wall(e, lambda p: p - [0, 0, 1.3], ledge, lambda p: ledge(p, 40)))
    add(under, "Bay1C2026", box((91, -43.8, 39), (201, 43.8, 40)))
    # tailgate opening: a lip all round, side walls down to the luggage floor, open to the cabin in front
    e = whole_edge(edges(groups["Boot"]))
    start = lambda p: p + np.c_[1.4 * back(p), np.zeros(len(p)), -1.3 * (1 - back(p))]
    room = lambda p: np.sign(p[:, 1]) * np.minimum(abs(p[:, 1]), np.interp(p[:, 0], [-206, -170, -105, -96, -84], [58, 58, 55, 50, 44]))
    lip = lambda p: np.c_[np.clip(p[:, 0], -205, -86), room(p), p[:, 2] - 3.2 * (1 - back(p))]
    side = lambda p: np.clip((-p[:, 0] - 99) / 4, 0, 1)
    foot = lambda p: np.c_[np.clip(p[:, 0], -205, -88), room(p), (p[:, 2] - 5) * (1 - side(p)) + 52. * side(p)]
    add(under, LINING, wall(e, start, lip, foot))
    add(under, "Bay1C2026", box((-206, -59, 51), (-106, 59, 52)))
    # back of the rear seats
    add(under, LINING, box((-109, -56, 51), (-106.5, 56, 86)))
    engine(under, lod)
    for hand in (-1, 1):
        for i, (label, slot, lo, hi, w) in enumerate((("base", "Bay414D59", 54, 74, 1.1), ("rod", "aluminium", 62, 81.5, .6))):
            y = hand * 41
            add(bay[1 + (hand > 0) * 2 + i][2], slot, box((128 - w, y - w, lo), (128 + w, y + w, hi)))
        add(body["Hood"], LINING, box((125.5, hand * 41 - 2.5, 80.6), (130.5, hand * 41 + 2.5, 83.0)))
    cabin(items, lod, WELLS)
    # the lining of the door stops short of its front corner, where a pinhole showed the street
    for hand in (-1, 1):
        q = [np.array(v, float) * [1, hand, 1] for v in ((44, 77.6, 81), (54, 77.6, 81), (54, 77.0, 84.4), (44, 76.2, 86.2))]
        add(body["Front1" if hand > 0 else "Front-1"], LINING, twosided(faces([[q[0], q[1], q[2]], [q[0], q[2], q[3]]])))
    return (("sopra", items), ("sopraBay", bay))
