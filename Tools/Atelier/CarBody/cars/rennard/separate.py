"""Solids of the Rennard source that are not skin: wheels, mirrors and the raised wing with its blade."""
import numpy as np

NAMES = ["wheel", "mirror", "wing"]
AXLES = ((122.2, 36.6), (-122.8, 36.6))


def solid(name, x, y, z):
    if name == "wheel":
        return (y > 52) & np.logical_or.reduce([np.hypot(x - h, z - r) < r + .8 for h, r in AXLES])
    if name == "mirror":
        return (x > 17) & (x < 48) & (z > 79) & (z < 103) & (y > np.interp(z, [80, 84, 88, 90], [89, 86, 82, 79]))
    base = (y < 50.5) & (x < -191.5) & (z > np.interp(x, [-211, -200, -191.5], [86.2, 89, 93]))  # painted base across the tail
    foot = (y >= 50.5) & (y < 70) & (x < -180.3) & (z > np.interp(x, [-206, -200, -190, -180], [82.5, 84.6, 87.9, 90.3]) + 1 - .36 * (y - 52))
    slats = (y < 48) & (x < -178) & (x > -192) & (z < 92.5) & (z > 86)
    return base | foot | slats | (z > 97.2) & (x < -190)
