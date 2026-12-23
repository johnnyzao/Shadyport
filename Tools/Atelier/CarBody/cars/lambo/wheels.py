"""The Lambo's wheels drawn again with clean faces: seven forked spokes, one hexagon nut, steel disc and red caliper.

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
    tyre = [(Rr - .3, yo + 1.), (Rr + .9, yo + .15), (Rr + 2.6, yo - .4), (R - 2., yo + .1), (R - .5, yo + 1.5), (R, yo + 3.3), (R, yi - 3.3), (R - .5, yi - 1.5), (R - 2.2, yi), (Rr - 1., yi - .6)]
    add("rubber", lathe(tyre, 30, [(.2, -1), (.2, -1), (.2, -1), (1, -1), (1, -.5), (1, 0), (1, .5), (1, 1), (-.2, 1)]), 50)
    lip = [(Rr, yo + 1.1), (Rr - .15, yo + .2), (Rr - 1.1, yo + .1), (Rr - 1.9, yo + 1.3), (Rr - 2.4, yo + 4.5), (Rr - 2.6, 3.)]
    add("Bay26292C", lathe(lip, 30, [(1, -1), (.1, -1), (-.6, -1), (-1, -.3), (-1, 0)]), 35)
    N = 7
    top = lambda r: np.interp(r, [5, 9, 18, Rr], [yo + 4.6, yo + 4., yo + 2.2, yo + .7])
    fork, end = .64 * Rr, Rr - 1.
    stem = [(r, 0, top(r)) for r in (5.2, 11, fork + .9)]
    rail = [(-2.1, 3.4), (-1.95, .5), (-1.45, 0), (-.75, .1), (0, 1.3), (.75, .1), (1.45, 0), (1.95, .5), (2.1, 3.4)]
    arm = [(-1.4, 3.), (-1.2, .75), (0, 0), (1.2, .75), (1.4, 3.)]
    spokes = [loft(stem, rail)]
    for s in (-1, 1):
        far = np.radians(16.5) * s
        spokes.append(loft([(fork - 1., s * .35, top(fork) + .12), ((fork + end) / 2, s * (.35 + end * abs(np.sin(far))) / 2, top((fork + end) / 2)), (end * np.cos(far), end * np.sin(far), top(end) + .2)], arm))
    one = np.vstack(spokes)
    add("Bay26292C", np.vstack([turned(one, np.pi / 2 + 2 * np.pi * k / N) for k in range(N)]), 25)
    hub = [(7.6, yo + 6.), (7.2, yo + 4.4), (4.6, yo + 3.7)]
    add("Bay26292C", lathe(hub, 21, [(1, -.4), (.2, -1)], np.pi / 2), 30)
    add("Bay26292C", lathe([(5.4, yo + 3.75), (3.7, yo + 1.9), (2.4, yo + 1.5)], 6, [(1, -.4), (.2, -1)], np.pi / 2), 20)
    c = ring(2.4, yo + 1.5, 6, np.pi / 2)
    add("Bay26292C", aim(np.stack([np.stack([c[0], c[i], c[i + 1]]) for i in range(1, 5)]), lambda c: np.tile([0, -1., 0], (len(c), 1))), 20)
    y = yo + 9.2
    add("disc", lathe([(.80 * Rr, y), (.36 * Rr, y)], 30, [(0, -1)]), 30)
    add("disc", lathe([(.36 * Rr, y), (.34 * Rr, y - 2.), (7., y - 2.2)], 24, [(1, -.2), (0, -1)]), 30)
    add("onyx", lathe([(Rr - 2.5, y + .8), (.79 * Rr, y + .8)], 30, [(0, -1)]), 30)
    add("onyx", lathe([(Rr - .7, yi - 1.8), (.01, yi - 4.)], 24, [(0, 1)]), 30)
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
    add("Bay8E1418", np.vstack(body), 35)
    return out


FRONT = wheel(35., 28., -11.4, 13.6, 180)
REAR = wheel(37., 30., -15.3, 13.6, 0)
WHEELS = {"Roda_DE": FRONT, "Roda_TE": REAR}
