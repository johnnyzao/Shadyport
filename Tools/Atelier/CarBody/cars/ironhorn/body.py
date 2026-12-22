"""What the sheets cannot hold: the back of the cab, the open bed with its liner, the step bumper and the underbody.
Everything is in game centimetres; halves are built for y below 0 (left) and mirrored with flip()."""
import numpy as np
from soup import add, edges, faces, flip, pack, strip, un
from detail import depth
import car

LINER, RIB, RAIL, DARK, UNDER, LINING = "Bay1D1F23", "Bay292C31", "Bay17191C", "Bay15181C", "Bay131920", "Bay242932"
FLOOR, TOP_IN, WALL = 94.0, -91.0, 80.0  # bed floor, inner face of its front wall, inner face of its sides
END = -282.8  # where the floor ends in front of the tailgate


def surf(P, out, first=None, last=None):
    """Smooth skin over a grid of points (rings, points, 3). out is the rough outward direction, constant or per point."""
    P = np.asarray(P, float)
    du, dv = np.gradient(P, axis=0), np.gradient(P, axis=1)
    N = np.cross(du, dv)
    out = np.broadcast_to(np.asarray(out, float), P.shape)
    flat = np.linalg.norm(N, axis=2) < 1e-6
    N[flat] = out[flat]
    N = un(N * np.where((N * out).sum(2) < 0, -1, 1)[:, :, None])
    if first is not None:
        N[0] = first
    if last is not None:
        N[-1] = last
    q = lambda a: np.stack([a[:-1, :-1], a[1:, :-1], a[1:, 1:], a[:-1, 1:]], 2)
    p, n = q(P), q(N)
    T = np.concatenate([p[:, :, [0, 1, 2]].reshape(-1, 3, 3), p[:, :, [0, 2, 3]].reshape(-1, 3, 3)])
    M = np.concatenate([n[:, :, [0, 1, 2]].reshape(-1, 3, 3), n[:, :, [0, 2, 3]].reshape(-1, 3, 3)])
    m = [1, -1, 1]
    return pack(T * m, M * m)


def both(slots, key, t):
    add(slots, key, t)
    add(slots, key, flip(t))


def turned(t, slots=None):
    r = t[:, ::-1].copy()
    r[:, :, 3:6] *= -1
    return r


def two(t):
    return np.vstack([t, turned(t)])


class Border:
    """Open edges of the skin on the left side, as chains, with the normal of the skin at each point."""

    def __init__(self, shell):
        e = edges(shell)
        self.e = e[(e[:, :, 1] < 1e-3).all(1)]
        v = shell[:, :, :6].reshape(-1, 6)
        v = v[v[:, 1] < 1e-3]
        u, i = np.unique(v[:, :3].round(3), axis=0, return_inverse=True)
        n = np.zeros((len(u), 3))
        np.add.at(n, i.ravel(), v[:, 3:])
        self.n = {tuple(a): b for a, b in zip(u, un(n))}

    def walk(self, start, toward, stop):
        """Chain from the point nearest to start, first step toward a direction, until stop(point)."""
        key = lambda p: tuple(np.round(p, 3))
        at = {}
        for a, b in self.e:
            at.setdefault(key(a), []).append(b)
            at.setdefault(key(b), []).append(a)
        pts = self.e.reshape(-1, 3)
        p = pts[np.argmin(np.linalg.norm(pts - start, axis=1))]
        out, seen = [p], {key(p)}
        d = np.asarray(toward, float)
        while not stop(p) and len(out) < 2000:
            go = [q for q in at[key(p)] if key(q) not in seen]
            if not go:
                break
            q = max(go, key=lambda w: (un(w - p) * un(d)).sum())
            d = q - p
            seen.add(key(q))
            out.append(q)
            p = q
        return np.array(out)

    def normal(self, chain):
        return np.array([self.n.get(tuple(np.round(p, 3)), (0, 0, 0)) for p in chain])


