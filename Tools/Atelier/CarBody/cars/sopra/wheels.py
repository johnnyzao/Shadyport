"""The Sopra's wheel drawn again with clean faces: ten single spokes, five nuts, steel disc.

Same diameter, width and design as the wheel of the full car (wheel.py). Made for the left side: outwards is -y, forwards +x.
"""
import numpy as np

from light import crease, normals

R = 31.8
FACE, EDGE, WELL = "Bay66696D", "Bay3C3F43", "Bay292D35"


def quads(rows, closed=True):
    """Faces between neighbouring rows of points."""
    r = np.asarray(rows, float)
    a, b = r[:-1], r[1:]
    if closed:
        a2, b2 = np.roll(a, -1, 1), np.roll(b, -1, 1)
    else:
        a, a2, b, b2 = a[:, :-1], a[:, 1:], b[:, :-1], b[:, 1:]
    return np.stack([np.stack([a, a2, b2], 2), np.stack([a, b2, b], 2)], 2).reshape(-1, 3, 3)


def aim(p, away):
    """Turn faces so that they look along away, a function of their middles."""
    p = p[np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 1e-6]
    turn = (normals(p) * away(p.mean(1))).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    return p


def ring(r, y, sides, start=0.):
    a = 2 * np.pi * (np.arange(sides) / sides) + start
    return np.stack([r * np.cos(a), np.full(sides, float(y)), r * np.sin(a)], 1)


def lathe(profile, sides, way, start=-np.pi / 2):
    """Turned skin. way gives the side to look at, as (radial, axial) for each band of the profile."""
    out = []
    for (a, b), (w, z) in zip(zip(profile, profile[1:]), way):
        p = quads([ring(*a, sides, start), ring(*b, sides, start)])
        out.append(aim(p, lambda c: np.c_[c[:, 0] * w, np.full(len(c), z * 30.), c[:, 2] * w]))
    return np.vstack(out)


def wheel():
    out = []
    add = lambda slot, p, angle=40: out.append((slot, p, crease(p, angle)))
    tyre = [(23.8, -9.8), (25.4, -10.7), (28.6, -10.9), (30.8, -10.1), (R, -8.4), (R, 8.4), (30.8, 10.1), (28.6, 10.9), (23.8, 9.8)]
    add("rubber", lathe(tyre, 32, [(-.3, -1), (.1, -1), (.4, -1), (1, -1), (1, 0), (1, 1), (.4, 1), (-.2, 1)]), 50)
    add(FACE, lathe([(24.0, -9.6), (24.0, -10.3), (22.6, -10.0), (22.2, -8.0)], 32, [(1, 0), (-.1, -1), (-1, -.2)]), 35)
    add(WELL, lathe([(22.2, -8.0), (21.8, -2), (21.6, 3)], 32, [(-1, 0), (-1, 0)]), 40)
    # ten evenly spaced spokes: they start wide at the hub, narrow, and widen again into the rim
    face, edge = [], []
    stations = [(5.4, 1.75, 5.7), (9.2, 1.3, 6.9), (14.6, 1.2, 8.0), (19.6, 1.45, 8.9), (22.6, 2.2, 9.5)]
    for k in range(10):
        t = 2 * np.pi * k / 10 + np.pi / 2
        c, u = np.array([np.cos(t), 0, np.sin(t)]), np.array([-np.sin(t), 0, np.cos(t)])
        rows = np.array([[c * r + u * (w * f) - [0, d - e, 0] for f, e in ((-1.15, 4.0), (-1, .55), (-.5, 0), (.5, 0), (1, .55), (1.15, 4.0))] for r, w, d in stations])
        core = lambda q: q - (c * (q @ c)[:, None] - np.outer(np.interp(q @ c, [5.4, 22.6], [2.6, 6.4]), [0, 1, 0]))
        face.append(aim(quads(rows[:, 1:5], False), core))
        edge += [aim(quads(rows[:, :2], False), core), aim(quads(rows[:, 4:], False), core)]
    add(FACE, np.vstack(face), 35)
    add(EDGE, np.vstack(edge), 35)
    hub = np.vstack([lathe([(7.0, -2), (6.9, -5.0), (6.0, -6.2), (3.5, -6.4), (3.3, -7.0)], 20, [(1, 0), (1, -1), (0, -1), (1, -.4)])])
    cap = ring(3.3, -7.0, 20, -np.pi / 2)
    lid = aim(np.stack([np.stack([cap[0], cap[i], cap[i + 1]]) for i in range(1, 19)]), lambda c: np.tile([0, -1., 0], (len(c), 1)))
    add(FACE, np.vstack([hub, lid]), 30)
    nuts = []
    for k in range(5):
        t = 2 * np.pi * (k + .5) / 5 + np.pi / 2
        c = np.array([5.0 * np.cos(t), 0, 5.0 * np.sin(t)])
        low, top = ring(.75, -5.4, 6) + c, ring(.75, -6.75, 6) + c
        nuts.append(aim(quads([low, top]), lambda q: (q - c) * [1, 0, 1]))
        nuts.append(aim(np.stack([np.stack([top[0], top[i], top[i + 1]]) for i in range(1, 5)]), lambda q: np.tile([0, -1., 0], (len(q), 1))))
    add("Bay1A1D22", np.vstack(nuts), 30)
    add("disc", lathe([(16.4, 1), (16.4, -.4), (9.6, -.4)], 30, [(1, 0), (0, -1)]), 30)
    add("Bay7C828A", lathe([(9.6, -.4), (9.2, -1.6), (6.9, -1.8)], 20, [(1, -.2), (0, -1)]), 30)
    add("onyx", lathe([(21.7, 3), (15.8, 3)], 30, [(0, -1)]), 30)  # nothing is seen behind the disc
    # the side that looks at the car
    add(WELL, lathe([(23.9, 9.8), (22.2, 9.6), (21.6, 4)], 30, [(0, 1), (-1, .2)]), 40)
    add("onyx", lathe([(21.7, 4), (.01, 4)], 30, [(0, 1)]), 30)
    return out


WHEEL = wheel()
WHEELS = {"Roda_DE": WHEEL, "Roda_TE": WHEEL}
