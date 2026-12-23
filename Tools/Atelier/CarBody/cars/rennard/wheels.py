"""The Rennard's wheels drawn again with clean faces: ten thin spokes, one round centre nut, drilled steel disc.

Same diameter, width and spokes as the wheels of the full car (wheel.py). Made for the left side: outwards is -y, forwards +x.
"""
import numpy as np

from light import crease, normals

FACE, EDGE = "Bay3A3E44", "Bay1F2226"


def quads(rows, closed=True):
    """Faces between neighbouring rows of points."""
    R = np.asarray(rows, float)
    a, b = R[:-1], R[1:]
    if closed:
        a2, b2 = np.roll(a, -1, 1), np.roll(b, -1, 1)
    else:
        a, a2, b, b2 = a[:, :-1], a[:, 1:], b[:, :-1], b[:, 1:]
    return np.stack([np.stack([a, a2, b2], 2), np.stack([a, b2, b], 2)], 2).reshape(-1, 3, 3)


def aim(p, away):
    """Turn faces so that they look along the way given for each middle."""
    p = p[np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 1e-6]
    turn = (normals(p) * away(p.mean(1))).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    return p


def ring(r, y, sides):
    a = 2 * np.pi * (np.arange(sides) / sides) - np.pi / 2
    return np.stack([r * np.cos(a), np.full(sides, float(y)), r * np.sin(a)], 1)


def lathe(profile, sides, way):
    """Turned skin. way gives the side to look at, as (radial, axial) for each band of the profile."""
    out = []
    for a, b, (w, z) in zip(profile, profile[1:], way):
        p = quads([ring(*a, sides), ring(*b, sides)])
        out.append(aim(p, lambda c: np.c_[c[:, 0] * w, np.full(len(c), z * 30.), c[:, 2] * w]))
    return np.vstack(out)


def turned(p, angle):
    c, s = np.cos(angle), np.sin(angle)
    return np.stack([p[..., 0] * c - p[..., 2] * s, p[..., 1], p[..., 0] * s + p[..., 2] * c], -1)


def wheel(R, half, b):
    """R: tyre, half: half its width, b: radius of the rim edge."""
    out = []
    add = lambda slot, p, angle=40: out.append((slot, p, crease(p, angle)))
    h, w = half, R - b
    tyre = [(b - .2, 1.3 - h), (b + .22 * w, .3 - h), (b + .55 * w, -h), (R - 1.2, .9 - h), (R, 2.6 - h), (R, h - 2.6), (R - 1.2, h - .9), (b + .55 * w, h), (b - .6, h - .8)]
    add("rubber", lathe(tyre, 30, [(-.2, -1), (.1, -1), (.6, -1), (1, -.6), (1, 0), (1, .6), (.4, 1), (-.2, 1)]), 50)
    lip = [(b, 1.6 - h), (b, .9 - h), (b - 1.3, 1.2 - h), (b - 1.7, 3.4 - h)]
    add(FACE, lathe(lip, 32, [(1, -.4), (-.2, -1), (-1, -.3)]), 35)
    add("Bay292D35", lathe([(b - 1.7, 3.4 - h), (b - 2.2, 4.)], 32, [(-1, -.1)]), 35)
    # ten spokes: narrow at the hub, a little hollow in the middle and wide where they meet the rim
    hub = 3.4 - h
    span = b - 7.
    section = [(-1.15, 4.), (-1, .55), (-.5, 0), (.5, 0), (1, .55), (1.15, 4.)]
    rows = np.array([[(5.6 + span * f, y + d, s * k) for s, d in section] for f, k, y in ((0, 1.35, hub + .2), (.28, 1., hub - .15), (.62, .98, hub - .8), (1, 2., 1.6 - h))])
    core = lambda c: np.c_[np.zeros(len(c)), np.interp(c[:, 0], rows[:, 0, 0], rows[:, 2, 1]) + 1.6, np.zeros(len(c))]
    for slot, k in ((EDGE, (0, 1)), (FACE, (1, 2, 3, 4)), (EDGE, (4, 5))):
        one = aim(quads(rows[:, k], False), lambda c: (c - core(c)) * [0, 1, 1])
        add(slot, np.vstack([turned(one, np.pi / 2 + np.pi * i / 5) for i in range(10)]), 35)
    add(FACE, lathe([(7.4, -2.7), (7.2, hub + 1.2), (6.2, hub)], 16, [(1, -.1), (.8, -1)]), 35)
    add(EDGE, lathe([(6.2, hub), (5., hub + .4)], 16, [(0, -1)]), 35)
    add("LampRim", lathe([(5., hub + .4), (4.8, hub - .9), (3.4, hub - 1.3), (2.9, hub - .6), (.01, hub - .5)], 16, [(1, -.1), (.5, -1), (-1, -.3), (0, -1)]), 30)
    y = -.4  # outer face of the brake disc
    add("disc", lathe([(b - 5.2, y + 1.6), (b - 5.2, y), (9.2, y)], 22, [(1, 0), (0, -1)]), 30)
    add("disc", lathe([(9.2, y), (8.8, y - 2.2), (6., y - 2.4)], 16, [(1, -.2), (0, -1)]), 30)
    add("onyx", lathe([(b - 2., y + 1.7), (b - 6.4, y + 1.7)], 22, [(0, -1)]), 30)
    add("onyx", lathe([(b - .5, h - 1.5), (.01, h - 4.)], 24, [(0, 1)]), 30)
    return out


WHEELS = {"Roda_DE": wheel(34.35, 12.75, 26.0), "Roda_TE": wheel(36.1, 15.5, 27.3)}
