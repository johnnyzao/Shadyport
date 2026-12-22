"""How the pickup shell becomes the game car: four doors, bonnet, tailgate that drops, wells, cabin, open bed and wheels."""
import sys

sys.path.insert(0, "../../Tools/Atelier")
import numpy as np
from soup import *
from detail import depth, inside_of
import car
from body import Border, bed, bumper, cab_back, underbody
from extras import box, extras, whole
from cabin import cabin
from wheel import RADIUS, wheel

NAMES = ["Body", "Front", "Rear", "Hood", "Boot"]
PAIRED = ("Front", "Rear")
LINING = "Bay242932"
FOLD_FOLLOWS = True
FOLD_BACK = True
JAMB = "onyx"
SLOT = ["paint", "Bay1A1C1F", "Bay20262D", "Bay0E0F12", "BayECF6FF", "ruby", "window"]
WHEELS = {"Roda_DE": (199.1, -87.25, RADIUS), "Roda_DD": (199.1, 87.25, RADIUS), "Roda_TE": (-180.0, -86.45, RADIUS), "Roda_TD": (-180.0, 86.45, RADIUS)}
HINGE = (-284.6, 0, 91.4)  # bottom of the tailgate
PIVOTS = {"Body": (0, 0, 0), **WHEELS, "Hood": (172, 0, 144), "Front-1": (143, -98, 95), "Front1": (143, 98, 95), "Rear-1": (30, -99, 95), "Rear1": (30, 99, 95), "Boot": HINGE}
BAY = {"Body": (0, 0, 0)}
for side in (-1, 1):
    BAY[f"base{side}"] = (203, side * 43, 101)
    BAY[f"rod{side}"] = (203, side * 43, 138.5)
ARCHES = ((197.4, 46.0, 51.0, 51), (-181.0, 48.0, 50.0, 67))  # centre, height where the round part begins, half width, depth of the inner wall
WELLS = [(h, r, w + 8, d) for h, r, w, d in ARCHES]


def split(key, x):
    return [(key, x)]


def backed(centre):
    return (centre[:, 0] < 255) & (centre[:, 0] > -80)


def mapped(part, slot):
    return False


def inset(label, p):
    q = p.copy()
    if label == "Hood":
        q[:, 2] -= 2.4
    elif label == "Boot":
        q[:, 0] = np.maximum(p[:, 0] + .5, -284.0)
        q[:, 1] *= .985
    else:
        q[:, 1] += np.clip((144 - p[:, 2]) * .2, 4., 8.)
    return q


def twosided(t):
    back = t[:, ::-1].copy()
    back[:, :, 3:6] *= -1
    return np.vstack([t, back])


def wall(e, *rings):
    """Bands that carry a border through one shape after the other."""
    a, b = e.transpose(1, 0, 2)
    return np.vstack([twosided(strip(f(a), f(b), g(b), g(a))) for f, g in zip(rings, rings[1:])])


def near(p, line):
    """Distance of each point to a line of the design."""
    a, d = line[:-1], np.diff(line, axis=0)
    t = np.clip(((p[:, None] - a) * d).sum(2) / np.maximum((d * d).sum(1), 1e-9), 0, 1)
    return np.linalg.norm(p[:, None] - a - t[:, :, None] * d, axis=2).min(1)


