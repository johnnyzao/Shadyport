"""16 inch steel wheel of the van with a black cap, 215/65 R16. Local centimetres, outside is +y."""
import numpy as np
from soup import add, faces, strip

RADIUS, HALF = 34.3, 10.75


def wheel(lod):
    slots = {}
    n = (48, 32, 20)[lod]

    def ring(r, d, a=None):
        a = np.linspace(0, 2 * np.pi, n, endpoint=False) if a is None else a
        return np.stack([r * np.cos(a), np.full(len(a), float(d)), r * np.sin(a)], 1)

    def lathe(key, profile, core):
        """core is a point (radius, depth) inside the solid, or on the far side of a single skin."""
        inside = np.repeat(ring(*core), 2, 0)
        for (r0, d0), (r1, d1) in zip(profile, profile[1:]):
            p, q = ring(r0, d0), ring(r1, d1)
            add(slots, key, strip(p, np.roll(p, -1, 0), np.roll(q, -1, 0), q, inside))
    lathe("rubber", [(20.4, -9.4), (23, -10.5), (29.6, -HALF), (33, -9.6), (RADIUS, -7.6), (RADIUS, 7.6), (33, 9.6), (29.6, HALF), (23, 10.5), (20.4, 9.4)], (27, 0))
    lathe("aluminium", [(19.0, 8.6), (19.6, 9.8), (20.7, 9.9), (20.7, 9.1)], (20, 8.2))
    lathe("aluminium", [(19.0, 8.6), (18.3, 5.6), (17.4, 3.2)], (30, 3))  # inside of the rim
    lathe("Bay3A3E44", [(20.6, -9.4), (18.8, -9.2), (18.4, 0)], (20, -5))  # barrel from behind
    lathe("Bay3A3E44", [(18.4, -2), (0, -2)], (10, 8))  # back of the disc
    # the pressed disc: a flat band with round holes, a raised ring, the hub
    if lod < 2:
        count, k = 14, (8, 6)[lod]
        lathe("aluminium", [(17.4, 3.2), (16.9, 3.6)], (17, -3))
        lathe("aluminium", [(12.1, 5.2), (10.4, 6.2), (8.2, 6.2), (6.4, 5.0)], (9, 0))
        face = lambda r: 3.6 + (16.9 - r) / 4.8 * 1.6
        step = 2 * np.pi / count
        t = np.linspace(0, 2 * np.pi, k, endpoint=False) + np.pi / k
        for h in range(count):
            c = h * step
            r, a = 14.5 + 1.5 * np.cos(t), c + 1.5 * np.sin(t) / 14.5
            rim = np.array([ring(x, face(x), np.array([y]))[0] for x, y in zip(r, a)])
            box = []  # the patch round one hole, its border points opposite those of the hole
            for u, v in zip(np.cos(t), np.sin(t)):
                m = max(abs(u), abs(v))
                x = 14.5 + 2.4 * u / m
                box.append(ring(x, face(x), np.array([c + step / 2 * v / m]))[0])
            box = np.array(box)
            core = np.repeat((rim + box) / 2 - [0, 2, 0], 2, 0)
            add(slots, "aluminium", strip(box, np.roll(box, -1, 0), np.roll(rim, -1, 0), rim, core))
            corner = np.array([ring(14.5 + 2.4 * i, face(14.5 + 2.4 * i), np.array([c + step / 2 * j]))[0] for i, j in ((1, 1), (-1, 1), (-1, -1), (1, -1))])
            for q in corner:
                near = np.argsort(np.linalg.norm(box - q, axis=1))[:2]
                p = np.array([q, box[near[0]], box[near[1]]])
                add(slots, "aluminium", faces(p[None], p.mean(0)[None] - [0, 2, 0]))
        lathe("Bay15181C", [(17.5, 3.3), (17.4, .4)], (30, 2))
        lathe("Bay15181C", [(17.4, .4), (5, .4)], (12, -5))  # dark behind the holes
    else:
        lathe("aluminium", [(17.4, 3.2), (12.1, 5.2), (8.2, 6.2), (6.4, 5.0)], (12, 0))
    lathe("Bay1A1D22", [(6.6, 4.4), (6.2, 7.2), (4.8, 8.2), (0, 8.4)], (1, 0))
    return slots