def back(y, z):
    """The back of the cab."""
    x = np.interp(z, [34, 70, 110, 138, 150, 160, 170, 180, 186, 192, 198], [-78.4, -81, -82.8, -83.4, -84.2, -83.4, -82.0, -80.1, -78.8, -77.4, -76])
    return x + 1.3 * (np.abs(y) / 80) ** 4


FRAME = np.array([(0, 187.6), (30, 187.4), (56, 186.9), (62.5, 186.4), (65.6, 184.6), (67.4, 181), (70.6, 172), (73.6, 162), (75.4, 154), (75.2, 151), (73.0, 149.6), (40, 149.4), (0, 149.4)])


def ray(q, line, c=(0, 168.)):
    """Where the ray from the middle of the window through q meets the frame."""
    d = q - c
    best = None
    for a, b in zip(line, line[1:]):
        m = np.array([d, a - b]).T
        if abs(np.linalg.det(m)) < 1e-9:
            continue
        t, u = np.linalg.solve(m, a - c)
        if t > 0 and -1e-6 <= u <= 1 + 1e-6:
            best = t if best is None else min(best, t)
    return c + d * best


def cab_back(main, border, lod):
    """Rounded edge from the open border of the cab to a nearly flat wall with the rear window."""
    a = border.walk((-74, 0, 196), (0, -1, 0), lambda p: p[2] < 38)
    n = border.normal(a)
    k = int(np.argmin(np.hypot(a[:, 0] + 80.2, a[:, 2] - 144.5)))
    up, nu = a[:k + 1], n[:k + 1]
    steps = ([0, .12, .28, .48, .72, 1], [0, .25, .6, 1], [0, .5, 1])[lod]
    d0 = a[k, 0] - back(a[k, 1], a[k, 2])
    y = a[k, 1] + max(2.2 * abs(d0), .5) * np.array(steps[1:])  # the lower edge bends round the corner like the wall below it
    dx = d0 * (1 - np.array(steps[1:])) ** 2
    more = np.linspace(y[-1], 0, (8, 5, 4)[lod])[1:]
    y, dx = np.r_[y, more], np.r_[dx, 0 * more]
    low = np.c_[back(y, a[k, 2]) + dx, y, np.full(len(y), a[k, 2])]
    A, N = np.vstack([up, low]), np.vstack([nu, np.tile([-1., 0, 0], (len(low), 1))])
    N[-1] = N[0] * 0 + [-1, 0, 0]
    yz = np.c_[-A[:, 1], A[:, 2]]
    I = np.array([ray(q, FRAME) for q in yz])
    D = np.linalg.norm(I - yz, axis=1)
    delta = A[:, 0] - back(yz[:, 0], yz[:, 1])
    S = np.minimum(2.2 * abs(delta) + .01, .92 * D)
    rings = []
    for t in steps:
        s = t * S
        q = yz + (I - yz) * (s / D)[:, None]
        rings.append(np.c_[back(q[:, 0], q[:, 1]) + delta * (1 - t) ** 2, -q[:, 0], q[:, 1]])
    rings.append(np.c_[back(I[:, 0], I[:, 1]), -I[:, 0], I[:, 1]])
    skin = surf(rings, (-1, 0, 0), first=np.where(np.linalg.norm(N, axis=1, keepdims=True) > .5, N, [-1., 0, 0]))
    both(main, "paint", skin)
    # black frame, a little under the skin, then the pane
    c = np.array([0, 168.])
    inner = I + (c - I) * (3.6 / np.linalg.norm(I - c, axis=1))[:, None]
    inner[[0, -1], 0] = 0
    f = lambda q, d: np.c_[back(q[:, 0], q[:, 1]) + d, -q[:, 0], q[:, 1]]
    both(main, "Bay1A1C1F", surf([f(I, 0), f(I, .7)], (-1, 0, 0)))
    both(main, "Bay1A1C1F", surf([f(I, .7), f(inner, .7)], (-1, 0, 0)))
    pane = strip(f(inner, .7)[:-1], f(inner, .7)[1:], f(inner * [0, 1], .7)[1:], f(inner * [0, 1], .7)[:-1], np.repeat([[0., -20, 168]], 2 * len(inner) - 2, 0))
    pane = pane[np.linalg.norm(np.cross(pane[:, 1, :3] - pane[:, 0, :3], pane[:, 2, :3] - pane[:, 0, :3]), axis=1) > 1e-3]
    v = pane[:, :, :3]  # one smooth sheet: the normal of the wall, not of each thin triangle
    slope = (back(v[:, :, 1], v[:, :, 2] + 1.5) - back(v[:, :, 1], v[:, :, 2] - 1.5)) / 3
    pane[:, :, 3:6] = un(np.stack([-np.ones_like(slope), np.zeros_like(slope), slope], 2))
    both(main, "window", two(pane))
    z = np.array([149.6, 155, 160, 165, 170, 175, 180, 187])[::1 if not lod else 7]
    for y0 in (-19, 19):  # frame of the sliding middle pane
        both_ = [np.c_[back(y0, z) + .35, np.full(len(z), y0 + d), z] for d in (-1.1, 1.1)]
        add(main, "Bay1A1C1F", two(surf(both_, (-1, 0, 0))))
    # lining towards the cabin
    ins = [r + [3.0, 0, 0] for r in rings[1:]] + [f(inner, 3.4), f(inner, .8)]
    both(main, LINING, surf(ins, (1, 0, 0)))
    # below the belt line the wall stands in the gap in front of the bed
    b, nb = a[k:], n[k:]
    d = b[:, 0] - back(b[:, 1], b[:, 2])
    w = np.maximum(2.2 * abs(d), .5)
    rows = [np.c_[back(b[:, 1], b[:, 2]) + d * (1 - t) ** 2, b[:, 1] + w * t, b[:, 2]] for t in steps]
    j = int(np.argmin(abs(b[:, 2] - 46)))  # the sill below is black
    for key, part in (("paint", slice(0, j + 1)), ("Bay1A1C1F", slice(j, None))):
        both(main, key, surf([q[part] for q in rows], (-1, 0, 0), first=nb[part]))
    q = rows[-1] * [1, 0, 1]
    q[:, 0] = back(0, q[:, 2])
    both(main, UNDER, surf([rows[-1], q], (-1, 0, 0)))
    both(main, LINING, surf([rows[-1] + [3, 0, 0], q + [3, 0, 0]], (1, 0, 0)))


