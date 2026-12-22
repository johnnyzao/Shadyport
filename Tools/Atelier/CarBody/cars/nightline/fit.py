"""How the coupe shell becomes the game car: two long doors, bonnet, boot lid with the wing, wells, cabin and wheels."""
import sys

sys.path.insert(0, "../../Tools/Atelier")
import numpy as np
from soup import *
from extras import box, extras, whole
from cabin import cabin, held
from car import AXLES, RADIUS
from wheel import wheel

NAMES = ["Body", "Front", "Hood", "Boot"]
PAIRED = ("Front",)
LINING = "Bay242932"
FOLD_FOLLOWS = True
JAMB = "onyx"
FOLD_BACK = True  # the street showed as a pale line in the door gap, seen through the glass
SLOT = ["paint", "Bay121820", "Bay27384C", "Bay131920", "BayD9772B", "ruby", "window"]
TRACK = (73.6, 74.4)  # tyres 245 wide: their side stays two centimetres inside the wings
WHEELS = {"Roda_" + ("D", "T")[i] + ("E" if s < 0 else "D"): (x, s * TRACK[i], RADIUS) for i, x in enumerate(AXLES) for s in (-1, 1)}
PIVOTS = {"Body": (0, 0, 0), **WHEELS, "Hood": (95, 0, 92), "Front-1": (75, -83, 65), "Front1": (75, 83, 65), "Boot": (-167, 0, 99)}
BAY = {"Body": (0, 0, 0)}
for side in (-1, 1):
    BAY[f"base{side}"] = (128, side * 41, 56)
    BAY[f"rod{side}"] = (128, side * 41, 86.5)
ARCHES = ((136.4, 31.8, 36.6, 43.5), (-129.9, 31.2, 36.6, 60))  # centre, radius, depth of the inner wall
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
        q[:, 0] += 3.2 * np.clip((98 - p[:, 2]) / 6, 0, 1)
        q[:, 2] -= 2.0 * np.clip((p[:, 2] - 88) / 6, 0, 1)
    else:
        q[:, 1] += np.clip((102 - p[:, 2]) * .27, 1.8, 8.)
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
            q[:, 1] = np.sign(p[:, 1]) * y
            return q
        e = np.stack([a[k], b[k]], 1)
        add(fixed, "Bay15181C", wall(e, lambda p: p, lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * np.minimum(abs(p[:, 1]) - .5, 83.6), p[:, 2]], lambda p: out(p, 81.6, 5), lambda p: out(p, deep, 5)))
        add(fixed, "Bay131920", wall(e, lambda p: out(p, deep, 5), lambda p: np.c_[out(p, deep, 5)[:, :2], np.full(len(p), 17.4)]))


def post(side):
    """Pillar behind the door, under the dark band between the two side windows."""
    R = [np.array([(x - 4.5, side * (y - 7), z), (x + 4.5, side * (y - 7), z), (x + 4.5, side * y, z), (x - 4.5, side * y, z)], float)
         for x, y, z in ((-53, 78, 19), (-61, 79, 60), (-60.5, 77, 80), (-53, 70, 95), (-49, 60, 114), (-45.6, 50, 128))]
    out = []
    for p, q in zip(R, R[1:]):
        mid = (p.mean(0) + q.mean(0)) / 2
        for i in range(4):
            j = (i + 1) % 4
            out.append(faces([[p[i], p[j], q[j]], [p[i], q[j], q[i]]], mid))
    t = np.vstack(out)
    return faces(held(t[:, :, :3].reshape(-1, 3), WELLS, 3).reshape(-1, 3, 3))


def engine(under, lod):
    """Straight six along the car: two red cam covers, the intake on the left, twin turbo pipes on the right."""
    B = lambda slot, lo, hi: add(under, slot, box(lo, hi))
    B("Bay414D59", (108, -15, 48), (182, 15, 74))
    for y in (-14, 4.5):
        B("BayB7252C", (110, y, 74), (178, y + 9.5, 80.5))
    B("Bay131920", (112, -4.2, 74), (176, 4.2, 79.4))
    B("Bay9EAAB6", (112, -34, 66), (176, -25, 75))
    for x in np.arange(115, 175, 10.6 * (1 + (lod > 0))):
        B("Bay9EAAB6", (x, -26, 68), (x + 5, -14, 72.4))
    for x in (124, 152):
        B("Bay7C828A", (x, 20, 58), (x + 12, 33, 69))
    B("aluminium", (112, 17, 70), (186, 21, 73.6))
    B("Bay121820", (184, -30, 46), (190, 30, 74))
    B("Bay252D38", (194, -40, 46), (199, 40, 72))
    B("Bay131920", (108, 28, 64), (122, 42, 78))
    B("BayD8DFE4", (180, -42, 58), (192, -33, 73))


