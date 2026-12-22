"""Parts of the van that are not skin. y is the distance from the centre line."""
import numpy as np

NAMES = ("wheel", "mirror", "antenna")


def solid(name, x, y, z):
    if name == "wheel":
        return np.logical_or.reduce([(np.hypot(x - h, z - 34.3) < 36.5) & (y > 40) for h in (149.6, -147.9)])
    if name == "mirror":
        return (y > np.interp(z, [90, 118, 140], [93.5, 85, 79])) & (x > 40) & (x < 100) & (z > 95) & (z < 140)
    return (y < 6) & (x > 15) & (x < 70) & (z > np.interp(x, [15, 60, 70], [188, 178, 176]))
