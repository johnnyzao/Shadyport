"""How the coupe shell becomes the game car: two long doors, bonnet, boot lid with the wing, wells, cabin and wheels."""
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
SLOT = ["paint", "Bay121820", "Bay8B98A6", "Bay131920", "amber", "ruby", "window"]
TRACK = (73.4, 73.4)  # tyres 205 wide: their side stays two centimetres inside the wings
WHEELS = {"Roda_" + ("D", "T")[i] + ("E" if s < 0 else "D"): (x, s * TRACK[i], RADIUS) for i, x in enumerate(AXLES) for s in (-1, 1)}
PIVOTS = {"Body": (0, 0, 0), **WHEELS, "Hood": (90.6, 0, 87), "Front-1": (74, -82.5, 60), "Front1": (74, 82.5, 60), "Boot": (-151.5, 0, 92.6)}
BAY = {"Body": (0, 0, 0)}
for side in (-1, 1):
    BAY[f"base{side}"] = (128, side * 41, 54)
    BAY[f"rod{side}"] = (128, side * 41, 79.5)
ARCHES = ((*WF, 44.5), (*WR, 60))  # centre, radius, depth of the inner wall
WELLS = [(h, r, w + 5, d) for h, r, w, d in ARCHES]


def split(key, x):
    return [(key, x)]


def backed(centre):
    return centre[:, 0] < 175


def mapped(part, slot):
    return False


def inset(label, p):
    q = p.copy()
    if label == "Hood":
        q[:, 2] -= 2.2
    elif label == "Boot":
        k = np.clip((-p[:, 0] - 201) / 5, 0, 1)  # the tail face goes forward, the deck goes down
        q[:, 0] += 3.0 * k
        q[:, 2] -= 2.0 * (1 - k)
    else:
        q[:, 1] += np.clip((96 - p[:, 2]) * .27, 1.8, 8.)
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
        add(fixed, "Bay15181C", wall(e, lambda p: p, lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * np.minimum(abs(p[:, 1]) - .5, 82.8), p[:, 2]], lambda p: out(p, 80.8, 5), lambda p: out(p, deep, 5)))
        add(fixed, "Bay131920", wall(e, lambda p: out(p, deep, 5), lambda p: np.c_[out(p, deep, 5)[:, :2], np.full(len(p), 18.4)]))


def post(side):
    """Pillar behind the door, under the dark band between the two side windows."""
    R = [np.array([(x - 4.5, side * (y - 7), z), (x + 4.5, side * (y - 7), z), (x + 4.5, side * y, z), (x - 4.5, side * y, z)], float)
         for x, y, z in ((-57, 76, 19), (-60, 77, 56), (-60, 75, 75), (-57, 70, 89), (-55, 62, 106), (-53, 53, 119))]
    out = []
    for p, q in zip(R, R[1:]):
        mid = (p.mean(0) + q.mean(0)) / 2
        for i in range(4):
            j = (i + 1) % 4
            out.append(faces([[p[i], p[j], q[j]], [p[i], q[j], q[i]]], mid))
    t = np.vstack(out)
    return faces(held(t[:, :, :3].reshape(-1, 3), WELLS, 3).reshape(-1, 3, 3))


def engine(under, lod):
    """Straight four along the car: dark cam cover with a bright spine, the intake on the left, turbo and heat shield on the right."""
    B = lambda slot, lo, hi: add(under, slot, box(lo, hi))
    B("Bay414D59", (108, -14, 46), (166, 14, 69))
    B("Bay252D38", (110, -13, 69), (163, 13, 74.4))
    B("BayB7252C", (113, -3.4, 74.4), (160, 3.4, 75.2))
    for y in (-10.4, 6.4):
        B("Bay9EAAB6", (112, y, 74.4), (161, y + 4, 75))
    B("Bay9EAAB6", (112, -33, 60), (160, -24, 69))
    for x in np.arange(114, 158, 11.6 * (1 + (lod > 0))):
        B("Bay9EAAB6", (x, -25, 62), (x + 6, -13, 67.4))
    B("Bay7C828A", (128, 18, 52), (146, 32, 66))
    B("aluminium", (122, 15, 64), (152, 19, 71))
    B("aluminium", (150, 20, 57), (179, 26, 63))
    B("Bay121820", (178, -30, 42), (184, 30, 66))
    B("Bay252D38", (187, -39, 42), (192, 39, 62))
    B("Bay131920", (104, 27, 58), (118, 41, 74))
    B("BayD8DFE4", (170, -41, 52), (182, -33, 66))


