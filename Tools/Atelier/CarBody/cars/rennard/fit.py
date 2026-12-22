"""How the Rennard shell becomes the game car: two doors, the front lid over the luggage, the engine cover with the wing, wells, cabin and wheels."""
import sys

sys.path.insert(0, "../../Tools/Atelier")
import numpy as np
from soup import *
from extras import box, extras, loft, whole
from cabin import cabin, held
from detail import inside_of
from car import AXLES, RADII, WF, WR
from wheel import wheel

NAMES = ["Body", "Front", "Hood", "Boot"]
PAIRED = ("Front",)
LINING = "Bay242932"
FOLD_FOLLOWS = True
FOLD_BACK = True
JAMB = "onyx"
FOLD_BACK = True
ROOF = "Bay151A22"  # black roof as in the photo: write "paint" here for a roof in the colour of the car
SLOT = ["paint", "Bay121820", "Bay343B43", "Bay131920", "Bay22151A", "ruby", "window", ROOF, "Bay1A1D22"]
TRACK = (76.8, 77.2)  # half distance between wheel centres, a little less than the real car so that the front tyre turns inside its arch
TYRES = ((RADII[0], 12.75, 26.0), (RADII[1], 15.5, 27.3))  # radius, half width, rim edge
WHEELS = {"Roda_" + ("D", "T")[i] + ("E" if s < 0 else "D"): (x, s * TRACK[i], RADII[i]) for i, x in enumerate(AXLES) for s in (-1, 1)}
PIVOTS = {"Body": (0, 0, 0), **WHEELS, "Hood": (94.0, 0, 87), "Front-1": (69.6, -86.0, 56), "Front1": (69.6, 86.0, 56), "Boot": (-173.4, 0, 98.6)}
BAY = {"Body": (0, 0, 0)}
for side in (-1, 1):
    BAY[f"base{side}"] = (-186, side * 50, 55)
    BAY[f"rod{side}"] = (-186, side * 50, 79)
ARCHES = ((*WF, 45.5), (*WR, 60))  # centre, radius, depth of the inner wall
WELLS = [(h, r, w + 5, d) for h, r, w, d in ARCHES]


def split(key, x):
    return [(key, x)]


def backed(centre):
    return np.ones(len(centre), bool)


def mapped(part, slot):
    return False


def inset(label, p):
    q = p.copy()
    if label in ("Hood", "Boot"):
        q[:, 2] -= 2.0
    else:
        q[:, 1] += np.clip((101 - p[:, 2]) * .27, 1.8, 8.)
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
            return inside_of(inside_of(q, "side", 1.6), "top", 2.2)  # the wing falls away just above the wheel
        e = np.stack([a[k], b[k]], 1)
        add(fixed, "Bay15181C", wall(e, lambda p: p, lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * np.minimum(abs(p[:, 1]) - .5, 89.4), p[:, 2]], lambda p: out(p, 88.4, 5), lambda p: out(p, deep, 5)))
        add(fixed, "Bay131920", wall(e, lambda p: out(p, deep, 5), lambda p: np.c_[out(p, deep, 5)[:, :2], np.full(len(p), 15.8)]))


def post(side):
    """Pillar behind the door, under the dark band between the two side windows."""
    R = [np.array([(x - 4.5, side * (y - 7), z), (x + 4.5, side * (y - 7), z), (x + 4.5, side * y, z), (x - 4.5, side * y, z)], float)
         for x, y, z in ((-46, 79, 15), (-55, 80, 42), (-65.5, 80, 60), (-67, 79, 77), (-63, 69, 91), (-66, 61, 104), (-69, 53, 115))]
    out = []
    for p, q in zip(R, R[1:]):
        mid = (p.mean(0) + q.mean(0)) / 2
        for i in range(4):
            j = (i + 1) % 4
            out.append(faces([[p[i], p[j], q[j]], [p[i], q[j], q[i]]], mid))
    t = np.vstack(out)
    return faces(held(t[:, :, :3].reshape(-1, 3), WELLS, 3).reshape(-1, 3, 3))


