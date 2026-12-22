"""Round wheel of the hatchback: five pairs of bright blades over a dark dish, separate rubber. Local centimetres, outside is +y."""
import numpy as np
from soup import add, faces, strip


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
    lathe("rubber", [(24.1, -10.4), (26, -11.5), (29.4, -11.75), (31.2, -10.6), (32, -8.4), (32, 8.4), (31.2, 10.6), (29.4, 11.75), (26, 11.5), (24.1, 10.4)], (27.5, 0))
    lathe("rim", [(22.9, 9.6), (23.2, 11.0), (24.3, 11.1), (24.3, 10.2)], (23.8, 9.2))
    lathe("Bay1A1D22", [(22.9, 9.6), (22.4, 2), (22.2, -3)], (30, 0))
    lathe("Bay1A1D22", [(24.2, -10.4), (22.6, -10.2), (22.2, -4)], (23.6, -8))
    lathe("Bay1A1D22", [(22.2, -4), (0, -4)], (10, 0))
    lathe("Bay15181C", [(22.3, -3), (0, -3)], (10, -8))
    lathe("Bay7C828A", [(16.4, -1), (16.4, .4), (7.4, .4)], (12, -.6))  # brake disc
    lathe("Bay1A1D22", [(7.6, -1), (7.6, 6.4), (5.2, 8.2), (0, 8.2)], (1, 0))
    lathe("Bay9EAAB6", [(3.1, 8.1), (3.1, 8.7), (0, 8.7)], (1, 5))
    # each blade: a bright face on a dark body, wide at the rim
    for k in range(5):
        for s in (-1, 1):
            base = 2 * np.pi * k / 5 + np.pi / 2
            stations = [(5.6, .16, 1.25, 7.9), (11, .20, 1.45, 8.5), (17, .262, 1.95, 9.4), (23.1, .335, 2.7, 10.5)]
            if lod:
                stations = stations[::3]
            top, low = [], []
            for r, t, w, d in stations:
                c = np.array([np.cos(base + s * t), 0, np.sin(base + s * t)]) * r
                u = np.array([-np.sin(base + s * t), 0, np.cos(base + s * t)]) * w
                skew = s * w * .35
                top.append([c - u + [0, d - .25 * (s > 0), 0], c + u + [0, d - .25 * (s < 0), 0]])
                low.append([c - u * 1.18 + [0, d - 4.6, 0], c + u * 1.18 + [0, d - 4.6, 0]])
            top, low = np.array(top), np.array(low)
            core = np.repeat(np.r_[top, low].reshape(-1, 3).mean(0)[None], 2 * (len(top) - 1), 0) - [0, 1, 0]
            mid = (top[:-1, 0] + top[1:, 1]) / 2 - [0, 2.5, 0]
            core = np.repeat(mid, 2, 0)
            add(slots, "aluminium", strip(top[:-1, 0], top[1:, 0], top[1:, 1], top[:-1, 1], core))
            for e in (0, 1):
                add(slots, "Bay1A1D22", strip(top[:-1, e], top[1:, e], low[1:, e], low[:-1, e], core))
    return slots
