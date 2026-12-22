"""Six-spoke 18-inch wheel with separate rubber. Local centimetres, outside is +y."""
import numpy as np
from soup import add, strip

R = 32.65


def wheel(lod):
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
    lathe("rubber", [(23.6, -10.6), (25.6, -11.9), (29.6, -12.25), (31.7, -11.3), (R, -9), (R, 9), (31.7, 11.3), (29.6, 12.25), (25.6, 11.9), (23.6, 10.6)], (27.5, 0))
    lathe("rim", [(21.6, 8.6), (22.3, 10.9), (23.9, 11.3), (23.9, 10.4)], (23.2, 9.2))
    lathe("Bay292D35", [(21.6, 8.6), (21.3, 2), (21.1, -3)], (30, 0))
    lathe("Bay292D35", [(23.8, -10.6), (21.8, -10.4), (21.1, -4)], (23, -8))
    lathe("Bay1A1D22", [(21.2, -4), (0, -4)], (10, 0))
    lathe("Bay15181C", [(21.2, -3), (0, -3)], (10, -8))
    lathe("Bay7C828A", [(16.2, -1), (16.2, .6), (7.4, .6)], (12, -.6))  # brake disc
    lathe("rim", [(7.0, 0), (6.6, 6.0), (5.4, 6.8), (3.4, 6.4), (3.4, 7.4), (2.8, 7.9), (0, 7.9)], (1, 0))
    if not lod:
        for k in range(5):
            t = 2 * np.pi * (k + .5) / 5
            c = np.array([4.5 * np.cos(t), 0, 4.5 * np.sin(t)])
            q = np.array([[.62 * np.cos(u), 0, .62 * np.sin(u)] for u in np.linspace(0, 2 * np.pi, 7)[:-1]]) + c
            p0, p1 = q + [0, 6, 0], q + [0, 7.5, 0]
            core = np.repeat((c + [0, 6.5, 0])[None], 12, 0)
            add(slots, "Bay1A1D22", strip(p0, np.roll(p0, -1, 0), np.roll(p1, -1, 0), p1, core))
            top = np.repeat((c + [0, 7.5, 0])[None], 6, 0)
            add(slots, "Bay1A1D22", strip(p1, np.roll(p1, -1, 0), top, top, core))
    # each spoke: a broad raised face with bevelled sides, a little wider at hub and rim
    for k in range(6):
        t = 2 * np.pi * k / 6 + np.pi / 2
        c, u = np.array([np.cos(t), 0, np.sin(t)]), np.array([-np.sin(t), 0, np.cos(t)])
        stations = [(5.0, 3.0, 6.3), (9, 2.45, 7.0), (14, 2.25, 8.0), (18.4, 2.5, 9.1), (22.2, 3.5, 10.5)]
        if lod:
            stations = stations[::2]
        S = np.array([[c * r + u * w * f + [0, d - e, 0] for f, e in ((-1.25, 4.4), (-1, .9), (-.62, 0), (.62, 0), (1, .9), (1.25, 4.4))] for r, w, d in stations])
        if lod == 2:
            S = S[:, [0, 2, 3, 5]]
        core = np.repeat((S[:-1].mean(1) + S[1:].mean(1)) / 2 - [0, .8, 0], 2, 0)
        for i in range(S.shape[1] - 1):
            add(slots, "rim", strip(S[:-1, i], S[1:, i], S[1:, i + 1], S[:-1, i + 1], core))
    return slots