def bed(main, border, lod):
    r = border.walk((-86.2, -92, 139.9), (-1, 0, 0), lambda p: p[0] < -283.9)
    n = border.normal(r)
    if lod:  # the rail keeps every point of the skin on its outer edge
        pass
    up = lambda inward, rise: np.c_[r[:, 0], r[:, 1] + inward, r[:, 2] + rise]
    level = r[:, 2] + 3.4
    fixed = lambda y, z: np.c_[r[:, 0], np.full(len(r), -y), z]
    rings = [r, up(.25, 1.0), up(1.3, 2.6), up(3.6, 3.3), fixed(WALL + .6, level), fixed(WALL, level - .7), fixed(WALL - .3, level - 5)]
    way = [(0, -1, .6)] * 2 + [(0, -.6, 1)] + [(0, 0, 1)] * 2 + [(0, 1, .3), (0, 1, 0)]
    if lod == 2:
        rings, way = [rings[i] for i in (0, 2, 4, 6)], [way[i] for i in (0, 2, 4, 6)]
    both(main, RAIL, surf(rings, np.array([[w] * len(r) for w in way])))
    end = lambda i: np.array([q[i] for q in rings])
    # inner side, front wall and the end of each rail
    low = np.array([rings[-1][0], rings[-1][-1]])
    x = [TOP_IN, -284.0]
    both(main, LINER, surf([[(x[0], -WALL, 143), (x[1], -WALL, 143)], [(x[0], -WALL, FLOOR - 1), (x[1], -WALL, FLOOR - 1)]], (0, 1, 0)))
    z = r[0, 2] + 3.4
    front = [(-86.2, z - .5), (-86.9, z), (TOP_IN + .6, z), (TOP_IN, z - .7), (TOP_IN, FLOOR - 1)]
    g = lambda y: np.array([(a, -y, b) for a, b in front])
    both(main, RAIL, surf([g(WALL + .4)[:4], g(0)[:4]], (0.2, 0, 1)))
    both(main, LINER, surf([g(WALL + .4)[3:], g(0)[3:]], (-1, 0, 0)))
    f = border.walk((-86.2, -92, 139.9), (0, 0, -1), lambda p: p[2] < 50.8)
    face = np.vstack([end(0)[::-1], f[1:]])
    both(main, UNDER, surf([face, face * [1, 0, 1]], (1, 0, 0)))
    # rear end of the rail, down to the corner of the body
    t = border.walk((-284, -86.6, 141), (0, 1, 0), lambda p: p[1] > -81.7)
    e = end(-1)[:-1]
    s = np.array([[np.interp(p[1], t[:, 1], t[:, 0]) - .05, p[1], np.interp(p[1], t[:, 1], t[:, 2])] for p in e])
    both(main, RAIL, surf([e, s], (-1, 0, 0)))
    # floor with raised ribs along the bed
    y = [0]
    for i in range(8):
        c = 5.1 + 10.2 * i
        y += [c - 2.9, c - 2.3, c + 2.3, c + 2.9]
    y = np.array([v for v in y[1:] if v < WALL])
    h = np.array([(0, 1.1, 1.1, 0)[i % 4] for i in range(len(y))])
    y, h = np.r_[0, y, WALL], np.r_[0, h, 0]
    if lod == 2:
        y, h = np.array([0, WALL]), np.zeros(2)
    a, b = (np.c_[np.full(len(y), v), -y, FLOOR + h] for v in (TOP_IN, END))
    both(main, LINER, strip(a[:-1], a[1:], b[1:], b[:-1], np.repeat([[-180., -40, 0]], 2 * len(y) - 2, 0)))
    both(main, "Bay3A3E44", surf([b, b * [1, 1, 0] + [0, 0, FLOOR - 2.5]], (-1, 0, 0)))  # sill plate closes the ends of the ribs
    both(main, UNDER, strip(*(np.array([p]) for p in ((TOP_IN, 0, FLOOR - 2), (TOP_IN, -84, FLOOR - 2), (END - 2, -81, FLOOR - 2), (END - 2, 0, FLOOR - 2))), np.repeat([[-180., -40, 120]], 2, 0)))
    from soup import blob
    nu, nv = ((28, 12), (18, 8), (10, 4))[lod]
    m = lambda t: flip(t)  # blob is written for y above 0 = left
    house = blob((-180, 83.4, 92.5), (53, 18.6, 23), (5.5, 4.2), nu, nv)
    house = house[(house[:, :, 1].max(1) > -84.5) & (house[:, :, 2].max(1) > 93)]
    both(main, RIB, house)
    if lod < 2:
        shelf = blob((-180, 78, 113.6), (28, 9, 3.2), (6, 4), nu, 6)
        both(main, RIB, shelf[shelf[:, :, 2].max(1) > 113])
        from extras import box
        for x0, x1 in ((-124, -97), (-279, -238)):  # pressed fields of the liner
            both(main, RIB, box((x0, WALL - .7, 101), (x1, WALL + .4, 131)))
        for x0, x1 in ((-232, -128),):
            both(main, RIB, box((x0, WALL - .7, 121), (x1, WALL + .4, 131)))
        for i in range(7):
            c = i * 11.4
            add(main, RIB, box((TOP_IN - .7, c - 3.4 if i else -3.4, 100), (TOP_IN + .4, c + 3.4, 134)))
            if i:
                add(main, RIB, box((TOP_IN - .7, -c - 3.4, 100), (TOP_IN + .4, -c + 3.4, 134)))
    if not lod:
        for x in (-100, -272):  # lashing rings
            a = np.linspace(0, np.pi, 7)
            o = np.c_[x + 2.6 * np.cos(a), np.full(7, -70.), FLOOR + 1 + 2.6 * np.sin(a)]
            both(main, "Bay9EAAB6", tube(o, .35, 5))


