"""Cabin of the pickup: the furniture of the SUV cabin fitted to this body, station by station, then held under the new skin."""
import numpy as np
from AurochCabin import cabin as furniture
from AurochConfig import BAY as SUV_BAY, PIVOTS as SUV, STEERING as SUV_WHEEL
from soup import add, faces
from detail import inside_of

STEERING = (84.0, -41.0, 131.0)  # the game must set the wheel here: ShadyportDrivingPose
X = [(-160, -77), (-131, -72), (-97, -42), (-23, 30), (-8, 46), (29, 84), (94, 146), (110, 156)]
Y = [(0, 0), (37, 41), (62, 67), (82, 84), (100, 97)]
Z = [(20, 45), (31, 57), (35, 60), (45.4, 71), (71, 97), (106, 131), (152, 188)]
ENGINE = dict(x=[(100, 172), (107, 175), (212, 270)], y=[(0, 0), (48, 48), (60, 52)], z=[(48, 66), (59, 78), (92, 118)])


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
        if name in ("Hood", "Boot"):
            continue
        for key, t in slots.items():
            if key == "Bay272A30":
                t = t.copy()
                t[:, :, :3] += np.subtract(STEERING, SUV_WHEEL)
                add(new[name], key, t)
                continue
            p = held(warp(t, X, Y, Z), wells, 2.8 if name == "Body" else 3.4)
            p[:, 0] = np.maximum(p[:, 0], -76.5)  # in front of the lining of the back wall
            add(new[name], key, sound(p.reshape(-1, 3, 3)))
    for key, t in under[0][2].items():
        t = t[t[:, :, 0].min(1) > 60]  # the luggage tub of the SUV stays out
        if len(t):
            add(bay[0][2], key, sound(held(warp(t, **ENGINE), wells, 4.5).reshape(-1, 3, 3)))
    for (_, was, slots), (_, now, mine) in zip(under[1:], bay[1:]):
        for key, t in slots.items():
            t = t.copy()
            t[:, :, :3] += np.subtract(now, was)
            add(mine, key, t)