def tidy(main):
    """The headlamp glass is one calm curve, and hair-thin faces lie the same on the skin and on its back."""
    t = main["Bay8B98A6"]
    for side in (-1, 1):
        m = np.sign(t[:, :, 1].mean(1)) == side
        x = t[m].astype(float)
        g = np.cross(x[:, 2, :3] - x[:, 0, :3], x[:, 1, :3] - x[:, 0, :3])
        g *= np.sign((g * x[:, :, 3:6].sum(1)).sum(1))[:, None]
        area = np.linalg.norm(g, axis=1)
        base = lambda p: np.stack([np.ones(p.shape[:-1]), p[..., 1] / 60, p[..., 2] / 60, (p[..., 1] / 60) ** 2, (p[..., 1] / 60) ** 3], -1)
        w = np.sqrt(area)[:, None]
        k = np.linalg.lstsq(base(x[:, :, :3].mean(1)) * w, g / area[:, None] * w, rcond=None)[0]
        n = base(x[:, :, :3]) @ k
        x[:, :, 3:6] = n / np.linalg.norm(n, axis=2, keepdims=True)
        t[m] = x
    # the fold behind the grille would come up through the bonnet
    for key in (JAMB, LINING):
        c = main[key][:, :, :3].max(1)
        main[key] = main[key][~((c[:, 0] > 200) & (abs(c[:, 1]) < 38) & (c[:, 2] > 62.9))]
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
    e = e[e[:, :, 2].max(1) < 89]
    add(main, "Bay1C2026", wall(e, lambda p: p - np.sign(p) * [0, 1.2, 0], lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * 62, p[:, 2]]))
    for side in (-1, 1):
        add(main, LINING, post(side))
    for lo, hi in (((-158, -58, 18.4), (-86, 58, 19.6)), ((-88, -78, 18.4), (93, 78, 19.6)), ((92, -44, 18.4), (167, 44, 19.6)), ((166, -66, 18.8), (201, 66, 20))):
        add(main, "Bay131920", box(lo, hi))
    # dark floor behind the rear bumper: it climbs with the edge of the paint
    R = [[(x, -y, z), (x, y, z), (x, y, z + 4), (x, -y, z + 4)] for x, y, z in ((-157, 58, 18.4), (-165, 72, 20.6), (-185, 70, 23.4), (-202, 64, 26.4))]
    add(main, "Bay131920", loft(R, (True, True)))
    add(main, LINING, faces(held(box((-158, -56, 86.5), (-104, 56, 88.5))[:, :, :3].reshape(-1, 3), (), 3).reshape(-1, 3, 3)))
    items = [(k, pv, body[k]) for k, pv in PIVOTS.items()]
    bay = [(k, v, {}) for k, v in BAY.items()]
    under = bay[0][2]
    whole_edge = lambda e: e[np.linalg.norm(e[:, 0, :2] - e[:, 1, :2], axis=1) > .05]
    # bonnet: inward first, the wheel well stands right beside the bay
    e = whole_edge(edges(groups["Hood"]))
    ledge = lambda p, z=None: np.c_[np.clip(p[:, 0], 96, 198), np.clip(p[:, 1], -43.5, 43.5), p[:, 2] - 2.6 if z is None else np.full(len(p), z)]
    add(under, LINING, wall(e, lambda p: p - [0, 0, 1.3], ledge, lambda p: ledge(p, 40)))
    add(under, "Bay1C2026", box((95, -43.8, 39), (199, 43.8, 40)))
    # boot: the floor runs on forward under the shelf
    e = whole_edge(edges(groups["Boot"]))
    back = lambda p: np.clip((-p[:, 0] - 201) / 5, 0, 1)
    start = lambda p: p + np.c_[1.4 * back(p), np.zeros(len(p)), -1.3 * (1 - back(p))]
    tub = lambda p, z=None: np.c_[np.clip(p[:, 0], -203, -169), np.clip(p[:, 1], -53, 53), p[:, 2] - 2.6 if z is None else np.full(len(p), z)]
    foot = lambda p: np.c_[np.where(p[:, 0] > -200, -128., -203.), np.clip(p[:, 1], -53, 53), np.full(len(p), 36.)]
    add(under, LINING, wall(e, start, tub, lambda p: tub(p, 62), foot))
    add(under, "Bay1C2026", box((-204, -54, 35), (-127, 54, 36)))
    engine(under, lod)
    for side in (-1, 1):
        for i, (label, slot, lo, hi, w) in enumerate((("base", "Bay414D59", 54, 72, 1.1), ("rod", "aluminium", 60, 79.5, .6))):
            y = side * 41
            add(bay[1 + (side > 0) * 2 + i][2], slot, box((128 - w, y - w, lo), (128 + w, y + w, hi)))
        add(body["Hood"], LINING, box((125.5, side * 41 - 2.5, 78.6), (130.5, side * 41 + 2.5, 80.8)))
    cabin(items, lod, WELLS)
    return (("kouki", items), ("koukiBay", bay))
