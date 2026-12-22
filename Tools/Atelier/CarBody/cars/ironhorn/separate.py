"""Parts of the truck that are not skin. y is the distance from the centre line."""
import numpy as np

NAMES = ("wheel", "mirror")


def solid(name, x, y, z):
    if name == "wheel":
        return np.logical_or.reduce([(np.hypot(x - h, z - 42.1) < 45) & (y > 55) for h in (199.1, -180)])
    return (y > np.interp(z, [120, 142, 170], [113, 101, 96])) & (x > 70) & (x < 130) & (z > 125) & (z < 172)
