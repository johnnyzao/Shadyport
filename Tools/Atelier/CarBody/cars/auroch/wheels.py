"""The Auroch's wheels drawn again with clean faces: five Y spokes, flat hub plate, steel disc and dark caliper.

Same diameter, width and design as the wheels of the full car. Made for the left side: outwards is -y, forwards +x.
"""
import numpy as np

from light import crease, normals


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
    """Turn faces so that they look away from (or towards, with a function) a point per face."""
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


def loft(line, section):
    """Bar along points (radius, sideways, y). section: (sideways, y) from one foot to the other."""
    line = np.asarray(line, float)
    t = np.gradient(line[:, :2], axis=0)
    t /= np.linalg.norm(t, axis=1, keepdims=True)
    side = np.c_[-t[:, 1], t[:, 0]]
    rows = []
    for (r, s, y), d in zip(line, side):
        rows.append([(r + d[0] * w, y + h, s + d[1] * w) for w, h in section])
    p = quads(rows, False)
    middle = lambda c: np.c_[c[:, 0], np.interp(c[:, 0], line[:, 0], line[:, 2]) + 2.2, np.interp(c[:, 0], line[:, 0], line[:, 1])]
    return aim(p, lambda c: c - middle(c))


def turned(p, angle):
    c, s = np.cos(angle), np.sin(angle)
    return np.stack([p[..., 0] * c - p[..., 2] * s, p[..., 1], p[..., 0] * s + p[..., 2] * c], -1)


def wheel(R, Rr, yo, yi, caliper):
    """R: tyre, Rr: rim, yo and yi: outer and inner face, caliper: its angle in degrees."""
    out = []
    add = lambda slot, p, angle=40: out.append((slot, p, crease(p, angle)))
    tyre = [(Rr - .3, yo + 1.), (Rr + .9, yo + .3), (Rr + 3.5, yo), (R - 2.2, yo + .3), (R - .6, yo + 1.5), (R, yo + 3.3), (R, yi - 3.3), (R - .6, yi - 1.5), (R - 2.4, yi), (Rr - 1., yi - .6)]
    add("rubber", lathe(tyre, 32, [(.2, -1), (.2, -1), (.2, -1), (1, -1), (1, -.5), (1, 0), (1, .5), (1, 1), (-.2, 1)]), 50)
    lip = [(Rr, yo + 1.1), (Rr - .15, yo + .25), (Rr - 1., yo + .15), (Rr - 1.7, yo + 1.2)]
    add("rim", lathe(lip, 32, [(1, -1), (.1, -1), (-.6, -1)]), 35)
    add("Bay292D35", lathe([(Rr - 1.7, yo + 1.2), (Rr - 2.2, yo + 5.), (Rr - 2.6, 3.)], 32, [(-1, -.3), (-1, 0)]), 35)
    N = 5
    top = lambda r: np.interp(r, [5, 10, 19, Rr], [yo + 3.6, yo + 3.1, yo + 1.6, yo + .5])
    fork, end = .60 * Rr, Rr - .9
    # two ridges with a valley between them, which the fork carries on
    rail = [(-3.1, 4.4), (-2.7, .8), (-2.0, 0), (-1.2, .2), (0, 1.7), (1.2, .2), (2.0, 0), (2.7, .8), (3.1, 4.4)]
    arm = [(-1.9, 4.), (-1.5, .7), (-.5, 0), (.6, .1), (1.4, .8), (1.8, 4.)]
    stem = [(5.2, 0, top(5.4)), (11, 0, top(11)), (fork + 1.2, 0, top(fork + 1.2))]
    spokes = [loft(stem, rail)]
    far = np.radians(19.5)
    for s in (-1, 1):
        elbow, tip = np.array([fork + .3, 1.5]), np.array([end * np.cos(far), end * np.sin(far)])
        middle = (elbow + tip) / 2 + [-.3, .3]
        shape = arm if s < 0 else [(-w, h) for w, h in arm[::-1]]
        spokes.append(loft([(x, s * y, top(np.hypot(x, y)) + up) for (x, y), up in ((elbow - .55 * (middle - elbow) / 2, .15), (middle, 0), (tip, .15))], shape))
    one = np.vstack(spokes)
    add("rim", np.vstack([turned(one, np.pi / 2 + 2 * np.pi * k / N) for k in range(N)]), 25)
    add("Bay292D35", lathe([(8., yo + 9.6), (7., yo + 4.8)], 20, [(1, -.4)], np.pi / 2), 30)
    add("rim", lathe([(7., yo + 4.8), (6.2, yo + 3.3), (3.2, yo + 3.)], 20, [(1, -.6), (.1, -1)], np.pi / 2), 30)
    add("Bay414D59", lathe([(3.2, yo + 3.05), (2.9, yo + 2.2), (.01, yo + 2.)], 16, [(1, -.4), (.1, -1)], np.pi / 2), 40)
    y = yo + 11.
    add("disc", lathe([(.78 * Rr, y), (.352 * Rr, y)], 32, [(0, -1)]), 30)
    add("disc", lathe([(.362 * Rr, y + .1), (.34 * Rr, y - 2.), (7.6, y - 2.2)], 20, [(1, -.2), (0, -1)]), 30)
    add("Bay30333A", lathe([(Rr - 2.5, y + .8), (.77 * Rr, y + .8)], 32, [(0, -1)]), 30)
    add("Bay30333A", lathe([(Rr - .7, yi - 1.8), (.01, yi - 4.)], 24, [(0, 1)]), 30)
    # caliper: a block that follows the disc, with a step along its back
    a = np.radians(caliper) + np.radians(np.linspace(-33, 33, 7))
    lo, hi = .53 * Rr, .855 * Rr
    shape = [(hi - .3, y + .6), (hi, y - 1.), (hi - .5, y - 2.4), (hi - 1.8, y - 3.), (lo + 2.2, y - 3.1), (lo + .4, y - 2.5), (lo, y - .3)]
    slim = [.75, .95, 1, 1, 1, .95, .75]
    rows = []
    for t, k in zip(a, slim):
        m = (lo + hi) / 2
        rows.append([((m + (r - m) * k) * np.cos(t), y + (h - y) * k, (m + (r - m) * k) * np.sin(t)) for r, h in shape])
    centre = lambda c: np.c_[c[:, 0], np.full(len(c), y - .8), c[:, 2]] * [(lo + hi) / 2, 1, (lo + hi) / 2] / np.c_[np.hypot(c[:, 0], c[:, 2]), np.ones(len(c)), np.hypot(c[:, 0], c[:, 2])]
    body = [aim(quads(rows, False), lambda c: c - centre(c))]
    for row, way in ((rows[0], -1), (rows[-1], 1)):
        t = a[0] if way < 0 else a[-1]
        body.append(aim(np.stack([np.stack([row[0], row[i], row[i + 1]]) for i in range(1, len(row) - 1)]), lambda c: np.tile([-np.sin(t) * way, 0, np.cos(t) * way], (len(c), 1))))
    add("Bay292D35", np.vstack(body), 35)
    return out


FRONT = wheel(40., 28.4, -14.5, 14.5, 180)
REAR = wheel(40., 28.4, -14.5, 14.5, 0)
WHEELS = {"Roda_DE": FRONT, "Roda_TE": REAR}
