"""Cabin of the van: the furniture of the SUV cabin fitted to this body, station by station, then held under the new skin. Two seats, nothing behind them."""
import numpy as np
from AurochCabin import cabin as furniture
from AurochConfig import BAY as SUV_BAY, PIVOTS as SUV, STEERING as SUV_WHEEL
from soup import add, faces
from detail import inside_of

STEERING = (61.0, -39.0, 122.0)  # the game must set the wheel here: ShadyportDrivingPose
X = [(-60, -7), (-46, -6), (-32, 0), (-8, 24), (29, 60), (60, 92), (94, 124), (110, 132)]
Y = [(0, 0), (37, 39), (62, 64), (82, 82), (100, 90)]
Z = [(20, 39), (31, 44), (35, 47), (45.4, 62), (71, 87), (106, 119), (152, 172)]
DOOR = [(-34, 2), (64, 88), (80, 98)]
ENGINE = dict(x=[(100, 142), (107, 145), (212, 212)], y=[(0, 0), (48, 46), (60, 54)], z=[(48, 48), (59, 56), (92, 96)])


def warp(t, x, y, z):
    p = t[:, :, :3].reshape(-1, 3).copy()
    f = lambda v, k: np.interp(v, *np.array(k, float).T)
    p[:, 0], p[:, 1], p[:, 2] = f(p[:, 0], x), np.sign(p[:, 1]) * f(abs(p[:, 1]), y), f(p[:, 2], z)
    return p


def held(p, wells, skin=2.6):
    """Nothing of the furniture passes the skin or enters a wheel well."""
    p = inside_of(inside_of(p, "top", skin), "side", skin)
    for h, r, wide, deep in wells:
        k = (np.hypot(p[:, 0] - h, np.maximum(p[:, 2] - r, 0)) < wide + 1) & (abs(p[:, 1]) > deep - 1)
        p[k, 1] = np.sign(p[k, 1]) * (deep - 1)
    return p


def sound(p):
    q = faces(p)
    return q[np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 2e-3]


def cabin(items, bay, lod, wells):
    old, under = [(k, v, {}) for k, v in SUV.items()], [(k, v, {}) for k, v in SUV_BAY.items()]
    furniture(old, under, lod)
    new = {k: slots for k, _, slots in items}
    for name, _, slots in old:
        if name in ("Hood", "Boot") or name.startswith(("Roda", "Rear")):
            continue
        for key, t in slots.items():
            if key == "Bay272A30":
                t = t.copy()
                t[:, :, :3] += np.subtract(STEERING, SUV_WHEEL)
                add(new[name], key, t)
                continue
            if name == "Body":  # no back seat, no posts in the door openings, no old floor and sills
                x, y, z = (t[:, :, i] for i in range(3))
                t = t[~((x.max(1) < -46) | (x.min(1) < -62) | (x.max(1) - x.min(1) > 90) | (abs(y).min(1) > 70) & (z.max(1) > 60) & (x.max(1) < -15))]
                if not len(t):
                    continue
            p = held(warp(t, X if name == "Body" else DOOR, Y, Z), wells, 2.8 if name == "Body" else 3.4).reshape(-1, 3, 3)
            if name == "Body":  # wide faces can still cut the corner of a wheel well
                m = np.stack([(p * np.array([i, j, 8 - i - j])[None, :, None] / 8).sum(1) for i in range(9) for j in range(9 - i)], 1)
                bad = np.zeros(len(p), bool)
                for h, r, wide, deep in wells:
                    bad |= ((np.hypot(m[:, :, 0] - h, np.maximum(m[:, :, 2] - r, 0)) < wide + .2) & (abs(m[:, :, 1]) > deep - .5)).any(1)
                p = p[~bad]
            add(new[name], key, sound(p))
    for key, t in under[0][2].items():
        t = t[t[:, :, 0].min(1) > 60]  # the luggage tub of the SUV stays out
        if len(t):
            add(bay[0][2], key, sound(held(warp(t, **ENGINE), wells, 4.5).reshape(-1, 3, 3)))
    for (_, was, slots), (_, now, mine) in zip(under[1:], bay[1:]):
        for key, t in slots.items():
            t = t.copy()
            t[:, :, :3] += np.subtract(now, was)
            add(mine, key, t)