def wells(fixed, shell):
    e = edges(shell)
    for (h, r, wide, deep), line in zip(ARCHES, (car.ARCHF, car.ARCHR)):
        on = lambda p: near(p[:, [0, 2]], line) < 1.6
        k = on(e[:, 0]) & on(e[:, 1]) & (abs(e[:, :, 1]).min(1) > 60)

        def out(p, y, more):
            q = p.copy()
            d = p[:, [0, 2]] - [h, r]
            up = d[:, 1] > 0
            n = np.maximum(np.hypot(*d.T), 1)
            q[:, 0] = p[:, 0] + np.where(up, d[:, 0] / n, np.sign(d[:, 0])) * more
            q[:, 2] = p[:, 2] + np.where(up, d[:, 1] / n, 0) * more
            q[:, 1] = np.sign(p[:, 1]) * y
            return q
        q = e[k]
        add(fixed, "Bay15181C", wall(q, lambda p: p, lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * (abs(p[:, 1]) - 2.5), p[:, 2]], lambda p: out(p, np.minimum(94, abs(p[:, 1]) - 2.5), 3), lambda p: out(p, deep, 3)))
        add(fixed, "Bay131920", wall(q, lambda p: out(p, deep, 3), lambda p: np.c_[out(p, deep, 3)[:, :2], np.full(len(p), 36. if h > 0 else 50.)]))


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
    wells(main, shell)
    border = Border(shell)
    cab_back(main, border, lod)
    bed(main, border, lod)
    bumper(main, lod)
    underbody(main, ARCHES, lod)
    # lower edge of the sides: in to the floor
    e = edges(shell)
    line = car.BOTTOM()
    k = (near(e[:, :, [0, 2]].reshape(-1, 2), line).reshape(-1, 2).max(1) < .8) & (abs(e[:, :, 1]).min(1) > 70) & (e[:, :, 2].max(1) < 87)
    low = e[k]
    cab = low[:, :, 0].min(1) > -82
    add(main, "Bay131920", wall(low[cab], lambda p: p, lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * np.minimum(abs(p[:, 1]), 84), p[:, 2] - .2]))
    add(main, "Bay131920", wall(low[~cab], lambda p: p, lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * 80, p[:, 2]]))
    # door openings: dark walls from the shut lines to the cabin
    e = edges(np.vstack([groups["Front"], groups["Rear"]]))
    e = e[e[:, :, 2].max(1) < 142]
    add(main, "Bay1C2026", wall(e, lambda p: p - np.sign(p) * [0, 1.2, 0], lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * 74, p[:, 2]]))
    add(main, "Bay1C2026", box((-79, -82, 54), (142.4, 82, 55.4)))
    add(main, "Bay1C2026", box((145, -50, 40), (165, 50, 41)))
    add(main, "Bay1C2026", box((163, -50, 40), (165, 50, 138)))  # firewall
    # plate that closes the front bumper from below, cut to its shape
    y = np.array([0, 14, 28, 42, 54, 64, 72, 80, 86, 90.]) if lod < 2 else np.array([0, 28, 54, 72, 90.])
    edge = np.array([depth("front", min(w, 86.), 33) - 1.2 - max(w - 86, 0) for w in y])
    w = np.r_[-y[:0:-1], y]
    a, b = np.c_[np.r_[edge[:0:-1], edge], w, np.full(len(w), 31.2)], np.c_[np.full(len(w), 249), w, np.full(len(w), 31.2)]
    add(main, "Bay131920", twosided(strip(a[:-1], a[1:], b[1:], b[:-1], np.repeat([[270., 0, 60.]], 2 * len(w) - 2, 0))))
    # jamb of the tailgate: from its shut line to the liner
    e = edges(groups["Boot"])
    e = e[~((e[:, :, 2].min(1) > 139) & (abs(e[:, :, 1]).max(1) < 81.4))]
    add(main, "Bay1D1F23", wall(e, lambda p: p, lambda p: np.c_[np.full(len(p), -283.2), np.sign(p[:, 1]) * np.minimum(abs(p[:, 1]), 80.), np.where(p[:, 2] < 90.6, 94., p[:, 2])]))
    # dark folds beside the bonnet stay under both skins, also where its shut line drops steeply
    for name in ("Body", "Hood"):
        for key in ("onyx", LINING):
            t = body[name].get(key)
            if t is None:
                continue
            p = t[:, :, :3].reshape(-1, 3)
            k = np.flatnonzero((p[:, 0] > 150) & (p[:, 0] < 280) & (abs(p[:, 1]) > 55) & (p[:, 2] > 118))
            p[k] = inside_of(inside_of(p[k], "top", .8), "side", .8)
            c = np.flatnonzero((p[:, 0] > 250) & (abs(p[:, 1]) > 80) & (p[:, 2] > 116) & (p[:, 2] < 128))
            p[c] = inside_of(p[c], "front", 1.6)
            c = np.linalg.norm(np.c_[p[:, 0], abs(p[:, 1]), p[:, 2]] - [259.4, 92.4, 122.4], axis=1) < 3.2  # the folds of the three skins meet here
            p[c] -= np.c_[np.full(c.sum(), 1.4), np.sign(p[c, 1]) * 1.4, np.full(c.sum(), .6)]
            if lod and name == "Hood":  # the coarse floor of the scoop hangs lower than the lining
                p[:, 2] -= 5 * ((p[:, 0] > 235) & (p[:, 0] < 285) & (abs(p[:, 1]) < 50))
            t = np.concatenate([p.reshape(-1, 3, 3), t[:, :, 3:]], 2)
            body[name][key] = t[np.linalg.norm(np.cross(t[:, 1, :3] - t[:, 0, :3], t[:, 2, :3] - t[:, 0, :3]), axis=1) > 1e-3]
    # the point where bonnet, wing and nose meet left a crumb with its own folds: it goes, the skins close without it
    for name in ("Body", "Hood"):
        for key in ("paint", "onyx"):
            t = body[name].get(key)
            if t is None:
                continue
            away = np.linalg.norm(np.c_[t[:, :, 0].ravel(), abs(t[:, :, 1]).ravel(), t[:, :, 2].ravel()] - [259.4, 93.0, 122.8], axis=1).reshape(-1, 3)
            body[name][key] = t[away.max(1) > 2.1]
    # behind the foot of the mirror the skin is hollow: the lining of the door stays clear of it
    for name in ("Front-1", "Front1"):
        t = body[name][LINING]
        k = (t[:, :, 0] > 130) & (t[:, :, 2] > 136) & (t[:, :, 2] < 150) & (abs(t[:, :, 1]) > 92)
        t[:, :, 1] -= np.sign(t[:, :, 1]) * k * 5
    items = [(k, pv, body[k]) for k, pv in PIVOTS.items()]
    bay = [(k, v, {}) for k, v in BAY.items()]
    under = bay[0][2]
    # what lies behind the cab has the black of the liner on its back
    t = main[LINING]
    k = t[:, :, 0].max(1) < -83.6
    add(main, "Bay1D1F23", t[k])
    main[LINING] = t[~k]
    add(body["Boot"], "Bay1D1F23", body["Boot"].pop(LINING))
    # bonnet: inward first, the wheel well stands right beside the bay
    e = edges(groups["Hood"])
    e = e[np.linalg.norm(e[:, 0, :2] - e[:, 1, :2], axis=1) > .05]
    ledge = lambda p, z=None: np.c_[np.clip(p[:, 0], 168, 282), np.clip(p[:, 1], -49, 49), p[:, 2] - 3 if z is None else np.full(len(p), z)]
    add(under, LINING, wall(e, lambda p: p - np.c_[1.6 * (p[:, 0] > 250), 0 * p[:, 0], np.full(len(p), 1.3)], ledge, lambda p: ledge(p, 66)))
    add(under, "Bay1C2026", box((167, -49.6, 64.6), (283, 49.6, 66)))
    for s in (-1, 1):
        add(body["Hood"], LINING, box((200.5, s * 43 - 2.5, 137), (205.5, s * 43 + 2.5, 146)))
    cabin(items, bay, lod, WELLS)
    return (("ironhorn", items), ("ironhornBay", bay))
