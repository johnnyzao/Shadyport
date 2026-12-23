"""The Kouki's 16-inch wheels drawn again with clean faces: five pairs of bright spokes, five nuts, steel disc, separate rubber.

Same diameter, width and design as the wheels of the full car (wheel.py). Made for the left side: outwards is -y, forwards +x.
"""
import importlib.util
from pathlib import Path

import numpy as np

from light import crease

_at = importlib.util.spec_from_file_location("lambo_wheels", Path(__file__).parents[1] / "lambo/wheels.py")
_tools = importlib.util.module_from_spec(_at)
_at.loader.exec_module(_tools)
aim, lathe, quads, ring, turned = (getattr(_tools, k) for k in ("aim", "lathe", "quads", "ring", "turned"))

R = 31.6
UP = np.pi / 2
# radius, half the distance between the two spokes of a pair, half width, height of the bright face
STATIONS = [(4.6, 1.7, 1.75, 6.0), (8.5, 2.25, 1.35, 6.7), (13.5, 2.75, 1.3, 7.6), (17.6, 3.3, 1.55, 8.5), (20.2, 3.7, 2.1, 9.2)]


def spokes(section):
    """All ten spokes along one part of their section: (share of the half width, depth under the face)."""
    out = []
    for s in (-1, 1):
        rows = [[(r, -(d - e), s * off + w * f) for f, e in section] for r, off, w, d in STATIONS]
        core = lambda c: np.c_[c[:, 0], -np.interp(c[:, 0], *np.array(STATIONS)[:, [0, 3]].T) + 2.6, s * np.interp(c[:, 0], *np.array(STATIONS)[:, [0, 1]].T)]
        out.append(aim(quads(rows, False), lambda c: c - core(c)))
    one = np.vstack(out)
    return np.vstack([turned(one, UP + 2 * np.pi * k / 5) for k in range(5)])


def wheel():
    out = []
    add = lambda slot, p, angle=40: out.append((slot, p, crease(p, angle)))
    tyre = [(21.2, -8.9), (23.2, -10.0), (27.6, -10.25), (30.4, -9.4), (R, -7.6), (R, 7.6), (30.4, 9.4), (27.0, 10.25), (21.2, 8.9)]
    add("rubber", lathe(tyre, 36, [(.2, -1), (.2, -1), (1, -1), (1, -.5), (1, 0), (1, .5), (1, 1), (.2, 1)], UP), 50)
    add("WheelLip", lathe([(21.4, -8.8), (21.35, -9.6), (20.9, -9.75), (20.0, -9.5), (19.6, -7.6)], 36, [(1, -.2), (.1, -1), (-.3, -1), (-1, -.1)], UP), 35)
    add("WheelBarrel", lathe([(19.6, -7.6), (19.2, -2.), (19.0, 3.)], 30, [(-1, 0), (-1, 0)], UP), 35)
    add("WheelBack", lathe([(19.1, 3.), (.01, 3.)], 24, [(0, -1)], UP))
    add("WheelBack", lathe([(21.2, 8.9), (19.4, 8.7), (19., 4.), (.01, 4.)], 24, [(0, 1), (-1, .3), (0, 1)], UP))
    add("disc", lathe([(14.4, 1.), (14.4, -.4), (6.6, -.4)], 30, [(1, 0), (0, -1)], UP), 30)
    add("WheelFace", spokes([(-1, .55), (-.5, 0), (.5, 0), (1, .55)]), 40)
    for flank in ([(-1.15, 4.2), (-1, .55)], [(1, .55), (1.15, 4.2)]):
        add("WheelFlank", spokes(flank), 40)
    add("WheelFace", lathe([(7.4, -2.), (7.2, -5.2), (6.2, -6.4), (3.4, -6.6), (3.2, -7.2), (.01, -7.3)], 24, [(1, 0), (1, -.6), (0, -1), (1, -.3), (0, -1)], UP), 35)
    for k in range(5):
        t = 2 * np.pi * (k + .5) / 5 + UP
        nut = np.vstack([lathe([(.75, -5.9), (.75, -6.9)], 6, [(1, 0)]), lathe([(.75, -6.9), (.01, -6.9)], 6, [(0, -1)])])
        add("WheelNut", nut + [5. * np.cos(t), 0, 5. * np.sin(t)], 30)
    return out


WHEEL = wheel()
WHEELS = {"Roda_DE": WHEEL, "Roda_TE": WHEEL}
