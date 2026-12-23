"""The pickup's wheels drawn again with clean faces: six broad spokes with a hollow, eight nuts, a cap, and a disc with its caliper behind.

Same diameter, width and design as the wheels of the full car. Made for the left side: outwards is -y, forwards +x.
"""
import numpy as np

from light import crease, normals

RADIUS, HALF, RIM = 42.1, 13.75, 24.6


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
    """Turn faces so that they look the way a function gives for the middle of each."""
    p = p[np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 1e-6]
    turn = (normals(p) * away(p.mean(1))).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    return p


def ring(r, out, sides, start=0.):
    a = 2 * np.pi * np.arange(sides) / sides + start
    return np.stack([r * np.cos(a), np.full(sides, -float(out)), r * np.sin(a)], 1)


def lathe(profile, sides, way, start=-np.pi / 2):
    """Turned skin. profile: (radius, how far out). way: the side each band looks to, as (radial, outwards)."""
    out = []
    for a, b, (w, z) in zip(profile, profile[1:], way):
        p = quads([ring(*a, sides, start), ring(*b, sides, start)])
        out.append(aim(p, lambda c: np.c_[c[:, 0] * w, np.full(len(c), -z * 30.), c[:, 2] * w]))
    return np.vstack(out)


def turned(p, angle):
    c, s = np.cos(angle), np.sin(angle)
    return np.stack([p[..., 0] * c - p[..., 2] * s, p[..., 1], p[..., 0] * s + p[..., 2] * c], -1)


def wheel(caliper):
    """caliper: its angle in degrees, 0 is forwards."""
    out = []
    add = lambda slot, p, angle=40: out.append((slot, p, crease(p, angle)))
    H, R = HALF, RADIUS
    tyre = [(24.2, 11.6), (27, 13.2), (35.4, H), (40.6, 12.4), (R, 10.4), (R, -10.4), (39, -H), (24.2, -11.6)]  # plain on the side of the car, where nobody looks
    add("rubber", lathe(tyre, 36, [(.2, 1), (.2, 1), (.6, 1), (1, .8), (1, 0), (1, -.8), (.2, -1)]), 50)
    M, K = "Bay24262A", "Bay17181B"
    add(M, lathe([(RIM, 11.75), (23.2, 12.), (22.6, 10.4), (21.6, -2.2)], 30, [(0, 1), (-.6, 1), (-1, .2)]), 35)
    add(K, lathe([(24.4, -11.6), (21.8, -1.8), (.01, -1.8)], 16, [(-1, -.3), (0, -1)]), 35)
    add(K, lathe([(21.8, -1.6), (.01, -1.6)], 24, [(0, 1)]), 30)  # dark and closed behind the spokes
    add("disc", lathe([(17.6, -.4), (8., -.4)], 30, [(0, 1)]), 30)
    # spokes: broad, with a hollow along the middle, wider at the rim
    r = np.array([6.4, 10.5, 15.5, 21.9])
    f, w = np.interp(r, [6.4, 9.5, 14, 18.6, 21.9], [7.6, 8.4, 8.8, 9., 9.2]), np.interp(r, [6.4, 9.5, 14, 18.6, 21.9], [3.2, 3.3, 3.8, 5., 6.6])
    section = [(-1, -4.4), (-1, -.9), (-.82, 0), (-.4, 0), (-.3, -1.1), (.3, -1.1), (.4, 0), (.82, 0), (1, -.9), (1, -4.4)]
    one = quads([[(a, -(b + d), c * u) for u, d in section] for a, b, c in zip(r, f, w)], False)
    if normals(one)[:, 1].mean() > 0:  # the hollow looks into itself: the whole bar turns at once, never face by face
        one = one[:, [0, 2, 1]]
    add(M, np.vstack([turned(one, np.pi / 2 + np.pi / 3 * k) for k in range(6)]), 28)
    add(M, lathe([(8.6, 5.), (7.8, 8.3), (6.2, 8.9), (4.9, 8.9)], 24, [(1, .4), (.4, 1), (0, 1)], np.pi / 2), 35)
    add(K, lathe([(4.9, 8.9), (4.6, 10.6), (3.6, 11.2), (.01, 11.3)], 18, [(1, .2), (.5, 1), (0, 1)], np.pi / 2), 35)
    for i in range(8):
        a = 2 * np.pi * (i + .5) / 8
        at = np.array([6.35 * np.cos(a), 0, 6.35 * np.sin(a)])
        lo, hi = ring(.66, 8.8, 6) + at, ring(.58, 9.9, 6) + at
        side = aim(quads([lo, hi]), lambda c: (c - at) * [1, 0, 1])
        top = aim(np.stack([np.stack([hi[0], hi[k], hi[k + 1]]) for k in range(1, 5)]), lambda c: np.tile([0, -1., 0], (len(c), 1)))
        add("Bay6A6E74", np.vstack([side, top]), 35)
    # caliper: a dark block over the edge of the disc
    t = np.radians(caliper + np.linspace(-26, 26, 6))
    shape = [(18.8, -1.6), (18.8, 1.8), (17.6, 2.9), (12.6, 2.9), (11.6, 1.9), (11.6, -.4)]
    rows = [[(a * np.cos(q), -h, a * np.sin(q)) for a, h in shape] for q in t]
    core = lambda c: c / np.hypot(c[:, 0], c[:, 2])[:, None] * [15.2, 0, 15.2]
    body = [aim(quads(rows, False), lambda c: c - core(c))]
    for row, q, way in ((rows[0], t[0], -1), (rows[-1], t[-1], 1)):
        body.append(aim(np.stack([np.stack([row[0], row[i], row[i + 1]]) for i in range(1, 5)]), lambda c: np.tile([-np.sin(q) * way, 0, np.cos(q) * way], (len(c), 1))))
    add("Bay3A3E44", np.vstack(body), 35)
    return out


WHEELS = {"Roda_DE": wheel(155), "Roda_TE": wheel(25)}
