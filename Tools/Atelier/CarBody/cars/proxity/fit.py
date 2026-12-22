"""How the van shell becomes the game car: two hinged and two sliding side doors, bonnet, two rear leaves, wells, cabin, bulkhead, cargo room and wheels."""
import sys

sys.path.insert(0, "../../Tools/Atelier")
import numpy as np
from soup import *
from detail import above, clip, depth
from extras import box, extras, whole
from cabin import cabin
from wheel import RADIUS, wheel

NAMES = ["Body", "Front", "Rear", "Hood", "Boot"]
PAIRED = ("Front", "Rear")
LINING = "Bay242932"
CARGO, FLOOR, STEEL = "Bay8C9196", "Bay5C5148", "Bay2A2E34"
FOLD_FOLLOWS = True
FOLD_BACK = True
JAMB = "onyx"
SLOT = ["paint", "Bay1A1C1F", "Bay27384C", "Bay0E0F12", "BayECF6FF", "ruby", "window"]
WHEELS = {"Roda_DE": (148.6, -77.65, RADIUS), "Roda_DD": (148.6, 77.65, RADIUS), "Roda_TE": (-148.9, -77.45, RADIUS), "Roda_TD": (-148.9, 77.45, RADIUS)}
LEAVES = {"Porta_TE": (-222, -88, 100), "Porta_TD": (-222, 88, 100)}  # the names the loader already treats as rear doors
PIVOTS = {"Body": (0, 0, 0), **WHEELS, "Hood": (138, 0, 118), "Front-1": (101, -85, 80), "Front1": (101, 85, 80), "Rear-1": (-50, -86, 105), "Rear1": (-50, 86, 105), **LEAVES}
GAP_Y = 10.6  # between the leaves, on the right of the centre
BAY = {"Body": (0, 0, 0)}
for side in (-1, 1):
    BAY[f"base{side}"] = (160, side * 44, 54)
    BAY[f"rod{side}"] = (160, side * 44, 91.5)
ARCHES = ((148.6, 35.0, 39.0, 52), (-148.9, 35.0, 39.0, 60))  # centre, radius, depth of the inner wall
WELLS = [(h, r, w + 3, d) for h, r, w, d in ARCHES]
WALL = -9.0  # bulkhead
DECK = 57.0  # cargo floor


def split(key, x):
    return [(key, x)]


def backed(centre):
    return centre[:, 0] < 190


def mapped(part, slot):
    return False


def inset(label, p):
    q = p.copy()
    if label == "Hood":
        q[:, 2] -= 2.2
    elif label == "Boot":
        q[:, 0] += 3.2
        q[:, 1] *= .98
        q[:, 2] -= 1.8 * np.clip((p[:, 2] - 176) / 6, 0, 1)
    else:  # sliding doors stay thin: they must pass outside the side of the body
        q[:, 1] += np.clip((112 - p[:, 2]) * .12, *((1.8, 4.2) if label == "Rear" else (2.8, 5.5)))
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
        add(fixed, "Bay15181C", wall(e, lambda p: p, lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * np.minimum(abs(p[:, 1]) - .5, 87), p[:, 2]], lambda p: out(p, 85, 3), lambda p: out(p, deep, 3)))
        add(fixed, "Bay131920", wall(e, lambda p: out(p, deep, 3), lambda p: np.c_[out(p, deep, 3)[:, :2], np.full(len(p), 20.)]))


def cut(t, side, half=.32):
    """The part of the lid beyond the gap on one side (1 is y above it). Normals follow the corners they came from."""
    v = t[:, :, :3].reshape(-1, 3).astype(float)
    g = lambda p: side * (p[:, 1] - GAP_Y) - half
    keep = g(v).reshape(-1, 3)
    whole_ = t[(keep > 0).all(1)]
    q = t[(keep > 0).any(1) & ~(keep > 0).all(1)]
    out = []
    for tri, d in zip(q, g(q[:, :, :3].reshape(-1, 3)).reshape(-1, 3)):
        poly = []
        for i in range(3):
            j = (i + 1) % 3
            if d[i] > 0:
                poly.append(tri[i])
            if d[i] * d[j] < 0:
                poly.append(tri[i] + (tri[j] - tri[i]) * (d[i] / (d[i] - d[j])))
        out += [[poly[0], poly[i], poly[i + 1]] for i in range(1, len(poly) - 1)]
    return np.vstack([whole_, np.array(out).reshape(-1, 3, 8)])