def tube(line, r, k=6, ends=False):
    """Round bar along a line of points."""
    line = np.asarray(line, float)
    t = un(np.gradient(line, axis=0))
    ref = np.array([0, 1., 0]) if abs(t[:, 1]).max() < .8 else np.array([0, 0, 1.])
    u = un(np.cross(t, ref))
    v = np.cross(t, u)
    a = np.linspace(0, 2 * np.pi, k + 1)
    r = np.broadcast_to(r, len(line))
    d = u[:, None] * np.cos(a)[None, :, None] + v[:, None] * np.sin(a)[None, :, None]
    P = line[:, None] + d * r[:, None, None]
    out = [surf(P, d)]
    if ends:
        for i, s in ((0, -1), (-1, 1)):
            f = np.stack([np.repeat(P[i][:1], k - 2, 0), P[i][1:k - 1], P[i][2:k]], 1)
            out.append(faces(f, np.repeat((line[i] - s * t[i])[None], len(f), 0)))
    return np.vstack(out)


def bumper(main, lod):
    """Step bumper: a bent section carried from the middle round the corner to the side of the bed."""
    plan = np.array([(0, -302.0), (15, -301.9), (28.5, -301.5), (32.5, -301.3), (45, -300.6), (60, -299.6), (72, -298.6), (80, -297.7), (86, -296.6), (91, -294.6), (95.4, -291), (98.6, -286), (100.6, -279.5), (101.6, -271), (101.9, -262.5)])
    top = np.array([68.4, 68.4, 68.8, 80.0, 80.8, 81.0, 81.2, 82.2, 84.4, 84.9, 85.0, 85.0, 85.0, 85.0, 85.0])
    keep = {0: range(15), 1: (0, 2, 3, 5, 7, 8, 10, 11, 12, 14), 2: (0, 2, 3, 7, 10, 12, 14)}[lod]
    plan, top = plan[list(keep)], top[list(keep)]
    c = np.c_[plan[:, 1], -plan[:, 0]]
    t = un(np.gradient(c, axis=0))
    n = np.c_[-t[:, 1], t[:, 0]]
    n *= np.sign((n * (np.array([-270., 0]) - c)).sum(1))[:, None]  # inwards
    P = lambda d, z: np.c_[c + n * d, np.broadcast_to(z, len(c))]
    out = np.c_[-n, np.zeros(len(n))]
    U, D = np.array([0, 0, 1.]), np.array([0, 0, -1.])
    skin = [P(9.5, top), P(1.9, top), P(.6, top - .5), P(0, top - 2), P(.1, 74 - (top < 70) * 7), P(1.0, 63.5), P(1.9, 61.6)]
    way = [np.tile(U, (len(c), 1))] * 2 + [out + U] + [out] * 3 + [out + D]
    both(main, "paint", surf(skin, np.array(way)))
    low = [P(1.9, 61.6), P(2.4, 60.8), P(3.6, 56.4), P(5, 55.4), P(14, 55.0)]
    both(main, DARK, surf(low, np.array([out] * 3 + [np.tile(D, (len(c), 1))] * 2)))
    end = np.array([r[-1] for r in skin[1:] + low[1:-1]])  # dark face that closes the end beside the bed
    both(main, DARK, surf([end, np.c_[end[:, 0], np.full(len(end), -88.), end[:, 2]]], (1, 0, 0)))
    x = c + n * 9.5
    k = plan[:, 0] <= 87
    both(main, DARK, surf([np.c_[x[k], top[k]], np.c_[x[k], np.maximum(top[k] + .2, 82.6)]], (-1, 0, 0)))  # wall behind the step
    both(main, DARK, surf([np.c_[(c + n * 14)[~k], np.full((~k).sum(), 86.)], np.c_[(c + n * 14)[~k], np.full((~k).sum(), 55.)]], out[~k]))
    both(main, DARK, surf([P(9.4, top - .4), P(40, top - .4)], U))  # nothing but black in the gap below the tailgate
    from extras import box
    k = (plan[:, 0] > 32) & (plan[:, 0] < 81)  # tread of the step
    both(main, DARK, surf([P(2.4, top)[k], P(2.8, top + .5)[k], P(9.4, top + .5)[k]], U))
    add(main, "Bay1A1C1F", box((-293.4, -29, 69), (-292, 29, 82.4)))
    add(main, "BayD8DFE4", box((-294.0, -26, 71.4), (-293.3, 26, 81.4)))  # blank plate
    add(main, DARK, box((-263.5, -97.5, 55), (-256.4, 97.5, 86)))
    add(main, DARK, box((-276, -82, 78), (-272, 82, 91)))
    add(main, DARK, box((-291, -90, 78.6), (-275, 90, 79.8)))  # under the slit between bed floor and tailgate
    for lo, hi in ((-96, -81), (81, 96)):
        add(main, DARK, box((-277, lo, 76), (-268, hi, 86.5)))  # closes the gap between bumper and bed from side to side


