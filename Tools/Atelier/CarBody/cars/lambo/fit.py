"""How the Lamborghini shell becomes the game car: scissor doors, bonnet, engine cover with wing, cabin, wells and wheels."""
import numpy as np
from fvc import read
from detail import inside_of
from soup import *
from extras import box, extras, whole

NAMES = ["Body", "Door", "Hood", "Boot"]
PAIRED = ("Door",)
LINING = "Bay22262C"
FOLD_FOLLOWS = True  # dark fold beside dark trim: no light line round the windows
SLOT = ["paint", "Bay121820", "Bay27384C", "Bay131920", "BayECF6FF", "ruby", "window", "Bay182037", "Bay151A22"]
WHEELS = {"Roda_DE": (114, -82, 35), "Roda_DD": (114, 82, 35), "Roda_TE": (-139, -82, 37), "Roda_TD": (-139, 82, 37)}
PIVOTS = {"Body": (0, 0, 0), **WHEELS, "Hood": (133, 0, 79), "Door-1": (72, -91, 69), "Door1": (72, 91, 69)}
BOOT = (-83, 0, 97)
CABIN = ("Bay414D59", "Bay252D38", "BayB7252C", "Bay9EAAB6", "Bay95E6F5", "Bay242932")
CONSOLE = (1683, 2295)  # faces of the cabin inside onyx: the game finds the steering wheel by its place in the list


def split(key, x):
    return [(key, x)]


def backed(centre):
    return np.ones(len(centre), bool)


def mapped(part, slot):
    return part.startswith("Roda_") and slot == "rim"


def inset(label, p):
    q = p.copy()
    if label == "Hood":
        q[:, 2] -= 2.0
    elif label == "Boot":
        q[:, 2] -= 1.8
    else:
        q[:, 1] = -np.minimum(abs(p[:, 1]) - 1.5, np.interp(p[:, 2], [27, 33, 76, 84, 90], [84, 61, 61, 72, 99]))
    return q


def twosided(t):
    back = t[:, ::-1].copy()
    back[:, :, 3:6] *= -1
    return np.vstack([t, back])


def under_roof(t):
    """The cabin of another body has other pillars: nothing of it may pass the new skin."""
    t = t.copy()
    p = t[:, :, :3].reshape(-1, 3)
    q = inside_of(inside_of(p, "top", 2.5), "side", 2.5)
    t[:, :, :3] = q.reshape(t[:, :, :3].shape)
    return t


def wells(fixed, shell):
    a, b = edges(shell).transpose(1, 0, 2)
    for (h, r), wide, deep in (((114, 35), 37.6, 50), ((-139, 37), 39.6, 57)):
        on = lambda p: (abs(np.hypot(p[:, 0] - h, p[:, 2] - r) - wide) < .5) & (p[:, 2] > r - 1) | (abs(abs(p[:, 0] - h) - wide) < .5) & (p[:, 2] < r + 1)
        k = on(a) & on(b)
        k &= (a[:, 2] > 14.4) | (b[:, 2] > 14.4)  # nothing hangs below the sill
        A, B = a[k], b[k]

        def lip(p):
            q = p.copy()
            q[:, 1] = np.sign(p[:, 1]) * 81
            return q

        def out(p, y):
            q = lip(p)
            d = p[:, [0, 2]] - [h, r]
            up = d[:, 1] > 0
            n = np.maximum(np.hypot(*d.T), 1)
            q[:, 0] = np.where(up, h + d[:, 0] * (wide + 5) / n, h + np.sign(d[:, 0]) * (wide + 5))
            q[:, 2] = np.where(up, r + d[:, 1] * (wide + 5) / n, p[:, 2])
            if y:
                q[:, 1] = np.sign(p[:, 1]) * y
            return q
        rings = [(A, B), (lip(A), lip(B)), (out(A, 0), out(B, 0)), (out(A, deep), out(B, deep))]
        for (c, d), (e, f) in zip(rings, rings[1:]):
            add(fixed, "Bay15181C", twosided(strip(c, d, f, e)))
        c, d = rings[-1]
        foot = lambda p: np.c_[p[:, :2], np.full(len(p), 14.4)]
        add(fixed, "Bay131920", twosided(strip(c, d, foot(d), foot(c))))


def tub(border, top, low, foot, slot, fixed):
    """Walls from a panel opening down to a floor, so nothing under the panel is open."""
    a, b = border.transpose(1, 0, 2)
    t = twosided(strip(top(a), top(b), foot(b), foot(a)))
    add(fixed, slot, t)


def slope(lo, hi, lean):
    """Box whose top leans sideways, away from the centre."""
    t = box(lo, hi)
    up = (t[:, :, 2] - lo[2]) / (hi[2] - lo[2])
    t[:, :, 1] += lean * up
    return t