def leaves(body, group, lod):
    """The lid becomes two leaves. Each gets a dark edge along the gap and a panel behind."""
    lid = body.pop("Boot")
    for name, side in (("Porta_TE", -1), ("Porta_TD", 1)):
        mine = body[name]
        for key, t in lid.items():
            q = cut(t, side)
            if len(q):
                add(mine, key, q)
        y = GAP_Y + side * .32
        z = np.array([48.2, 60, 74, 90, 105, 120, 135, 150, 163, 174, 180, 183.8]) if not lod else np.array([48.2, 74, 105, 135, 163, 176, 183.8])
        x = np.array([-depth("rear", GAP_Y, min(max(h, 49.5), 183)) for h in z])
        a = np.c_[x + .05, np.full(len(z), y), z]
        b = a + [3.2, 0, 0]
        b[:, 2] -= 1.8 * np.clip((z - 176) / 6, 0, 1)
        add(mine, "onyx", strip(a[:-1], a[1:], b[1:], b[:-1], np.repeat([[x.mean() + 1.6, y + side * 30, 110.]], 2 * len(z) - 2, 0)))
        if side < 0:  # rubber lip behind the gap, so that nobody looks into the van
            c, d = a + [3.5, -1.2, 0], a + [3.5, 2.0, 0]
            c[:, 2] = d[:, 2] = b[:, 2] - .3
            add(mine, "Bay15181C", twosided(strip(c[:-1], c[1:], d[1:], d[:-1], np.repeat([[x.mean() + 30, y, 110.]], 2 * len(z) - 2, 0))))
        s = 1 if side > 0 else -1
        lo, hi = sorted((-GAP_Y - s * 9, -58 * s))  # box mirrors y
        add(mine, CARGO, box((-219.4, lo, 58), (-218.2, hi, 112)))


def plate(at, y0, y1, z0, z1, x):
    return box((at, y0, z0), (x, y1, z1))


