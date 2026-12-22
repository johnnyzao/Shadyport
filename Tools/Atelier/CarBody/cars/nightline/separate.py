"""Solids of the Nightline source that are not skin: wheels, mirrors and the rear wing with its two feet."""
import numpy as np

NAMES = ["wheel", "mirror", "wing"]
AXLES = ((136.2, 32.6), (-129.4, 32.6))


def solid(name, x, y, z):
    if name == "wheel":
        return (y > 55) & np.logical_or.reduce([np.hypot(x - h, z - r) < r + 1.4 for h, r in AXLES])
    if name == "mirror":
        return (x > 36) & (x < 58) & (z > 90) & (z < 106) & (y > 79.5) & (y + .55 * (z - 92) > 82)
    return (x < -181) & (x > -221) & ((z > 102.6) | (z > 100.2) & (y > 34) & (y < 50) & (x < -183))
