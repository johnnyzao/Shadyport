"""Solids of the Lamborghini source that are not skin. They would hide the bodywork behind them in the sheets."""
import numpy as np

NAMES = ["wheel", "mirror", "spine", "wing", "fin"]
AXLES = ((114.0, 34.5), (-139.0, 37.0))
FIN = [(148, 47), (170, 45), (180, 35), (189, 24), (189, 16.6), (148, 16.6)]


def inside(x, z, q):
    r = np.zeros(len(x), bool)
    for (ax, az), (bx, bz) in zip(q, q[1:] + q[:1]):
        if az != bz:
            r ^= ((az > z) != (bz > z)) & (x < ax + (z - az) * (bx - ax) / (bz - az))
    return r


def solid(name, x, y, z):
    if name == "wheel":
        return (y > 55) & np.logical_or.reduce([np.hypot(x - h, z - r) < r + 1.4 for h, r in AXLES])
    if name == "mirror":
        return (x > 43) & (x < 71) & (z > 72) & (y + 1.2 * (z - 73) > 96.5) & (y > 82)
    deck = np.interp(x, [-235, -205, -188], [91.0, 91.4, 93.4])
    if name == "spine":
        return (x < -186) & (y < 5.5) & (z > deck)
    if name == "wing":
        return (x < -186) & (z > deck)
    return (np.hypot(x - 114, z - 35) > 39.3) & inside(x, z, FIN) & (y > np.interp(x, [150, 165, 178, 189], [90.4, 87.2, 83.4, 79.2]))
