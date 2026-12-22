"""18 inch black wheel with six broad spokes, 275/70 R18. Local centimetres, outside is +y."""
import numpy as np
from soup import add, faces, pack, strip, un

RADIUS, HALF = 42.1, 13.75


def wheel(lod):
    slots = {}
    n = (60, 36, 20)[lod]
    ring = lambda r, d, a=None: (lambda a: np.stack([r * np.cos(a), np.full(len(a), float(d)), r * np.sin(a)], 1))(np.linspace(0, 2 * np.pi, n, endpoint=False) if a is None else a)

    def lathe(key, profile, core):
        inside = np.repeat(ring(*core), 2, 0)
        for (r0, d0), (r1, d1) in zip(profile, profile[1:]):
            p, q = ring(r0, d0), ring(r1, d1)
            add(slots, key, strip(p, np.roll(p, -1, 0), np.roll(q, -1, 0), q, inside))
    H = HALF
    lathe("rubber", [(24.2, -11.6), (27, -13.2), (35.4, -H), (40.6, -12.4), (RADIUS, -10.4), (RADIUS, 10.4), (40.6, 12.4), (35.4, H), (27, 13.2), (24.2, 11.6)], (32, 0))
    # No tread rings in another slot: the game takes what is not rubber for the rim, and refuses a wheel whose rim reaches the tread.
    M, K = "Bay24262A", "Bay17181B"
    lathe(M, [(22.6, 10.4), (23.2, 12.0), (24.6, 12.1), (24.6, 11.2)], (23.8, 9.6))
    lathe(M, [(22.6, 10.4), (21.8, 6.4), (21.2, -2)], (32, 3))
    lathe(K, [(24.4, -11.6), (22.4, -11.2), (21.8, 0)], (24, -5))
    lathe(K, [(21.4, -2), (0, -2)], (10, 9))
    lathe(K, [(21.8, -1.4), (0, -1.4)], (12, -9))  # dark behind the spokes, seen from outside
    lathe("Bay3A3E44", [(17.0, -.6), (7, -.6)], (12, -6))  # brake disc behind the spokes
    m = lambda T: pack(np.asarray(T, float) * [1, -1, 1], np.repeat(un(np.cross(np.asarray(T, float)[:, 1] - np.asarray(T, float)[:, 0], np.asarray(T, float)[:, 2] - np.asarray(T, float)[:, 0]))[:, None], 3, 1) * [1, -1, 1])
    # spokes: broad, with a hollow along the middle, wider at the rim
    count = 6
    R = [6.4, 9.5, 14, 18.6, 21.9] if lod < 2 else [6.4, 21.9]
    f = lambda r: np.interp(r, [6.4, 9.5, 14, 18.6, 21.9], [7.6, 8.4, 8.8, 9.0, 9.2])
    w = lambda r: np.interp(r, [6.4, 9.5, 14, 18.6, 21.9], [3.2, 3.3, 3.8, 5.0, 6.6])
    sect = [(-1, -4.4), (-1, -.9), (-.82, 0), (-.4, 0), (-.3, -1.1), (.3, -1.1), (.4, 0), (.82, 0), (1, -.9), (1, -4.4)] if lod < 2 else [(-1, -4.4), (-.85, 0), (.85, 0), (1, -4.4)]
    for i in range(count):
        a = 2 * np.pi * i / count + np.pi / 2
        c, s = np.cos(a), np.sin(a)
        P = np.array([[(r * c - w(r) * u * s, f(r) + d, r * s + w(r) * u * c) for u, d in sect] for r in R])
        for x, y in zip(P, P[1:]):
            core = np.repeat(((x[:-1] + x[1:] + y[:-1] + y[1:]) / 4)[:, None], 1, 1)[:, 0]
            mid = (x.mean(0) + y.mean(0)) / 2 - [0, 3, 0]
            add(slots, M, strip(x[:-1], x[1:], y[1:], y[:-1], np.repeat(mid[None], 2 * len(core), 0)))
    lathe(M, [(8.6, 5.0), (7.8, 8.3), (6.2, 8.9), (4.9, 8.9)], (6, 2))
    lathe(K, [(4.9, 8.9), (4.6, 10.6), (3.6, 11.2), (0, 11.3)], (1, 4))
    if not lod:  # eight wheel nuts
        for i in range(8):
            a = 2 * np.pi * (i + .5) / 8
            q = np.linspace(0, 2 * np.pi, 7)
            C = np.array([6.35 * np.cos(a), 0, 6.35 * np.sin(a)])
            lo, hi = (C + np.stack([.62 * np.cos(q), np.full(7, d), .62 * np.sin(q)], 1) for d in (8.6, 9.8))
            add(slots, "Bay6A6E74", strip(lo[:-1], lo[1:], hi[1:], hi[:-1], np.repeat((C + [0, 9, 0])[None], 12, 0)))
            add(slots, "Bay6A6E74", faces(np.stack([np.repeat(hi[:1], 4, 0), hi[1:5], hi[2:6]], 1), np.repeat((C + [0, 9, 0])[None], 4, 0)))
    return slots