def engine(under, lod):
    """Flat six seen from above, low behind the axle: two cooling fans on top, a charge cooler on each side, plenum and silver ducts."""
    up = [0, 0, 9]  # the whole block, so the fans stand just under the cover
    B = lambda slot, lo, hi: add(under, slot, box(np.add(lo, up), np.add(hi, up)))
    B("Bay414D59", (-205, -30, 41), (-178, 30, 62))
    B("Bay252D38", (-203, -27, 62), (-179, 27, 68))
    n = (20, 12, 8)[lod]
    a = np.linspace(0, 2 * np.pi, n, endpoint=False)
    for y in (-13.4, 13.4):
        ring = lambda r, z: np.stack([-191 + r * np.cos(a), y + r * np.sin(a), np.full(n, z + 9.)], 1)
        for slot, p, q in (("Bay9EAAB6", ring(11.2, 68), ring(11.2, 70.4)), ("Bay9EAAB6", ring(11.2, 70.4), ring(9.8, 70.4)), ("onyx", ring(9.8, 70.4), ring(9.8, 68.4)), ("Bay131920", ring(9.8, 68.4), ring(0.01, 68.4))):
            add(under, slot, twosided(strip(p, np.roll(p, -1, 0), np.roll(q, -1, 0), q)))
        B("Bay7C828A", (-193, y - 2, 68), (-189, y + 2, 70))
        for k in range((7, 5, 3)[lod]):  # fan blades
            t = 2 * np.pi * k / (7, 5, 3)[lod]
            c, u = np.array([np.cos(t), np.sin(t), 0]), np.array([-np.sin(t), np.cos(t), 0])
            m = np.array([-191, y, 78.2])
            p = np.array([m + c * 1.5 - u * .8, m + c * 9.2 - u * 1.8 + [0, 0, .5], m + c * 9.2 + u * 1.8 - [0, 0, .5], m + c * 1.5 + u * .8])
            add(under, "Bay343B43", twosided(faces([[p[0], p[1], p[2]], [p[0], p[2], p[3]]])))
    for s in (-1, 1):
        lo, hi = sorted((s * 33, s * 46))
        B("Bay9EAAB6", (-201, lo, 50), (-181, hi, 68))  # charge cooler
        for x in np.arange(-199, -182, 3.0 * (1 + (lod > 0))):
            B("Bay7C828A", (x, lo + .4, 68), (x + 1.4, hi - .4, 68.8))
        lo, hi = sorted((s * 27, s * 34))
        B("aluminium", (-195, lo, 62), (-187, hi, 66))
    B("ruby", (-184, -5, 68), (-179.6, 5, 72))  # oil filler


def tidy(main):
    """Hair-thin faces lie the same on the skin and on its back: the game would show the wrong one."""
    turn = lambda t: [tuple(sorted(map(tuple, f))) for f in t[:, :, :3].round(2).tolist()]
    thin = lambda t: np.linalg.norm(np.cross(t[:, 1, :3] - t[:, 0, :3], t[:, 2, :3] - t[:, 0, :3]), axis=1) < .25
    skin = {f for f, small in zip(turn(main["paint"]), thin(main["paint"])) if small}
    main[LINING] = main[LINING][~np.array([small and f in skin for f, small in zip(turn(main[LINING]), thin(main[LINING]))])]


PLATE = ([0, 25, 40, 48, 60, 66, 72, 78], [-209.4, -207.6, -204.8, -201.0, -192.6, -186.0, -181.4, -177.4])  # how far back the engine bay may reach, in front of the light bar


