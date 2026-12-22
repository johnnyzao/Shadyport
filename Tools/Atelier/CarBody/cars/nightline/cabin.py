"""Cabin of the coupe: the furniture of the SUV cabin fitted to this body, station by station, then held under the new skin. Two long doors, two small seats behind."""
import numpy as np
from AurochCabin import cabin as furniture
from AurochConfig import BAY as SUV_BAY, PIVOTS as SUV, STEERING as SUV_WHEEL
from soup import add, faces
from detail import inside_of

STEERING = (27.0, -35.0, 90.0)  # the game must set the wheel here: ShadyportDrivingPose
X = [(-177, -118), (-131, -107), (-109, -86.5), (-97, -82), (-62, -62), (-32, -34), (-8, -11), (30, 29), (52, 50), (82, 75), (98, 88)]
Y = [(0, 0), (37, 35), (62, 56), (82, 70), (92, 79), (100, 85)]
Z = [(20, 17.5), (31, 21), (35, 23), (45.4, 33), (71, 56), (106, 90), (152, 127)]
DOOR = [(-16, -47), (64, 57), (80, 71)]  # the short door of the SUV drawn out to this long one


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


def cabin(items, lod, wells):
    old = [(k, v, {}) for k, v in SUV.items()]
    furniture(old, [(k, v, {}) for k, v in SUV_BAY.items()], lod)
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
            if name == "Body":  # its posts stand in the middle of the long door
                p = t[:, :, :3]
                t = t[~((abs(p[:, :, 1]).min(1) > 70) & (p[:, :, 0].max(1) < -20) & (p[:, :, 0].min(1) > -36) & (p[:, :, 2].max(1) > 60))]
                if not len(t):
                    continue
            p = held(warp(t, X if name == "Body" else DOOR, Y, Z), wells, 2.6 if name == "Body" else 3.2).reshape(-1, 3, 3)
            add(new[name], key, sound(p))
