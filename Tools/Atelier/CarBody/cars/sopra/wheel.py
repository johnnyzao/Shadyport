"""Round 18-inch wheel of the Sopra: ten single spokes in satin gunmetal, separate rubber. Local centimetres, outside is +y."""
import numpy as np
from soup import add, strip

R = 31.8
FACE, EDGE = "Bay66696D", "Bay3C3F43"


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
    lathe("rubber", [(23.8, -9.8), (25.4, -10.7), (28.6, -10.9), (30.8, -10.1), (R, -8.4), (R, 8.4), (30.8, 10.1), (28.6, 10.9), (25.4, 10.7), (23.8, 9.8)], (27, 0))
    lathe(FACE, [(22.2, 8.0), (22.6, 10.0), (24.0, 10.3), (24.0, 9.6)], (23.3, 8.2))
    lathe("Bay292D35", [(22.2, 8.0), (21.8, 2), (21.6, -3)], (33, 0))
    lathe("Bay292D35", [(23.9, -9.8), (22.2, -9.6), (21.6, -4)], (23.2, -8))
    lathe("Bay1A1D22", [(21.7, -4), (0, -4)], (10, 0))
    lathe("Bay15181C", [(21.7, -3), (0, -3)], (10, -8))
    lathe("Bay7C828A", [(16.4, -1), (16.4, .4), (7.6, .4)], (11, -.6))  # brake disc
    lathe(FACE, [(7.0, 2), (6.9, 5.0), (6.0, 6.2), (3.5, 6.4), (3.3, 7.0), (0, 7.1)], (1, 0))
    if not lod:
        for k in range(5):  # wheel nuts
            t = 2 * np.pi * (k + .5) / 5 + np.pi / 2
            c = np.array([5.0 * np.cos(t), 0, 5.0 * np.sin(t)])
            q = np.array([[.75 * np.cos(u), 0, .75 * np.sin(u)] for u in np.linspace(0, 2 * np.pi, 7)[:-1]]) + c
            p0, p1 = q + [0, 5.4, 0], q + [0, 6.7, 0]
            add(slots, "Bay1A1D22", strip(p0, np.roll(p0, -1, 0), np.roll(p1, -1, 0), p1, np.repeat((c + [0, 6.0, 0])[None], 12, 0)))
            top = np.repeat((c + [0, 6.7, 0])[None], 6, 0)
            add(slots, "Bay1A1D22", strip(p1, np.roll(p1, -1, 0), top, top, np.repeat((c + [0, 5.8, 0])[None], 12, 0)))
    # ten evenly spaced spokes: they start wide at the hub, narrow, and widen again into the rim
    for k in range(10):
        t = 2 * np.pi * k / 10 + np.pi / 2
        c, u = np.array([np.cos(t), 0, np.sin(t)]), np.array([-np.sin(t), 0, np.cos(t)])
        stations = [(5.4, 1.75, 5.7), (9.2, 1.3, 6.9), (14.6, 1.2, 8.0), (19.6, 1.45, 8.9), (22.6, 2.2, 9.5)]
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
