"""Cabin of the hatchback: the furniture of the SUV cabin fitted to this body, station by station, then held under the new skin."""
import numpy as np
from AurochCabin import cabin as furniture
from AurochConfig import BAY as SUV_BAY, PIVOTS as SUV, STEERING as SUV_WHEEL
from soup import add, faces
from detail import inside_of

STEERING = (24.0, -35.0, 97.0)  # the game sets the wheel here: ShadyportDrivingPose
X = [(-160, -128), (-131, -122), (-97, -90), (-23, -28), (-8, -12), (29, 24), (94, 86), (110, 98)]
Y = [(0, 0), (37, 35), (62, 58), (82, 73), (100, 88)]
Z = [(20, 17), (31, 21), (35, 23.5), (45.4, 36.5), (71, 62), (106, 97), (152, 136)]
ENGINE = dict(x=[(-240, -199), (-231, -196), (-141, -122), (100, 106), (107, 114), (212, 184)], y=[(0, 0), (48, 46), (60, 52)], z=[(48, 45), (59, 50), (92, 82)])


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


def cabin(items, bay, lod, wells):
    body = [(k, v, {}) for k, v in SUV.items()]
    under = [(k, v, {}) for k, v in SUV_BAY.items()]
    furniture(body, under, lod)
    for i, (_, _, slots) in enumerate(body):
        if i in (5, 10):
            continue  # bonnet pads and hatch trim are placed by fit.py
        for key, t in slots.items():
            if key == "Bay272A30":
                t = t.copy()
                t[:, :, :3] += np.subtract(STEERING, SUV_WHEEL)
                add(items[i][2], key, t)
                continue
            p = held(warp(t, X, Y, Z), wells, 2.6 if i == 0 else 3.2).reshape(-1, 3, 3)
            q = faces(p)
            add(items[i][2], key, q[np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 2e-3])
    for key, t in under[0][2].items():
        p = held(warp(t, **ENGINE), wells, 4.5).reshape(-1, 3, 3)
        q = faces(p)
        add(bay[0][2], key, q[np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 2e-3])
    for (_, old, slots), (_, new, mine) in zip(under[1:], bay[1:]):
        for key, t in slots.items():
            t = t.copy()
            t[:, :, :3] += np.subtract(new, old)
            add(mine, key, t)