def cargo(main, lod):
    """Empty lined room: floor, boxes over the wheels, low side panels and the bulkhead behind the seats."""
    n = (10, 7, 4)[lod]
    x0, x1 = -220.5, WALL
    add(main, FLOOR, box((x0, -57.6, DECK - 1.5), (x1, 57.6, DECK)))
    h, r, wide, deep = ARCHES[1]
    for s in (-1, 1):
        w = lambda a, b: (min(s * a, s * b), max(s * a, s * b))
        lo, hi = w(57.5, 82)
        add(main, FLOOR, box((x0, lo, DECK - 1.5), (h - wide - 5, hi, DECK)))
        add(main, FLOOR, box((h + wide + 5, lo, DECK - 1.5), (x1, hi, DECK)))
        # wheel box, its top follows the well
        a = np.linspace(np.radians(168), np.radians(12), n)
        q = np.c_[h + (wide + 5.5) * np.cos(a), r + (wide + 5.5) * np.sin(a)]
        q = np.vstack([[q[0, 0], DECK - 1], q[q[:, 1] > DECK], [q[-1, 0], DECK - 1]])
        ring = lambda y: np.c_[q[:, 0], np.full(len(q), s * y), q[:, 1]]
        i, o = ring(58), ring(85.5)
        c = np.repeat([[h, s * 72, DECK - 8]], 2 * len(q) - 2, 0)
        add(main, CARGO, strip(i[:-1], i[1:], o[1:], o[:-1], c))
        fan = np.stack([np.repeat(i[:1], len(q) - 2, 0), i[1:-1], i[2:]], 1)
        add(main, CARGO, faces(fan, np.repeat([[h, s * 72, DECK]], len(fan), 0)))
    # bulkhead: pressed steel, straight, as wide as the body lets it be at each height
    z = np.array([DECK - 1.5, 80, 100, 115, 135, 150, 163, 172, 178, 181.6])
    y = np.array([np.nanmin([depth("side", WALL, min(h, 176)) - 3.2, 90]) for h in z])
    y[-2:] = [62, 48]
    for x, s in ((WALL, -1), (WALL + 2, 1)):
        a = np.c_[np.full(len(z), x), -y, z]
        b = np.c_[np.full(len(z), x), y, z]
        add(main, STEEL if s > 0 else CARGO, strip(a[:-1], b[:-1], b[1:], a[1:], np.repeat([[x - s * 5, 0, 110.]], 2 * len(z) - 2, 0)))
    # posts between the doors: both shut lines meet there, so the skin has no pillar of its own
    q = np.arange(len(z) - 2)
    o_, i_ = np.array([depth("side", -2, min(max(h, 50), 174)) for h in z[q]]) - np.clip((112 - z[q]) * .12, 1.8, 5.5) - .9, 8.
    for s in (-1, 1):
        r = [np.c_[np.full(len(q), x), s * (o_ - d), z[q]] for x, d in ((WALL + .1, i_), (WALL + .1, 0), (3.2, 0), (3.2, i_))]
        for a, b in zip(r, r[1:] + r[:1]):
            m = (r[0] + r[2]) / 2
            add(main, "Bay1C2026", strip(a[:-1], a[1:], b[1:], b[:-1], np.repeat((m[:-1] + m[1:]) / 2, 2, 0)))
    if lod < 2:
        for h in (78, 98, 118, 138, 158):
            w = np.interp(h, z, y) - 8
            add(main, CARGO, box((WALL - 1.2, -w, h - 2.5), (WALL, w, h + 2.5)))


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
    wells(main, shell, (.5, 1.2, 3.)[lod])  # coarse arches stand further from the circle
    # door openings: walls from the shut lines to the cabin and to the cargo room
    for label, slot, deep in (("Front", "Bay1C2026", 7.), ("Rear", CARGO, 7.)):
        e = edges(groups[label])
        e = e[~((abs(e[:, :, 0] - e[:, ::-1, 0]).max(1) < 1.) & (abs(e[:, :, 0] + 3).max(1) < 3.6))]  # no wall between the two doors but the bulkhead
        push = lambda p, d: np.c_[p[:, 0], p[:, 1] - np.sign(p[:, 1]) * d, np.where(p[:, 2] < 60, np.maximum(p[:, 2], 30), p[:, 2])]
        add(main, slot, wall(e, lambda p: push(p, 1.2), lambda p: push(p, deep)))
        low = e[(e[:, :, 2].max(1) < 40)]
        add(main, slot if label == "Rear" else "Bay1C2026", wall(low, lambda p: push(p, deep), lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * (81 if label == "Rear" else 66), np.full(len(p), DECK - 1 if label == "Rear" else 39.)]))
    add(main, "Bay1C2026", box((WALL, -78, 38), (105, 78, 39.5)))
    add(main, "Bay1C2026", box((105, -51, 38), (134, 51, 39.5)))
    add(main, "Bay1C2026", box((133, -51, 39), (135, 51, 104)))  # firewall
    for lo, hi in (((-218, -60.4, 26), (-108, 60.4, 27.4)), ((-109, -83, 24.6), (108, 83, 26)), ((107, -52.4, 24), (216, 52.4, 25.4))):
        add(main, "Bay131920", box(lo, hi))
    # plates that close the bumpers from below, cut to their shape
    y = np.array([0, 14, 28, 42, 54, 64, 72, 78, 82.]) if lod < 2 else np.array([0, 28, 54, 72, 82.])
    for sheet, s, back, z, at in (("front", 1, 190, 25.0, 30), ("rear", -1, -190.5, 28.6, 34)):
        edge = np.array([s * depth(sheet, min(w, 76.), at) - s * (1.2 + max(w - 76, 0) * 1.4) for w in y])
        w = np.r_[-y[:0:-1], y]
        a, b = np.c_[np.r_[edge[:0:-1], edge], w, np.full(len(w), z)], np.c_[np.full(len(w), back), w, np.full(len(w), z)]
        add(main, "Bay131920", twosided(strip(a[:-1], a[1:], b[1:], b[:-1], np.repeat([[s * 205, 0, z + 20.]], 2 * len(w) - 2, 0))))
    leaves(body, groups["Boot"], lod)
    # dark folds of the shut line stay below the bonnet, also in its tight corners
    from draw import inside
    import car
    lid = np.vstack([car.HOODR, [(130, 99), (235, 99), (235, car.HALF)]])
    for key in ("onyx", "Bay1A1C1F", LINING):
        v = main[key][:, :, :3].reshape(-1, 3)
        k = np.flatnonzero((v[:, 0] > 128) & (v[:, 0] < 212) & (abs(v[:, 1]) < 85) & (v[:, 2] > 100))
        k = k[inside(np.c_[v[k, 0], abs(v[k, 1])], lid)]
        top = np.array([depth("top", x, abs(y)) for x, y in v[k, :2]])
        ok = np.isfinite(top)
        v[k[ok], 2] = np.minimum(v[k[ok], 2], top[ok] - np.interp(v[k[ok], 0], [139, 144], [1.6, .5]))
        main[key] = np.concatenate([v.reshape(-1, 3, 3), main[key][:, :, 3:]], 2)
        flat = np.linalg.norm(np.cross(main[key][:, 1, :3] - main[key][:, 0, :3], main[key][:, 2, :3] - main[key][:, 0, :3]), axis=1) < 1e-3
        main[key] = main[key][~flat]
    t = body["Hood"].get("onyx", np.zeros((0, 3, 8)))  # the same for the fold of the bonnet itself beside the pillar
    k = np.argwhere((t[:, :, 0] > 128) & (t[:, :, 0] < 145) & (abs(t[:, :, 1]) > 66))
    for i, j in k:
        z = depth("top", t[i, j, 0], abs(t[i, j, 1]))
        t[i, j, 2] = min(t[i, j, 2], z - .4) if np.isfinite(z) else t[i, j, 2]
    if len(t):
        body["Hood"]["onyx"] = t[np.linalg.norm(np.cross(t[:, 1, :3] - t[:, 0, :3], t[:, 2, :3] - t[:, 0, :3]), axis=1) > 1e-3]
    cargo(main, lod)
    # sill and frame round the rear opening
    e = edges(groups["Boot"])
    e = e[abs(e[:, :, 1]).max(1) < 200]
    add(main, "Bay1C2026", wall(e, lambda p: p + [.5, 0, 0], lambda p: np.c_[p[:, 0] + 7, p[:, 1] * .985, np.where(p[:, 2] < 52, np.maximum(p[:, 2], DECK - 1), p[:, 2] - 1.5 * (p[:, 2] > 175))]))
    # the skin behind the bulkhead is lined in light grey, also on the doors that open into it
    for name in ("Body", "Rear-1", "Rear1", *LEAVES):
        t = body[name].pop(LINING, None)
        if t is None:
            continue
        back = t[:, :, 0].mean(1) < WALL
        for key, k in ((CARGO, back), (LINING, ~back)):
            if k.any():
                add(body[name], key, t[k])
    items = [(k, pv, body[k]) for k, pv in PIVOTS.items()]
    bay = [(k, v, {}) for k, v in BAY.items()]
    under = bay[0][2]
    # bonnet: inward first, the wheel well stands right beside the bay
    e = edges(groups["Hood"])
    e = e[np.linalg.norm(e[:, 0, :2] - e[:, 1, :2], axis=1) > .05]
    ledge = lambda p, z=None: np.c_[np.clip(p[:, 0], 138, 205), np.clip(p[:, 1], -50.5, 50.5), p[:, 2] - 2.6 if z is None else np.full(len(p), z)]
    add(under, LINING, wall(e, lambda p: p - [0, 0, 1.3], ledge, lambda p: ledge(p, 48)))
    add(under, "Bay1C2026", box((137, -51.5, 47), (206, 51.5, 48)))
    for s in (-1, 1):
        add(body["Hood"], LINING, box((157.5, s * 44 - 2.5, 90), (162.5, s * 44 + 2.5, 92.6)))
    cabin(items, bay, lod, WELLS)
    return (("proxity", items), ("proxityBay", bay))