def engine(under):
    """Twelve cylinders in a wide V, low enough for the closed cover."""
    add(under, "Bay9EAAB6", box((-162, -15, 54), (-98, 15, 68)))
    for s in (-1, 1):
        lo, hi = sorted((s * 10, s * 25))
        add(under, "aluminium", slope((-161, lo, 64), (-99, hi, 75), s * 5))
        lo, hi = sorted((s * 14, s * 28))
        add(under, "ruby", slope((-163, lo, 75), (-97, hi, 80), s * 2))
        for x in range(-156, -100, 10):
            lo, hi = sorted((s * 3, s * 15))
            add(under, "aluminium", box((x, lo, 77), (x + 5, hi, 80)))
        lo, hi = sorted((s * 33, s * 42))
        add(under, "aluminium", box((-186, lo, 56), (-120, hi, 63)))
    add(under, "Bay131920", box((-160, -7, 70), (-100, 7, 83)))
    add(under, "Bay121820", box((-184, -26, 54), (-168, 26, 72)))


def finish(body, groups, shell, lod):
    old = read("../../Assets/Vehicles/Lambo/Plain/lambo.fvc")
    source = {k: {s: v.reshape(-1, 3, 8).astype(float) + np.r_[pv, np.zeros(5)] for s, v in sec} for k, (pv, sec) in old.items()}
    for name in WHEELS:
        body[name] = {**source[name], "rubber": without_crumbs(source[name]["rubber"])}
    main = body["Body"]
    for part, slot, t in whole(lod):
        add(body[part], slot, t)
    wells(main, shell)
    # door openings: a dark wall from the shut line to the cabin
    for side in (-1, 1):
        half = groups["Door"][groups["Door"][:, :, 1].mean(1) * side > 0]
        e = edges(half)
        e = e[e[:, :, 2].max(1) < 91]
        centre = np.array([10, 0, 60])

        def step(p, y=None, k=1.006):
            q = centre + (p - centre) * [k, 1, k]
            q[:, 1] = p[:, 1] - side * 1.5 if y is None else side * y
            return q
        tub(e, step, None, lambda p: step(p, 58), "Bay1C2026", main)
    add(main, "Bay131920", np.vstack([box((-172, -56, 14.6), (182, 56, 16)), box((-98, -84, 14.6), (70, 84, 16))]))
    # cabin of the previous car, in the same order
    for slot in (*CABIN, "onyx"):
        source["Body"][slot] = under_roof(source["Body"][slot])
    for slot in CABIN:
        main[slot] = source["Body"][slot] if slot not in main else np.vstack([source["Body"][slot], main[slot]])
    a, b = CONSOLE
    mine = main["onyx"]
    mine = mine[np.linalg.norm(np.cross(mine[:, 1, :3] - mine[:, 0, :3], mine[:, 2, :3] - mine[:, 0, :3]), axis=1) > 1e-3]
    if len(mine) < a:  # a lighter level has less trim than the place of the wheel needs
        extra = main["Bay1C2026"]
        mine, main["Bay1C2026"] = np.vstack([mine, extra[:a - len(mine)]]), extra[a - len(mine):]
    main["onyx"] = np.vstack([mine[:a], source["Body"]["onyx"][a:b], mine[a:]])
    for name in ("Door-1", "Door1"):
        for slot in CABIN[:4]:
            add(body[name], slot, source[name][slot])
        t = source[name]["onyx"]
        pads = (abs(t[:, :, 1]).max(1) < 57.2) & (t[:, :, 2].max(1) < 60) & (t[:, :, 2].min(1) > 40)
        add(body[name], "onyx", t[pads])
    items = [(k, pv, body[k]) for k, pv in PIVOTS.items()]
    # luggage in the nose, engine behind the seats
    under = {}

    def drop(p, z, box_):
        q = p.copy()
        q[:, 0], q[:, 1], q[:, 2] = np.clip(p[:, 0], *box_[:2]), np.clip(p[:, 1], *box_[2:]), z
        return q
    for name, z, limit, wall, floor in (("Hood", 44, (141, 196, -49, 49), LINING, "Bay1C2026"), ("Boot", 54, (-196, -90, -54, 54), "rubber", "rubber")):
        rim = lambda p: p - [0, 0, 1.2]

        def ledge(p):  # inward first: the wheel well stands right beside the bay
            q = drop(p, 0, limit)
            q[:, 2] = p[:, 2] - 2.5
            return q
        e = edges(groups[name])
        e = e[np.linalg.norm(e[:, 0, :2] - e[:, 1, :2], axis=1) > .2]  # an upright edge would give a wall on top of the skin
        tub(e, rim, None, ledge, wall, under)
        tub(e, ledge, None, lambda p: drop(p, z, limit), wall, under)
        add(under, floor, box((limit[0] - 1, limit[2] - 1, z - 1), (limit[1] + 1, limit[3] + 1, z)))
    engine(under)
    old_bay = read("../../Assets/Vehicles/Lambo/Plain/lamboBay.fvc")
    bay = [("Body", (0, 0, 0), under)]
    for name in ("base-1", "rod-1", "base1", "rod1"):  # they hold the engine cover, so they stand in the rear bay
        pv, sec = old_bay[name]
        place = (-108, 47 * np.sign(pv[1]), 64 if name.startswith("base") else 84)
        bay.append((name, place, {s: v.reshape(-1, 3, 8).astype(float) + np.r_[place, np.zeros(5)] for s, v in sec}))
    bay.append(("Boot", BOOT, body["Boot"]))
    return (("lambo", items), ("lamboBay", bay))
