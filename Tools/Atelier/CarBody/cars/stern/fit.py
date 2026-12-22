"""How the Stern shell becomes the game car: four doors, bonnet, boot lid, cabin, wells and wheels."""
import sys
sys.path.insert(0, "../../Tools/Atelier")
import numpy as np
import AurochConfig
from AurochCabin import cabin
from detail import inside_of
from draw import inside
from soup import *
from car import ARCH, AXLES, DLO, RADIUS
from extras import box, extras, wheel, whole

NAMES = ["Body", "Front", "Rear", "Hood", "Boot"]
PAIRED = ("Front", "Rear")
LINING = "Bay242932"
FOLD_FOLLOWS = True
SLOT = ["paint", "Bay121820", "Bay27384C", "Bay131920", "aluminium", "ruby", "window"]
TRACK = 81.0  # half of the track. The real 83 to 84.4 leaves the 25.5 cm tyre flush with the wing: this one stays 2 cm inside it
WHEELS = {"Roda_" + ("D", "T")[i] + ("E" if s < 0 else "D"): (x, s * TRACK, RADIUS) for i, x in enumerate(AXLES) for s in (-1, 1)}
PIVOTS = {"Body": (0, 0, 0), **WHEELS, "Hood": (118, 0, 99), "Front-1": (98, -88, 70), "Front1": (98, 88, 70),
          "Rear-1": (-14, -89, 70), "Rear1": (-14, 89, 70), "Boot": (-186, 0, 107)}
DOWN = 13.0  # the cabin comes from a car 13 cm taller


def split(key, x):
    return [(key, x)]


def backed(centre):
    return np.ones(len(centre), bool)


def mapped(part, slot):
    return False


def inset(label, p):
    q = p.copy()
    if label == "Hood":
        q[:, 2] -= 2.2
    elif label == "Boot":
        q[:, 0] += 3.5 * np.clip((106 - p[:, 2]) / 8, 0, 1)
        q[:, 2] -= 2.0 * np.clip((p[:, 2] - 92) / 8, 0, 1)
    else:
        q[:, 1] += np.clip((108 - p[:, 2]) * .27, 1.8, 8)
    return q


def twosided(t):
    back = t[:, ::-1].copy()
    back[:, :, 3:6] *= -1
    return np.vstack([t, back])


def under_roof(t, room=2.6):
    """The cabin of another body has other pillars: nothing of it may pass the new skin."""
    t = t.copy()
    p = t[:, :, :3].reshape(-1, 3)
    t[:, :, :3] = inside_of(inside_of(p, "top", room), "side", room).reshape(t[:, :, :3].shape)
    return t


def wells(fixed, shell, near):
    a, b = edges(shell).transpose(1, 0, 2)
    r, wide = RADIUS, ARCH
    for h, deep in zip(AXLES, (49, 64)):
        on = lambda p: (abs(np.hypot(p[:, 0] - h, p[:, 2] - r) - wide) < near) & (p[:, 2] > r - 1) | (abs(abs(p[:, 0] - h) - wide) < near) & (p[:, 2] < r + 1)
        k = on(a) & on(b)
        A, B = a[k], b[k]

        def lip(p):
            q = p.copy()
            q[:, 1] = np.sign(p[:, 1]) * 84
            return q

        def out(p, y):
            q = lip(p)
            d = p[:, [0, 2]] - [h, r]
            up = d[:, 1] > 0
            n = np.maximum(np.hypot(*d.T), 1)
            q[:, 0] = np.where(up, h + d[:, 0] * (wide + 4) / n, h + np.sign(d[:, 0]) * (wide + 4))
            q[:, 2] = np.where(up, r + d[:, 1] * (wide + 4) / n, p[:, 2])
            if y:
                q[:, 1] = np.sign(p[:, 1]) * y
            return q
        rings = [(A, B), (lip(A), lip(B)), (out(A, 0), out(B, 0)), (out(A, deep), out(B, deep))]
        for (c, d), (e, f) in zip(rings, rings[1:]):
            add(fixed, "Bay15181C", twosided(strip(c, d, f, e)))
        c, d = rings[-1]
        foot = lambda p: np.c_[p[:, :2], np.full(len(p), 17.2)]
        add(fixed, "Bay131920", twosided(strip(c, d, foot(d), foot(c))))


def tub(border, top, foot, slot, fixed):
    """Walls from a panel opening down to a floor, so nothing under the panel is open."""
    a, b = border.transpose(1, 0, 2)
    add(fixed, slot, twosided(strip(top(a), top(b), foot(b), foot(a))))


def seats(items, lod):
    """The Auroch cabin, lowered into this body. Its roof, pillars, tailgate and bays stay behind."""
    fake = [(k, v, {}) for k, v in AurochConfig.PIVOTS.items()]
    cabin(fake, [(k, v, {}) for k, v in AurochConfig.BAY.items()], lod)
    main = items["Body"]
    for slot, t in fake[0][2].items():
        p = t[:, :, :3]
        pillar = (abs(p[:, :, 1]).min(1) > 70) & (p[:, :, 2].max(1) > 60) & (p[:, :, 0].max(1) < 0) & (p[:, :, 0].min(1) > -60)
        t = t[~pillar & (p[:, :, 2].min(1) < 145)].copy()
        t[:, :, 0] += 5
        t[:, :, 2] -= DOWN
        t[:, :, 2] = np.maximum(t[:, :, 2], 17.5)
        add(main, slot, under_roof(t))
    for i, name in ((6, "Front-1"), (7, "Front1"), (8, "Rear-1"), (9, "Rear1")):
        for slot, t in fake[i][2].items():
            t = t.copy()
            t[:, :, 0] += 5
            t[:, :, 1] -= np.sign(t[:, :, 1]) * 1.5
            t[:, :, 2] -= DOWN - 2
            add(items[name], slot, t)