def finish(body, groups, shell, lod):
    main = body["Body"]
    tidy(main)
    rims = [wheel(lod, *t) for t in TYRES]
    for name, pv in WHEELS.items():
        for key, t in rims[pv[0] < 0].items():
            t = (t if pv[1] > 0 else flip(t)).copy()
            t[:, :, :3] += pv
            add(body[name], key, t)
    for part, slot, t in whole(lod):
        add(body[part], slot, t)
    wells(main, shell, 2.4 if lod == 2 else .5)
    # door openings: dark walls from the shut lines to the cabin
    e = edges(groups["Front"])
    e = e[e[:, :, 2].max(1) < 93]
    add(main, "Bay1C2026", wall(e, lambda p: p - np.sign(p) * [0, 1.2, 0], lambda p: np.c_[p[:, 0], np.sign(p[:, 1]) * 62, p[:, 2]]))
    for side in (-1, 1):
        add(main, LINING, post(side))
    # floor: cabin, between the wheels, and rising towards both bumpers
    for lo, hi in (((-170, -58, 14.2), (-79, 58, 15.4)), ((-81, -80, 13.6), (80, 80, 14.8)), ((79, -45, 14.0), (170, 45, 15.2))):
        add(main, "Bay131920", box(lo, hi))
    R = [[(x, -y, z), (x, y, z), (x, y, z + 3), (x, -y, z + 3)] for x, y, z in ((-160, 58, 14.4), (-168, 82, 16.6), (-184, 80, 18.6), (-200, 66, 20.4), (-216, 42, 21.8), (-218, 24, 22.6))]
    add(main, "Bay131920", loft(R, (True, True)))
    R = [[(x, -y, z), (x, y, z), (x, y, z + 3), (x, -y, z + 3)] for x, y, z in ((164.6, 45, 14.4), (166, 84, 13.6), (178, 82, 14.6), (195, 68, 15.2), (210, 48, 15.6), (221, 22, 16.2))]
    add(main, "Bay131920", loft(R, (True, True)))
    items = [(k, pv, body[k]) for k, pv in PIVOTS.items()]
    bay = [(k, v, {}) for k, v in BAY.items()]
    under = bay[0][2]
    whole_edge = lambda e: e[np.linalg.norm(e[:, 0, :2] - e[:, 1, :2], axis=1) > .05]
    # luggage in the nose: inward first, the wheel wells stand right beside the tub
    e = whole_edge(edges(groups["Hood"]))

    def nose(p, z=None):
        y = np.clip(p[:, 1], -43.5, 43.5)
        return np.c_[np.minimum(np.maximum(p[:, 0], 96), np.interp(abs(y), [0, 28, 36, 43.5], [203, 201, 194, 184])), y, p[:, 2] - 2.6 if z is None else np.full(len(p), z)]
    add(under, LINING, wall(e, lambda p: p - [0, 0, 1.3], nose, lambda p: nose(p, 38)))
    add(under, "Bay1C2026", loft([[(x, -y, 37), (x, y, 37), (x, y, 38), (x, -y, 38)] for x, y in ((95, 43.8), (184.4, 43.8), (194.4, 36), (201.4, 28), (203.4, 15))], (True, True)))
    # engine behind the rear axle, under the cover with the wing
    e = whole_edge(edges(groups["Boot"]))

    def tail(p, z=None):
        y = np.clip(p[:, 1], -60, 60)
        return np.c_[np.maximum(np.minimum(p[:, 0], -177), np.interp(abs(y), *PLATE)), y, p[:, 2] - 2.6 if z is None else np.full(len(p), z)]
    add(under, LINING, wall(e, lambda p: p - [0, 0, 1.3], tail, lambda p: tail(p, 48)))
    add(under, "Bay1C2026", box((-211, -61, 47), (-176, 61, 48)))
    engine(under, lod)
    for hand in (-1, 1):  # the struts hold the lid that carries the engine cover
        for i, (label, slot, lo, hi, w) in enumerate((("base", "Bay414D59", 55, 77, 1.1), ("rod", "aluminium", 56, 79, .6))):
            y = -hand * 50  # box() mirrors Y
            add(bay[1 + (hand > 0) * 2 + i][2], slot, box((-186 - w, y - w, lo), (-186 + w, y + w, hi)))
        add(body["Boot"], LINING, box((-188.5, hand * 50 - 2.5, 78.4), (-183.5, hand * 50 + 2.5, 86)))
    cabin(items, lod, WELLS)
    return (("rennard", items), ("rennardBay", bay))
