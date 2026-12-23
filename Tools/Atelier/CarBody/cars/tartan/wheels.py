"""The Tartan's wheel drawn again with clean faces: five pairs of bright blades over a dark dish, steel disc, no caliper.

Same diameter, width and design as the wheels of the full car (wheel.py). Drawn with the outside at +y, then turned over for the left side.
"""
import numpy as np

from light import crease, normals


def ring(r, d, sides):
    a = 2 * np.pi * np.arange(sides) / sides
    return np.stack([r * np.cos(a), np.full(sides, float(d)), r * np.sin(a)], 1)


def strip(a, b, closed=True):
    a2, b2 = np.roll(a, -1, 0), np.roll(b, -1, 0)
    t = np.stack([np.stack([a, a2, b2], 1), np.stack([a, b2, b], 1)], 1)
    return (t if closed else t[:-1]).reshape(-1, 3, 3)


def aim(p, heart):
    """Faces that look away from a point each."""
    ok = np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 1e-6
    p, heart = p[ok], heart[ok]
    turn = (normals(p) * (p.mean(1) - heart)).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    return p


def lathe(profile, core, sides):
    """core: a point (radius, depth) inside the solid, or on the far side of a single skin."""
    out = []
    for a, b in zip(profile, profile[1:]):
        p = strip(ring(*a, sides), ring(*b, sides))
        c = p.mean(1)
        r = np.maximum(np.hypot(c[:, 0], c[:, 2]), 1e-6)
        out.append(aim(p, np.c_[c[:, 0] / r * core[0], np.full(len(c), float(core[1])), c[:, 2] / r * core[0]]))
    return np.vstack(out)


def blades():
    """Stations from hub to rim: radius, angle, half width, depth of the face, as on the full car. A narrow bevel catches the light."""
    bright, dark = [], []
    for k in range(5):
        for s in (-1, 1):
            base = 2 * np.pi * k / 5 + np.pi / 2
            rows = []
            for r, t, w, d in ((5.6, .16, 1.25, 7.9), (11, .20, 1.45, 8.5), (17, .262, 1.95, 9.4), (23.1, .335, 2.7, 10.5)):
                c = np.array([np.cos(base + s * t), 0, np.sin(base + s * t)]) * r
                u = np.array([-np.sin(base + s * t), 0, np.cos(base + s * t)]) * w
                lift = lambda x: np.array([0, x, 0])
                left, right = d - .25 * (s > 0), d - .25 * (s < 0)
                rows.append([c - u * 1.18 + lift(d - 4.6), c - u + lift(left - .3), c - u * .86 + lift(left), c + u * .86 + lift(right), c + u + lift(right - .3), c + u * 1.18 + lift(d - 4.6)])
            rows = np.array(rows)
            heart = np.repeat((rows[1:, 2:4].mean(1) + rows[:-1, 2:4].mean(1)) / 2 - [0, 2.5, 0], 2, 0)
            for i in range(5):
                p = aim(strip(rows[:, i], rows[:, i + 1], False), heart)
                (bright if i in (1, 2, 3) else dark).append(p)
    return np.vstack(bright), np.vstack(dark)


def wheel():
    out = []

    def add(slot, p, angle):
        p = p[:, [0, 2, 1]] * [1, -1, 1]  # turned over: outwards is -y
        out.append((slot, p, crease(p, angle)))
    dark = "Bay1A1D22"
    add("rubber", lathe([(24.1, -10.4), (26, -11.5), (29.4, -11.75), (31.2, -10.6), (32, -8.4), (32, 8.4), (31.2, 10.6), (29.4, 11.75), (26, 11.5), (24.1, 10.2)], (27.5, 0), 40), 50)
    add("rim", lathe([(22.9, 9.6), (23.2, 11.), (24.3, 11.1), (24.3, 10.1)], (23.8, 9.2), 40), 35)
    add(dark, lathe([(22.9, 9.6), (22.4, 2), (22.2, -3)], (30, 0), 40), 35)
    add(dark, lathe([(24.2, -10.4), (22.6, -10.2), (22.2, -4)], (23.6, -8), 24), 35)
    add(dark, lathe([(22.4, -4), (.01, -4)], (10, 0), 24), 35)
    add("Bay15181C", lathe([(22.4, -3), (.01, -3)], (10, -8), 40), 35)
    add("Bay7C828A", lathe([(16.4, -1), (16.4, .4), (7.4, .4)], (12, -.6), 32), 35)
    add(dark, lathe([(7.6, -1), (7.6, 6.4), (5.2, 8.2), (2.9, 8.2)], (1, 0), 20), 35)
    add("Bay9EAAB6", lathe([(3.1, 8.1), (3.1, 8.7), (.01, 8.7)], (1, 5), 20), 35)
    face, side = blades()
    add("aluminium", face, 20)
    add(dark, side, 20)
    return out


WHEEL = wheel()
WHEELS = {"Roda_DE": WHEEL, "Roda_TE": WHEEL}
