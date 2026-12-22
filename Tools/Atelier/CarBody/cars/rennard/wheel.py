"""Round wheels of the Rennard: ten thin spokes in satin black with one central nut, 20 inch in front and 21 inch behind. Local centimetres, outside is +y."""
import numpy as np
from soup import add, strip

FACE, EDGE = "Bay3A3E44", "Bay1F2226"


def wheel(lod, R, half, bead):
    """R: tyre radius, half: half its width, bead: radius of the rim edge."""
    slots = {}
    n = (48, 32, 20)[lod]
    a = np.linspace(0, 2 * np.pi, n, endpoint=False)
    ring = lambda r, d: np.stack([r * np.cos(a), np.full(n, float(d)), r * np.sin(a)], 1)

    def lathe(key, profile, core):
        """core is a point (radius, depth) inside the solid, or on the far side of a single skin."""
        inside = np.repeat(ring(*core), 2, 0)
        for (r0, d0), (r1, d1) in zip(profile, profile[1:]):
            p, q = ring(r0, d0), ring(r1, d1)
            add(slots, key, strip(p, np.roll(p, -1, 0), np.roll(q, -1, 0), q, inside))
    h, b = half, bead
    wall = R - b
    tyre = [(b - .2, h - 1.3), (b + .22 * wall, h - .3), (b + .55 * wall, h), (R - 1.2, h - .9), (R, h - 2.6)]
    lathe("rubber", [(r, -d) for r, d in tyre] + tyre[::-1], (b + wall / 2, 0))
    lathe(FACE, [(b - 1.7, h - 3.4), (b - 1.3, h - 1.2), (b, h - .9), (b, h - 1.6)], (b - .8, h - 3.2))
    lathe("Bay292D35", [(b - 1.7, h - 3.4), (b - 2.1, 2), (b - 2.3, -3)], (R, 0))
    lathe("Bay292D35", [(b, -h + 1.4), (b - 1.7, -h + 1.6), (b - 2.3, -4)], (b - .7, -h + 3))
    lathe("Bay1A1D22", [(b - 2.2, -4), (0, -4)], (10, 0))
    lathe("Bay15181C", [(b - 2.2, -3), (0, -3)], (10, -8))
    lathe("Bay7C828A", [(b - 5.2, -1), (b - 5.2, .4), (9.2, .4)], (13, -.6))  # brake disc
    face = h - 3.4  # depth of the hub face
    lathe(FACE, [(7.4, face - 4), (7.2, face - 1.2), (6.2, face)], (1, face - 5))
    lathe("Bay7C828A", [(5.0, face - .4), (4.8, face + .9), (3.4, face + 1.3), (2.9, face + .6), (0, face + .5)], (1, face - 3))  # central nut
    lathe(EDGE, [(6.2, face), (5.0, face - .4)], (3, face - 3))
    # ten spokes: they start narrow at the hub, fall towards the middle and widen into the rim
    for k in range(10):
        t = 2 * np.pi * k / 10 + np.pi / 2
        c, u = np.array([np.cos(t), 0, np.sin(t)]), np.array([-np.sin(t), 0, np.cos(t)])
        span = b - 1.4 - 5.6
        stations = [(5.6 + span * f, w, d) for f, w, d in ((0, 1.35, face - .2), (.25, 1.0, face + .1), (.55, .95, face + .7), (.84, 1.2, h - 2.2), (1, 2.0, h - 1.6))]
        if lod:
            stations = stations[::2]
        S = np.array([[c * r + u * (w * f) + [0, d - e, 0] for f, e in ((-1.15, 4.0), (-1, .55), (-.5, 0), (.5, 0), (1, .55), (1.15, 4.0))] for r, w, d in stations])
        if lod == 2:
            S = S[:, [0, 1, 4, 5]]
        core = np.repeat((S[:-1].mean(1) + S[1:].mean(1)) / 2 - [0, .8, 0], 2, 0)
        last = S.shape[1] - 2
        for i in range(last + 1):
            add(slots, EDGE if i in (0, last) else FACE, strip(S[:-1, i], S[1:, i], S[1:, i + 1], S[:-1, i + 1], core))
    return slots
