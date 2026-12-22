"""Solids of the Kouki source that are not skin: wheels, mirrors and the rear wing with its two feet."""
import numpy as np

NAMES = ["wheel", "mirror", "wing"]
AXLES = ((129.7, 32.4), (-124.0, 32.4))


def solid(name, x, y, z):
    if name == "wheel":
        return (y > 55) & np.logical_or.reduce([np.hypot(x - h, z - r) < r + 1.0 for h, r in AXLES])
    if name == "mirror":
        return (x > 32) & (x < 54) & (z > 83) & (z < 101) & (y > 79.6)
    return (x < -170) & (x > -213) & ((z > 95) | (z > 88.6) & (y > 57) & (y < 71) & (x < -172))
