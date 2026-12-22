"""Solids of the Stern source that are not skin: wheels and mirrors. They would hide the bodywork behind them in the sheets."""
import numpy as np

NAMES = ["wheel", "mirror"]
AXLES = ((167.8, 35.6), (-141.3, 35.6))


def solid(name, x, y, z):
    if name == "wheel":
        return (y > 55) & np.logical_or.reduce([np.hypot(x - h, (z - r) * 1.035) < r + 1.6 for h, r in AXLES])
    return (x > 52) & (x < 80) & (z > 95) & (z < 116) & (y > 82.5) & (y + .55 * (z - 98) > 85.5)