def underbody(main, arches, lod):
    from extras import box
    from soup import blob
    nu, nv = ((16, 8), (10, 6), (8, 4))[lod]
    F, R = arches
    inner = lambda a: a[3] - 1
    for lo, hi in (((-79, -86, 36), (F[0] - 55, 86, 37)), ((-80, -86, 36), (-78.6, 86, 51)), ((R[0] + 55, -86, 49.4), (-79, 86, 50.4)), ((F[0] - 56, -inner(F), 36), (252, inner(F), 37)), ((R[0] - 56, -inner(R), 50), (R[0] + 57, inner(R), 51.4)), ((-283, -82, 56), (R[0] - 53, 82, 57))):
        add(main, UNDER, box(lo, hi))
    for lo, hi in (((248.6, -86, 31), (250, 86, 37.4)), ((-234.5, -82, 50), (-232.6, 82, 57)), ((-126, -86, 49.6), (-123.6, 86, 52)), ((-296, -78, 56), (-282, 78, 57)), ((-290, -93, 56), (-262, -77, 57)), ((-290, 77, 56), (-262, 93, 57))):
        add(main, UNDER, box(lo, hi))  # steps between the floor plates
    for s in (-1, 1):  # frame
        lo, hi = sorted((s * 38, s * 46))
        add(main, DARK, box((-280, lo, 45), (-84, hi, 57)))
        add(main, DARK, box((-84, lo, 30.5), (150, hi, 37)))
    n = (12, 8, 6)[lod]
    for x, y in ((car.WHEEL[1], 0), (car.WHEEL[0], -24)):
        add(main, "Bay23262B", tube([(x, -74, 42.1), (x, 74, 42.1)], 4.6, n))
        add(main, "Bay23262B", blob((x, -y, 41), (17, 15, 16), (2.2, 2.2), nu, nv))
    ex = [(-206, 60, 50), (-222, 66, 46), (-240, 73, 43.4), (-254, 80, 42.6), (-262, 85, 42.4)]  # one tail pipe, on the right
    add(main, "Bay6A6E74", tube(ex if lod < 2 else ex[::2], 4.2, n))
    add(main, DARK, turned(tube(ex[-2:], 3.7, n)))
    m = np.array(ex[-2]) + [0, 0, 0]
    add(main, DARK, blob((m[0], -m[1], m[2]), (1, 3.6, 3.6), (2, 2), 8, 4))
    add(main, DARK, box((-296, -4.6, 47), (-262, 4.6, 55)))  # hitch
    add(main, "Bay0E0F12", box((-296.3, -2.8, 48.6), (-295.9, 2.8, 53.4)))