def pillar(side):
    """Post between the doors, behind both of them."""
    R = [np.array([(x - 5, side * (y - 8), z), (x + 5, side * (y - 8), z), (x + 5, side * y, z), (x - 5, side * y, z)], float)
         for x, y, z in ((-11.5, 85, 18), (-10.6, 86, 60), (-12, 80, 98), (-15, 68, 118), (-18.4, 55, 139))]
    out = []
    for p, q in zip(R, R[1:]):
        mid = (p.mean(0) + q.mean(0)) / 2
        for i in range(4):
            j = (i + 1) % 4
            out.append(faces([[p[i], p[j], q[j]], [p[i], q[j], q[i]]], mid))
    return np.vstack(out)


def engine(under, lod):
    B = lambda slot, lo, hi: add(under, slot, box(lo, hi))
    B("Bay252D38", (142, -22, 60), (200, 22, 83))
    for s in (-1, 1):
        y = lambda a, b: sorted((s * a, s * b))
        lo, hi = y(26, 40)
        B("Bay121820", (144, lo, 58), (190, hi, 78))
        lo, hi = y(5, 17)
        B("Bay414D59", (148, lo, 83), (194, hi, 85))
        if lod < 2:
            for x in range(150, 188, 6):
                lo, hi = y(28, 38)
                B("Bay414D59", (x, lo, 78), (x + 2, hi, 79))
        lo, hi = y(24, 26)
        B("Bay9EAAB6", (146, lo, 74), (196, hi, 77))
    B("Bay9EAAB6", (150, -3, 83), (190, 3, 85.6))
    B("Bay242932", (206, -40, 54), (222, 40, 76))
    B("BayB7252C", (138, 30, 78), (143, 36, 82))


def finish(body, groups, shell, lod):
    # the painted strip under the shut line comes through the dark frame of the windows, as a white line: there it is dark
    strip = body["Body"]["paint"]
    c = strip[:, :, :3].mean(1)
    dark = inside(c[:, [0, 2]], DLO)
    body["Body"]["paint"] = strip[~dark]
    add(body["Body"], "onyx", strip[dark])
    for name, (x, y, z) in WHEELS.items():
        body[name] = {k: t + np.r_[x, y, z, np.zeros(5)] for k, t in wheel(np.sign(y), lod).items()}
    main = body["Body"]
    for part, slot, t in whole(lod):
        add(body[part], slot, t)
    wells(main, shell, 2.4 if lod == 2 else .6)  # the last level cuts the corners of the arch
    for name, centre in (("Front", (42, 0, 62)), ("Rear", (-70, 0, 66))):  # dark wall from each door opening to the cabin
        for side in (-1, 1):
            half = groups[name][groups[name][:, :, 1].mean(1) * side > 0]
            e = edges(half)
            e = e[e[:, :, 2].max(1) < 97]
            e = e[~(abs(e[:, :, 0].mean(1) + 12) < 5)]  # the post stands there

            def step(p, y=None, k=1.004):
                q = np.array(centre) + (p - centre) * [k, 1, k]
                q[:, 1] = p[:, 1] - side * 1.5 if y is None else side * y
                return q
            tub(e, step, lambda p: step(p, 70), "Bay1C2026", main)
    for side in (-1, 1):
        add(main, LINING, under_roof(pillar(side), 5))
    add(main, "Bay131920", np.vstack([box((-178, -62, 17.6), (126, 62, 18.8)), box((126, -46, 17.6), (226, 46, 18.8)), box((-101, -86, 17.6), (127, 86, 18.8))]))
    add(main, LINING, under_roof(np.vstack([box((-172, -58, 97), (-142, 58, 99)), box((84, -64, 86), (116, 64, 92))])))
    seats(body, lod)
    items = [(k, pv, body[k]) for k, pv in PIVOTS.items()]
    under = {}
    for name, z, limit, wall in (("Hood", 50, (128, 228, -47, 47), LINING), ("Boot", 36, (-236, -152, -60, 60), LINING)):
        def drop(p, h=None):
            q = p.copy()
            x = p[:, 0]
            if name == "Boot" and h is not None:
                x = np.where(x > -204, limit[1], x)  # the floor runs on under the shelf
            q[:, 0], q[:, 1] = np.clip(x, *limit[:2]), np.clip(p[:, 1], *limit[2:])
            q[:, 2] = p[:, 2] - 3 if h is None else h
            return q
        e = edges(groups[name])
        e = e[np.linalg.norm(e[:, 0, :2] - e[:, 1, :2], axis=1) > .2]
        tub(e, lambda p: p - [0, 0, 1.2], drop, wall, under)
        tub(e, drop, lambda p: drop(p, z), wall, under)
        add(under, "Bay1C2026", box((limit[0] - 1, limit[2] - 1, z - 1), (limit[1] + 1, limit[3] + 1, z)))
    engine(under, lod)
    bay = [("Body", (0, 0, 0), under)]
    for side in (-1, 1):  # gas struts of the bonnet
        for label, z in (("base", 56), ("rod", 94.5)):
            at_ = (140, side * 45, z)
            slots = {"Bay414D59": box((139, at_[1] - 1.1, 56), (141.2, at_[1] + 1.1, 82))} if label == "base" else {"aluminium": box((139.4, at_[1] - .6, 62), (140.6, at_[1] + .6, 94.5))}
            bay.append((label + str(side), at_, slots))
    return (("stern", items), ("sternBay", bay))