def tidy(main):
    """Two spots at the rear corner that the shared build cannot know about."""
    # the shelf of the bumper dies out at the corner: calm shading instead of a knot of small creases
    t = main["paint"]
    p = t[:, :, :3] * [1, 0, 1] + abs(t[:, :, :3]) * [0, 1, 0]
    d = np.linalg.norm((p - (-216, 79, 62)) * [1, .8, 1], axis=2)
    for side in (-1, 1):
        a = np.argwhere((d < 19) & (t[:, :, 1] * side > 0))
        q, n = t[a[:, 0], a[:, 1], :3], t[a[:, 0], a[:, 1], 3:6].copy()
        w = np.exp(-((q[:, None] - q[None]) ** 2).sum(2) / 2 / 4 ** 2)
        m = w @ n
        m /= np.linalg.norm(m, axis=1)[:, None]
        k = np.clip((17 - d[a[:, 0], a[:, 1]]) / 13, 0, 1)[:, None]
        k = k * k * (3 - 2 * k)
        m = n * (1 - k) + m * k
        t[a[:, 0], a[:, 1], 3:6] = m / np.linalg.norm(m, axis=1)[:, None]
    # the lens is one calm curve: its shading must not lean up into the bonnet
    t = main["Bay27384C"]
    for side in (-1, 1):
        m = np.sign(t[:, :, 1].mean(1)) == side
        x = t[m].astype(float)
        g = np.cross(x[:, 2, :3] - x[:, 0, :3], x[:, 1, :3] - x[:, 0, :3])
        g *= np.sign((g * x[:, :, 3:6].sum(1)).sum(1))[:, None]
        area = np.linalg.norm(g, axis=1)
        base = lambda p: np.stack([np.ones(p.shape[:-1]), p[..., 1] / 60, p[..., 2] / 65, (p[..., 1] / 60) ** 2], -1)
        w = np.sqrt(area)[:, None]
        k = np.linalg.lstsq(base(x[:, :, :3].mean(1)) * w, g / area[:, None] * w, rcond=None)[0]
        n = base(x[:, :, :3]) @ k
        x[:, :, 3:6] = n / np.linalg.norm(n, axis=2, keepdims=True)
        t[m] = x
    # the ledge under the corner of the boot lid must not come through the lid
    for slot in ("onyx", LINING):
        p = main[slot][:, :, :3]
        p[(p[:, :, 0] < -211.5) & (p[:, :, 0] > -213.3) & (abs(p[:, :, 1]) > 53) & (abs(p[:, :, 1]) < 55.6) & (p[:, :, 2] > 95.7), 2] = 94.9
    # hair-thin faces on the centre line and at the tip of an arch, the same on the skin and on its back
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
    e = e[e[:, :, 2].max(1) < 96]
    add(main, "Bay1C2026", wall(e, lambda p: p - np.sign(p) * [0, 1.2, 0], lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * 62, p[:, 2]]))
    for side in (-1, 1):
        add(main, LINING, post(side))
    for lo, hi in (((-210, -58, 17.4), (-86, 58, 18.8)), ((-88, -82, 17.4), (94, 82, 18.8)), ((93, -42.5, 17.4), (206, 42.5, 18.8)), ((174, -62, 13.6), (205, 62, 14.8))):
        add(main, "Bay131920", box(lo, hi))
    add(main, LINING, faces(held(box((-164, -57, 95), (-106, 57, 97))[:, :, :3].reshape(-1, 3), (), 3).reshape(-1, 3, 3)))
    items = [(k, pv, body[k]) for k, pv in PIVOTS.items()]
    bay = [(k, v, {}) for k, v in BAY.items()]
    under = bay[0][2]
    whole_edge = lambda e: e[np.linalg.norm(e[:, 0, :2] - e[:, 1, :2], axis=1) > .05]
    # bonnet: inward first, the wheel well stands right beside the bay
    e = whole_edge(edges(groups["Hood"]))
    ledge = lambda p, z=None: np.c_[np.clip(p[:, 0], 100, 204), np.clip(p[:, 1], -42.5, 42.5), p[:, 2] - 2.6 if z is None else np.full(len(p), z)]
    add(under, LINING, wall(e, lambda p: p - [0, 0, 1.3], ledge, lambda p: ledge(p, 42)))
    add(under, "Bay1C2026", box((99, -43.5, 41), (205, 43.5, 42)))
    # boot: the floor runs on forward under the shelf
    e = whole_edge(edges(groups["Boot"]))
    start = lambda p: p + np.c_[1.4 * np.clip((96 - p[:, 2]) / 4, 0, 1), np.zeros(len(p)), -1.3 * np.clip((p[:, 2] - 92) / 4, 0, 1)]
    tub = lambda p, z=None: np.c_[np.clip(p[:, 0], -208, -168) + 0 * p[:, 0], np.clip(p[:, 1], -52, 52), p[:, 2] - 2.6 if z is None else np.full(len(p), z)]
    foot = lambda p: np.c_[np.where(p[:, 0] > -200, -128., -208.), np.clip(p[:, 1], -52, 52), np.full(len(p), 38.)]
    add(under, LINING, wall(e, start, tub, lambda p: tub(p, 66), foot))
    add(under, "Bay1C2026", box((-209, -53, 37), (-127, 53, 38)))
    engine(under, lod)
    for side in (-1, 1):
        for i, (label, slot, lo, hi, w) in enumerate((("base", "Bay414D59", 56, 78, 1.1), ("rod", "aluminium", 62, 86.5, .6))):
            y = side * 41
            add(bay[1 + (side > 0) * 2 + i][2], slot, box((128 - w, y - w, lo), (128 + w, y + w, hi)))
        add(body["Hood"], LINING, box((125.5, side * 41 - 2.5, 85.2), (130.5, side * 41 + 2.5, 88)))
    cabin(items, lod, WELLS)
    return (("nightline", items), ("nightlineBay", bay))
