"""The van's steel wheel drawn again with clean faces: fourteen round holes, a raised ring and the black cap.

Same diameter, width and design as the wheels of the full car (wheel.py). Made for the left side: outwards is -y.
"""
import numpy as np

from light import crease, normals

RADIUS, HALF, HOLES = 34.3, 10.75, 14


def quads(a, b):
    a2, b2 = np.roll(a, -1, 0), np.roll(b, -1, 0)
    return np.stack([np.stack([a, a2, b2], 1), np.stack([a, b2, b], 1)], 1).reshape(-1, 3, 3)


def aim(p, away):
    p = p[np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 1e-6]
    turn = (normals(p) * away(p.mean(1))).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    return p


def ring(r, y, sides, start=-np.pi / 2):
    a = 2 * np.pi * np.arange(sides) / sides + start
    return np.stack([r * np.cos(a), np.full(sides, float(y)), r * np.sin(a)], 1)


def lathe(profile, sides, way):
    """Turned skin. way gives the side to look at, as (radial, axial) for each band of the profile."""
    out = []
    for a, b, (w, z) in zip(profile, profile[1:], way):
        out.append(aim(quads(ring(*a, sides), ring(*b, sides)), lambda c: np.c_[c[:, 0] * w, np.full(len(c), z * 30.), c[:, 2] * w]))
    return np.vstack(out)


def disc(r):
    """Depth of the pressed band the holes stand in."""
    return -(3.6 + (16.9 - r) / 4.8 * 1.6)


def holes():
    """The band from 12.1 to 16.9 cm with its round holes, and the short wall of each hole."""
    at = lambda r, a, more=0: np.stack([r * np.cos(a), disc(r) + more, r * np.sin(a)], -1)
    band, inner = [], []
    step = 2 * np.pi / HOLES
    for h in range(HOLES):
        c = h * step - np.pi / 2
        t = 2 * np.pi * np.arange(8) / 8
        r, a = 14.5 + 1.55 * np.cos(t), c + 1.55 * np.sin(t) / 14.5
        rim, back = at(r, a), at(r, a, 1.2)
        # points of the cell opposite those of the hole; the corners of the cell are the ones at 45 degrees
        q = np.array([(16.9, 0), (16.9, .5), (14.5, .5), (12.1, .5), (12.1, 0), (12.1, -.5), (14.5, -.5), (16.9, -.5)])
        box = at(q[:, 0], c + q[:, 1] * step)
        band.append(quads(box, rim))
        inner.append(aim(quads(rim, back), lambda m: rim.mean(0) - m))
    return aim(np.vstack(band), lambda m: np.tile([0, -1., 0], (len(m), 1))), np.vstack(inner)


def wheel():
    out = []
    add = lambda slot, p, angle=40: out.append((slot, p, crease(p, angle)))
    tyre = [(20.4, -9.4), (23, -10.5), (29.6, -HALF), (33, -9.6), (RADIUS, -7.6), (RADIUS, 7.6), (33, 9.6), (29.6, HALF), (20.4, 9.4)]
    add("rubber", lathe(tyre, 32, [(.1, -1), (.1, -1), (.5, -1), (1, -1), (1, 0), (1, 1), (.5, 1), (.1, 1)]), 50)
    n = 2 * HOLES
    add("aluminium", lathe([(20.7, -9.1), (20.7, -9.9), (19.6, -9.8), (19.0, -8.6), (18.3, -5.6), (17.4, -3.2), (16.9, -3.6)], n, [(1, 0), (0, -1), (-1, -1), (-1, -.3), (-1, -.4), (.6, -1)]), 35)
    band, inner = holes()
    add("aluminium", band, 20)
    add("aluminium", inner, 60)
    add("aluminium", lathe([(12.1, -5.2), (10.4, -6.2), (8.2, -6.2), (6.4, -5.0)], n, [(1, -1), (0, -1), (-1, -1)]), 35)
    add("Bay1A1D22", lathe([(6.7, -4.4), (6.2, -7.2), (4.8, -8.2), (.01, -8.4)], 20, [(1, -.3), (.5, -1), (0, -1)]), 35)
    add("Bay15181C", lathe([(17.4, -1.4), (6., -1.4)], n, [(0, -1)]), 30)  # dark behind the holes
    add("Bay3A3E44", lathe([(20.6, 9.4), (18.8, 9.2), (18.4, 2.)], n, [(0, 1), (-1, .1)]), 40)
    add("Bay3A3E44", lathe([(18.4, 2.), (.01, 2.)], n, [(0, 1)]), 30)
    return out


WHEELS = {"Roda_DE": wheel(), "Roda_TE": wheel()}
