"""The Nightline's wheel drawn again with clean faces: six broad spokes, five nuts and a plain steel disc.

Same diameter, width and spokes as wheel.py of the full car. Made for the left side: outwards is -y. d counts outwards from the axle.
"""
import numpy as np

from light import crease, normals

R = 32.65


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
    """Turn faces so that they look along away, a direction for each face centre."""
    p = p[np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 1e-6]
    turn = (normals(p) * away(p.mean(1))).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    return p


def ring(r, d, sides, start=-np.pi / 2):
    a = 2 * np.pi * np.arange(sides) / sides + start
    return np.stack([r * np.cos(a), np.full(sides, -float(d)), r * np.sin(a)], 1)


def lathe(profile, sides, core, start=-np.pi / 2):
    """Turned skin seen from outside of core, a point (radius, depth) inside the solid or on the far side of a single skin."""
    p = quads([ring(*q, sides, start) for q in profile])

    def away(c):
        r = np.maximum(np.hypot(c[:, 0], c[:, 2]), 1e-6)
        k = r - core[0]
        return np.c_[c[:, 0] / r * k, c[:, 1] + core[1], c[:, 2] / r * k]
    return aim(p, away)


def spoke(angle):
    """A raised face with soft bevels, wider at hub and rim, and sides that go down to the disc."""
    c, u = np.array([np.cos(angle), 0, np.sin(angle)]), np.array([-np.sin(angle), 0, np.cos(angle)])
    stations = [(5.0, 3.0, 6.3), (9, 2.45, 7.0), (14, 2.25, 8.0), (18.4, 2.5, 9.1), (22.3, 3.5, 10.55)]
    section = [(-1.25, 4.4), (-1, .9), (-.62, 0), (.62, 0), (1, .9), (1.25, 4.4)]
    rows = np.array([[c * r + u * w * f - [0, d - e, 0] for f, e in section] for r, w, d in stations])
    out = []
    for a, b in zip(rows, rows[1:]):
        core = (a.mean(0) + b.mean(0)) / 2 + [0, .8, 0]
        out.append(aim(quads([a, b], False), lambda q: q - core))
    return np.vstack(out)


def nut(angle):
    c = np.array([4.5 * np.cos(angle), 0, 4.5 * np.sin(angle)])
    a, b = ring(.72, 6.0, 6) + c, ring(.62, 7.5, 6) + c
    top = np.stack([np.stack([b[0], b[i], b[i + 1]]) for i in range(1, 5)])
    return np.vstack([aim(quads([a, b]), lambda q: (q - c) * [1, 0, 1]), aim(top, lambda q: np.tile([0, -1., 0], (len(q), 1)))])


def wheel(n=32):
    out = []
    add = lambda slot, p, angle=40: out.append((slot, p, crease(p, angle)))
    tyre = [(23.5, 10.5), (25.6, 11.9), (29.6, 12.25), (31.7, 11.3), (R, 9), (R, -9), (31.7, -11.3), (29.6, -12.25), (23.6, -10.6)]
    add("rubber", lathe(tyre, n, (27.5, 0)), 50)
    add("rim", lathe([(21.6, 8.6), (22.3, 10.9), (22.9, 11.3), (23.9, 11.3), (24.1, 10.6)], n, (23.2, 9.2)), 35)
    add("Bay292D35", lathe([(21.6, 8.6), (21.1, -3.2)], n, (30, 3)))
    add("Bay1A1D22", lathe([(23.8, -10.6), (.01, -9.6)], 24, (12, 0)))
    add("Bay15181C", lathe([(21.2, -3), (15.8, -3)], 24, (18, -8)))
    add("disc", lathe([(16.2, -1.4), (16.2, .6), (7.4, .6)], n, (12, -.6)), 30)
    # the bell of the disc closes the space behind the hub
    add("rim", lathe([(7.4, .5), (7.0, 1.6), (6.7, 5.9), (5.5, 6.8), (3.4, 6.5)], 24, (4, 0)), 35)
    add("rim", lathe([(3.4, 6.5), (3.3, 7.4), (2.8, 7.9), (.01, 7.9)], 18, (1, 0)), 35)
    add("Bay1A1D22", np.vstack([nut(2 * np.pi * (k + .5) / 5) for k in range(5)]), 30)
    add("rim", np.vstack([spoke(np.pi / 2 + 2 * np.pi * k / 6) for k in range(6)]), 32)
    return out


WHEELS = {"Roda_DE": wheel(), "Roda_TE": wheel()}
