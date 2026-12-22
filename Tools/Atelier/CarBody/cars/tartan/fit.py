"""How the hatchback shell becomes the game car: four doors, bonnet, tailgate, wells, cabin and wheels."""
import sys

sys.path.insert(0, "../../Tools/Atelier")
import numpy as np
from soup import *
from extras import box, extras, joints, whole
from cabin import cabin
from wheel import wheel

NAMES = ["Body", "Front", "Rear", "Hood", "Boot"]
PAIRED = ("Front", "Rear")
LINING = "Bay242932"
FOLD_FOLLOWS = True
JAMB = "onyx"  # dark shut lines, and nothing light over the flush windows
SLOT = ["paint", "Bay121820", "Bay27384C", "Bay131920", "BayECF6FF", "ruby", "window"]
WHEELS = {"Roda_DE": (127.9, -76.9, 32), "Roda_DD": (127.9, 76.9, 32), "Roda_TE": (-134.6, -75.8, 32), "Roda_TD": (-134.6, 75.8, 32)}
PIVOTS = {"Body": (0, 0, 0), **WHEELS, "Hood": (103, 0, 93), "Front-1": (82, -84, 70), "Front1": (82, 84, 70), "Rear-1": (-27, -86, 70), "Rear1": (-27, 86, 70), "Boot": (-152, 0, 133)}
BAY = {"Body": (0, 0, 0)}
for side in (-1, 1):
    BAY[f"base{side}"] = (134, side * 42, 50)
    BAY[f"rod{side}"] = (134, side * 42, 87.5)
ARCHES = ((127.9, 31.0, 35.4, 48), (-134.2, 30.6, 35.4, 60))  # centre, radius, depth of the inner wall
WELLS = [(h, r, w + 5, d) for h, r, w, d in ARCHES]


def split(key, x):
    return [(key, x)]


def backed(centre):
    return centre[:, 0] < 165


def mapped(part, slot):
    return False


def inset(label, p):
    q = p.copy()
    if label == "Hood":
        q[:, 2] -= 2.2
    elif label == "Boot":
        q[:, 0] += 3.4
        q[:, 1] *= .975
        q[:, 2] -= 1.8 * np.clip((p[:, 2] - 122) / 8, 0, 1)
    else:
        q[:, 1] += np.clip((106 - p[:, 2]) * .27, 1.8, 8.)
    return q


def twosided(t):
    back = t[:, ::-1].copy()
    back[:, :, 3:6] *= -1
    return np.vstack([t, back])


def wall(e, *rings):
    """Bands that carry a border through one shape after the other."""
    a, b = e.transpose(1, 0, 2)
    o = []
    for f, g in zip(rings, rings[1:]):
        o.append(twosided(strip(f(a), f(b), g(b), g(a))))
    return np.vstack(o)


def wells(fixed, shell):
    a, b = edges(shell).transpose(1, 0, 2)
    for h, r, wide, deep in ARCHES:
        on = lambda p: (abs(np.hypot(p[:, 0] - h, p[:, 2] - r) - wide) < .5) & (p[:, 2] > r - 1) | (abs(abs(p[:, 0] - h) - wide) < .5) & (p[:, 2] < r + 1)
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
        add(fixed, "Bay15181C", wall(e, lambda p: p, lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * np.minimum(abs(p[:, 1]) - .5, 84), p[:, 2]], lambda p: out(p, 82, 5), lambda p: out(p, deep, 5)))
        add(fixed, "Bay131920", wall(e, lambda p: out(p, deep, 5), lambda p: np.c_[out(p, deep, 5)[:, :2], np.full(len(p), 17.4)]))


def finish(body, groups, shell, lod):
    main = body["Body"]
    rim = wheel(lod)
    for name, pv in WHEELS.items():
        for key, t in rim.items():
            t = t if pv[1] > 0 else flip(t)
            t = t.copy()
            t[:, :, :3] += pv
            add(body[name], key, t)
    for part, slot, t in whole(lod):
        add(body[part], slot, t)
    if lod < 2:
        for t in joints(shell):
            add(main, "onyx", t)
    wells(main, shell)
    # door openings: dark walls from the shut lines to the cabin
    doors = np.vstack([groups["Front"], groups["Rear"]])
    e = edges(doors)
    e = e[e[:, :, 2].max(1) < 100]
    add(main, "Bay1C2026", wall(e, lambda p: p - np.sign(p) * [0, 1.2, 0], lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * 60, p[:, 2]]))
    for lo, hi in (((-182, -58, 20), (-92, 58, 21.4)), ((-94, -83, 17.4), (87, 83, 18.8)), ((86, -47, 17.4), (200, 47, 18.8))):
        add(main, "Bay131920", box(lo, hi))
    items = [(k, pv, body[k]) for k, pv in PIVOTS.items()]
    bay = [(k, v, {}) for k, v in BAY.items()]
    under = bay[0][2]
    # bonnet: inward first, the wheel well stands right beside the bay
    e = edges(groups["Hood"])
    e = e[np.linalg.norm(e[:, 0, :2] - e[:, 1, :2], axis=1) > .05]
    ledge = lambda p, z=None: np.c_[np.clip(p[:, 0], 110, 188), np.clip(p[:, 1], -46.5, 46.5), p[:, 2] - 2.6 if z is None else np.full(len(p), z)]
    add(under, LINING, wall(e, lambda p: p - [0, 0, 1.3], ledge, lambda p: ledge(p, 46)))
    add(under, "Bay1C2026", box((109, -47.5, 45), (189, 47.5, 46)))
    # tailgate: a frame round the glass, a tub below it
    e = edges(groups["Boot"])
    e = e[~((e[:, :, 0].max(1) < -172) & (e[:, :, 2].min(1) > 130))]  # a hair crack on the trailing edge is no opening
    high = e[:, :, 2].min(1) > 97
    frame = lambda p: p + np.c_[np.full(len(p), 5.), -np.sign(p[:, 1]) * 4 * (abs(p[:, 1]) > 48), -4 * np.clip((p[:, 2] - 125) / 6, 0, 1)]
    start = lambda p: p + np.c_[np.full(len(p), 1.2), np.zeros((len(p), 2))]
    add(under, LINING, wall(e[high], start, frame))
    tub = lambda p, z=None: np.c_[np.clip(p[:, 0] + 8, -198, -124), np.clip(p[:, 1], -56, 56), p[:, 2] if z is None else np.full(len(p), z)]
    add(under, LINING, wall(e[~high], start, tub, lambda p: tub(p, 45)))
    for s in (-1, 1):  # side trim of the luggage room and the shelf over it
        lo, hi = sorted((s * 56, s * 57.4))
        add(under, LINING, box((-184, lo, 45), (-118, hi, 97)))
    add(under, LINING, box((-198, -57, 44), (-118, 57, 45)))
    add(under, "Bay252D38", box((-176, -57, 95.6), (-118, 57, 97)))
    add(body["Boot"], LINING, box((-190.5, -44, 68), (-188.5, 44, 92)))
    add(body["Boot"], "Bay414D59", box((-188.6, -11, 66), (-187, 11, 69)))
    for s in (-1, 1):
        add(body["Hood"], LINING, box((131.5, s * 42 - 2.5, 86), (136.5, s * 42 + 2.5, 88.6)))
    cabin(items, bay, lod, WELLS)
    return (("tartan", items), ("tartanBay", bay))
