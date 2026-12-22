"""Solids of the Sopra source that are not skin: wheels, mirrors and the hoop wing with its two feet."""
import numpy as np

NAMES = ["wheel", "mirror", "wing"]
AXLES = ((130.5, 32.0), (-124.5, 32.0))


def solid(name, x, y, z):
    if name == "wheel":
        return (y > 55) & np.logical_or.reduce([np.hypot(x - h, z - r) < r + .8 for h, r in AXLES])
    if name == "mirror":
        return (x > 19) & (x < 46) & (z > 79.6) & (z < 100) & (y > np.interp(z, [80, 84, 88, 90], [84.8, 80.7, 77.4, 76]))
    return (x < -157) & ((z > 100.2) & (x < -183) & (z > 100.2 + (x + 191) * .8) | (z > 88.5) & (y > 55.5) & (y < 69.4) & (z > np.interp(x, [-200, -157], [90, 95])))
