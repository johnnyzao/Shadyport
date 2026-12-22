"""Round 16-inch wheel of the Kouki: five pairs of bright spokes, separate rubber 205/55. Local centimetres, outside is +y."""
import numpy as np
from soup import add, strip

R = 31.6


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
    lathe("rubber", [(21.2, -8.9), (23.2, -10.0), (27.6, -10.25), (30.4, -9.4), (R, -7.6), (R, 7.6), (30.4, 9.4), (27.6, 10.25), (23.2, 10.0), (21.2, 8.9)], (25, 0))
    lathe("rim", [(19.6, 7.6), (20.0, 9.5), (21.4, 9.7), (21.4, 8.8)], (20.8, 7.8))
    lathe("Bay292D35", [(19.6, 7.6), (19.2, 2), (19.0, -3)], (30, 0))
    lathe("Bay292D35", [(21.3, -8.9), (19.6, -8.7), (19.0, -4)], (20.6, -7))
    lathe("Bay1A1D22", [(19.1, -4), (0, -4)], (10, 0))
    lathe("Bay15181C", [(19.1, -3), (0, -3)], (10, -8))
    lathe("Bay7C828A", [(14.4, -1), (14.4, .4), (6.6, .4)], (10, -.6))  # brake disc
    lathe("aluminium", [(7.4, 2), (7.2, 5.2), (6.2, 6.4), (3.4, 6.6), (3.2, 7.2), (0, 7.3)], (1, 0))
    if not lod:
        for k in range(5):  # wheel nuts
            t = 2 * np.pi * (k + .5) / 5 + np.pi / 2
            c = np.array([5.0 * np.cos(t), 0, 5.0 * np.sin(t)])
            q = np.array([[.75 * np.cos(u), 0, .75 * np.sin(u)] for u in np.linspace(0, 2 * np.pi, 7)[:-1]]) + c
            p0, p1 = q + [0, 5.6, 0], q + [0, 6.9, 0]
            add(slots, "Bay1A1D22", strip(p0, np.roll(p0, -1, 0), np.roll(p1, -1, 0), p1, np.repeat((c + [0, 6.2, 0])[None], 12, 0)))
            top = np.repeat((c + [0, 6.9, 0])[None], 6, 0)
            add(slots, "Bay1A1D22", strip(p1, np.roll(p1, -1, 0), top, top, np.repeat((c + [0, 6, 0])[None], 12, 0)))
    # each pair: two almost parallel spokes that spread a little towards the rim, a rounded bright face on darker flanks
    for k in range(5):
        t = 2 * np.pi * k / 5 + np.pi / 2
        c, u = np.array([np.cos(t), 0, np.sin(t)]), np.array([-np.sin(t), 0, np.cos(t)])
        for s in (-1, 1):
            stations = [(4.6, 1.7, 1.75, 6.0), (8.5, 2.25, 1.35, 6.7), (13.5, 2.75, 1.3, 7.6), (17.6, 3.3, 1.55, 8.5), (20.0, 3.7, 2.1, 9.2)]
            if lod:
                stations = stations[::2]
            S = np.array([[c * r + u * (s * off + w * f) + [0, d - e, 0] for f, e in ((-1.15, 4.2), (-1, .55), (-.5, 0), (.5, 0), (1, .55), (1.15, 4.2))] for r, off, w, d in stations])
            if lod == 2:
                S = S[:, [0, 1, 4, 5]]
            core = np.repeat((S[:-1].mean(1) + S[1:].mean(1)) / 2 - [0, .8, 0], 2, 0)
            last = S.shape[1] - 2
            for i in range(last + 1):
                add(slots, "Bay7C828A" if i in (0, last) else "aluminium", strip(S[:-1, i], S[1:, i], S[1:, i + 1], S[:-1, i + 1], core))
    return slots
