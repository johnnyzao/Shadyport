"""Lamps of the Kouki with real depth. Called by game_car.py on the half y<0, in car space.

Headlamp and tail lamp wrap round the corner, so both are drawn on their own skin: s runs along the car's outline in centimetres, z is the height.
The flat lens is taken out along its own drawn border, so the paint around it does not move. Slots that light up:
LampRun (side lamp, with the engine on), LampHead (projector), LampTail, LampBrake and LampReverse. The amber of the indicators does not light: the game has none.
"""
import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator

from draw import inside
from light import crease


def face(p, out):
    """Flat faces that look towards out."""
    p = np.asarray(p, float).reshape(-1, 3, 3)
    n = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    turn = (n * np.broadcast_to(np.asarray(out, float), n.shape)).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    n[turn] *= -1
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    return p, np.repeat(n[:, None], 3, 1)


def border(p):
    """Outer loop of a patch of triangles, in order. The longest one, when the patch has several."""
    key, ids = np.unique(p.reshape(-1, 3).round(2), axis=0, return_inverse=True)
    e = ids.reshape(-1, 3)[:, [0, 1, 1, 2, 2, 0]].reshape(-1, 2)
    _, first, count = np.unique(np.sort(e, 1), axis=0, return_index=True, return_counts=True)
    go = {}
    for a, b in e[first[count == 1]].tolist():
        go.setdefault(a, []).append(b)
        go.setdefault(b, []).append(a)
    loops = []
    while go:
        loop = [next(iter(go))]
        while True:
            after = [x for x in go[loop[-1]] if x not in loop[-2:-1]]
            after = [x for x in after if x not in loop] or after
            if not after or after[0] in loop:
                break
            loop.append(after[0])
        for x in loop:
            go.pop(x)
        for x in go:
            go[x] = [y for y in go[x] if y in go]
        go = {k: v for k, v in go.items() if v}
        loops.append(key[loop])
    return max(loops, key=lambda q: np.linalg.norm(q - np.roll(q, 1, 0), axis=1).sum())


def wall(a, b, inward):
    """Band between two loops, seen from inside the lamp. inward: the way in at each edge."""
    a2, b2 = np.roll(a, -1, 0), np.roll(b, -1, 0)
    t = np.stack([np.stack([a, a2, b2], 1), np.stack([a, b2, b], 1)], 1).reshape(-1, 3, 3)
    big = np.linalg.norm(np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), axis=1) > 1e-5
    return face(t[big], np.repeat(inward, 2, 0)[big])


def offset(q, by):
    """Outline moved inwards. by in cm; the loop may turn either way."""
    e = np.roll(q, -1, 0) - q
    e /= np.maximum(np.linalg.norm(e, axis=1, keepdims=True), 1e-9)
    n = np.c_[-e[:, 1], e[:, 0]]
    if (q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1]).sum() < 0:
        n = -n
    m = n + np.roll(n, 1, 0)
    m /= np.maximum((m * n).sum(1, keepdims=True), .6)
    return q + m * by


class Skin:
    """The old lens as a sheet: (s, z) and a height over it give a point of the car."""

    def __init__(self, p, n, centre):
        self.centre = np.array(centre, float)
        q, m = p.reshape(-1, 3), n.reshape(-1, 3)
        way = self.angle(q)
        a = np.linspace(way.min() - .15, way.max() + .15, 200)
        middle = np.median(q[:, 2])
        k = np.argsort(abs(q[:, 2] - middle))[: len(q) // 2]
        r = np.polyval(np.polyfit(way[k], np.hypot(*(q[k, :2] - self.centre).T), 6), a.clip(way[k].min(), way[k].max()))
        line = self.centre + r[:, None] * np.c_[np.cos(self.turn + a), np.sin(self.turn + a)]
        self.a, self.s = a, np.r_[0, np.cumsum(np.hypot(*np.diff(line, axis=0).T))]
        flat = self.flat(q)
        self.low, self.span = flat.min(0), np.ptp(flat, axis=0)
        _, one = np.unique(flat.round(3), axis=0, return_index=True)
        self.lin, self.near = LinearNDInterpolator(flat[one], q[one]), NearestNDInterpolator(flat[one], q[one])
        # one calm direction for the whole lens
        self.fit = np.linalg.lstsq(self.base(flat), m, rcond=None)[0]

    turn = 0.

    def angle(self, p):
        a = np.arctan2(p[:, 1] - self.centre[1], p[:, 0] - self.centre[0])
        if not self.turn:
            v = p[:, :2].mean(0) - self.centre
            self.turn = float(np.arctan2(v[1], v[0]))
        return (a - self.turn + np.pi) % (2 * np.pi) - np.pi

    def flat(self, p):
        p = np.atleast_2d(p)
        return np.c_[np.interp(self.angle(p), self.a, self.s), p[:, 2]]

    def base(self, q):
        s, z = ((np.atleast_2d(q) - self.low) / self.span).T
        return np.stack([np.ones(len(s)), s, z, s * s, s ** 3, s * z], 1)

    def normal(self, q):
        n = self.base(q) @ self.fit
        return n / np.linalg.norm(n, axis=1, keepdims=True)

    def __call__(self, q, lift):
        q = np.atleast_2d(np.asarray(q, float))
        p = self.lin(q)
        p = np.where(np.isfinite(p), p, self.near(q))
        return p + self.normal(q) * np.asarray(lift, float).reshape(-1, 1)

    def at(self, y):
        """s of a place on the lens, by its distance from the middle of the car."""
        s = np.linspace(self.low[0], self.low[0] + self.span[0], 300)
        p = self.lin(np.c_[s, np.full(300, self.low[1] + self.span[1] * .45)])
        ok = np.isfinite(p[:, 0])
        k = np.argsort(-p[ok, 1])
        return float(np.interp(y, -p[ok, 1][k], s[ok][k]))


def columns(ring, a, b, count, corners=False):
    """Upright lines from a to b, each cut to the outline. a and b: s at the bottom and at the top. corners adds a line at every bend of the outline."""
    z = np.linspace(ring[:, 1].min(), ring[:, 1].max(), 240)
    out = []
    steps = np.linspace(0, 1, count).tolist()
    if corners:
        for t in ((ring[:, 0] - a[0]) / (b[0] - a[0])).tolist():
            if 0 < t < 1 and min(abs(t - x) for x in steps) * abs(b[0] - a[0]) > .5:
                steps.append(t)
    for t in sorted(steps):
        lo, hi = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t
        q = np.c_[np.linspace(lo, hi, 240), z]
        q = q[inside(q, ring)]
        if len(q):
            out.append((q[0], q[-1]))
        elif t in (0, 1):  # the very tip
            q = ring[np.argmin(abs(ring[:, 0] - lo))]
            out.append((q, q))
    return np.array(out)


def sheet(rows, skin, lift):
    """Floor over the columns, soft across them."""
    p, q = skin(rows[:, 0], lift), skin(rows[:, 1], lift)
    t = np.stack([np.stack([p[:-1], p[1:], q[1:]], 1), np.stack([p[:-1], q[1:], q[:-1]], 1)], 1).reshape(-1, 3, 3)
    big = np.linalg.norm(np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), axis=1) > 1e-3
    p, n = face(t[big], np.repeat(skin.normal(rows[:-1].mean(1)), 2, 0)[big])
    return p, crease(p, 40)


def block(rows, skin, lift, foot):
    """Raised solid over the columns: its face and its four sides."""
    face_, soft = sheet(rows, skin, lift)
    loop = np.vstack([rows[:, 0], rows[::-1, 1]])
    top, low = skin(loop, lift), skin(loop, foot)
    middle = rows.mean((0, 1))
    a2, b2 = np.roll(top, -1, 0), np.roll(low, -1, 0)
    t = np.stack([np.stack([top, a2, b2], 1), np.stack([top, b2, low], 1)], 1).reshape(-1, 3, 3)
    # away from the middle line of the block, not from one point: it is long and bent
    s = skin.flat(t.mean(1))
    core = skin(np.c_[np.clip(s[:, 0], rows[..., 0].min() + 1, rows[..., 0].max() - 1), np.full(len(s), middle[1])], (lift + foot) / 2)
    side, flat = face(t, t.mean(1) - core)
    return np.vstack([face_, side]), np.vstack([soft, flat])


def rings(centre, axis, shape, sides):
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    u = np.cross(axis, (0, 0, 1.))
    u /= np.linalg.norm(u)
    v = np.cross(axis, u)
    a = 2 * np.pi * (np.arange(sides) + .5) / sides
    return [centre + axis * x + r * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * v) for x, r in shape], axis


def band(a, b):
    return np.stack([np.stack([a, np.roll(a, -1, 0), np.roll(b, -1, 0)], 1), np.stack([a, np.roll(b, -1, 0), b], 1)], 1).reshape(-1, 3, 3)


def eye(centre, axis, radius, sides, barrel, house="LampHouse", lens="LampHead"):
    """Round lamp: a barrel, a bright ring and a lens that bulges out of it."""
    R, axis = rings(centre, axis, [(-barrel, radius), (0, radius), (.25, radius * .9), (-.7, radius * .72), (-.25, radius * .5), (0, radius * .25)], sides)
    out = [(house, *face(band(R[0], R[1]), band(R[0], R[1]).mean(1) - (centre + ((band(R[0], R[1]).mean(1) - centre) @ axis)[:, None] * axis)))]
    out.append(("LampRim", *face(np.vstack([band(R[1], R[2]), band(R[2], R[3])]), axis)))
    p = np.vstack([band(R[3], R[4]), band(R[4], R[5]), np.stack([R[5], np.roll(R[5], -1, 0), np.repeat((centre + axis * .08)[None], sides, 0)], 1)])
    p, _ = face(p, axis)
    r = p - (centre - axis * radius * 1.1)
    out.append((lens, p, r / np.linalg.norm(r, axis=2, keepdims=True)))
    return out


def pocket(skin, edge, near, deep):
    """The two bands from the border of the lens to the floor. The first starts on the real border, point by point, so nothing opens beside the skin."""
    flat = skin.flat(edge)
    keep = np.r_[True, np.linalg.norm(np.diff(flat, axis=0), axis=1) > .05]
    edge, flat = edge[keep], flat[keep]
    way = (offset(flat, .1) - flat) / .1
    way = way + np.roll(way, -1, 0)
    half = (flat + np.roll(flat, -1, 0)) / 2
    inward = skin(half + way * .6, 0) - skin(half + way * .15, 0)  # both inside the lens: beyond its border there is no skin to measure
    lip = skin(offset(flat, near), -.45)
    return flat, wall(edge, lip, inward), wall(lip, skin(offset(flat, near + .5), -deep), inward)


def headlight(p, n):
    skin = Skin(p, n, (150., -25.))
    out = [("glass", p - n * .1, n)]
    edge = border(p)
    deep = 3.6
    flat, first, second = pocket(skin, edge, .5, deep)
    out += [("LampHouse", *first), ("LampShell", *second)]
    ring = offset(flat, .45)
    ends = np.sort(ring[:, 0])[[0, -1]]
    s = lambda y: skin.at(y)
    out.append(("LampShell", *sheet(columns(ring, (ends[0] + .02,) * 2, (ends[1] - .02,) * 2, 17, True), skin, -deep + .02)))
    # dark walls between the three rooms, where the drawn dividers stood
    for y, w in ((68.0, .45), (53.4, .35)):
        at = s(y)
        out.append(("LampHouse", *block(columns(ring, (at - w,) * 2, (at + w,) * 2, 2), skin, -.7, -deep)))
    # projector in the middle room, with a dark plate round it
    at = np.array([s(61.0), 60.0])
    way = skin.normal(at)[0] * .5 + np.array([.85, 0, .02])
    out += eye(skin(at, -1.9)[0], way, 3.7, 16, 2.2)
    at = np.array([s(73.4), 60.2])
    out += eye(skin(at, -1.7)[0], skin.normal(at)[0] + np.array([.3, 0, 0]), 2.5, 12, 2., "LampShell", "LampRun")
    # the bulb shield of the inner reflector
    at = np.array([s(44.6), 59.2])
    out += eye(skin(at, -2.5)[0], skin.normal(at)[0] * .5 + np.array([.8, 0, 0]), 1.5, 10, 1.4, "LampRim", "LampRim")
    return out


def taillight(p, n):
    skin = Skin(p, n, (-150., -25.))
    out = [("glass", p - n * .1, n)]
    edge = border(p)
    deep = 2.4
    flat, first, second = pocket(skin, edge, .35, deep)
    out += [("LampDark", *first), ("LampDark", *second)]
    ring = offset(flat, .3)
    ends = np.sort(ring[:, 0])[[0, -1]]
    out.append(("LampDark", *sheet(columns(ring, (ends[0] + .02,) * 2, (ends[1] - .02,) * 2, 15, True), skin, -deep + .02)))
    s = lambda y: skin.at(y)
    inner, outer = (ends if abs(s(26.) - ends[0]) < abs(s(26.) - ends[1]) else ends[::-1])
    sign = np.sign(outer - inner)
    corner = float(skin.flat(np.array([[-201.4, *p.reshape(-1, 3)[np.argmin(abs(p.reshape(-1, 3)[:, 0] + 201.4)), 1:]]]))[0, 0])
    gap = .32 * sign
    slant = (s(43.6), s(45.8))
    straight = (s(63.2),) * 2
    # inner block: brake, with the reversing light let into it
    lo, hi = 73.2, 78.2
    a, b = s(28.6), s(37.4)
    window = lambda x0, x1, z0, z1, k=2: np.array([[(x, z0), (x, z1)] for x in np.linspace(x0, x1, k)])
    left = columns(ring, (inner + sign * .02,) * 2, (a - gap / 2,) * 2, 3, True)
    right = columns(ring, (b + gap / 2,) * 2, (slant[0] - gap, slant[1] - gap), 3)
    over = columns(ring, (a - gap / 2,) * 2, (b + gap / 2,) * 2, 3)
    under = over.copy()
    under[:, 1, 1] = lo - .16
    above = over.copy()
    above[:, 0, 1] = hi + .16
    for rows in (left, right, under, above):
        out.append(("LampBrake", *block(rows, skin, -.55, -deep)))
    out.append(("LampReverse", *block(window(a, b, lo, hi), skin, -.45, -deep)))
    out.append(("LampTail", *block(columns(ring, (slant[0] + gap, slant[1] + gap), (straight[0] - gap,) * 2, 4), skin, -.55, -deep)))
    out.append(("LampAmber", *block(columns(ring, (straight[0] + gap,) * 2, (corner - gap,) * 2, 6), skin, -.55, -deep)))
    out.append(("LampTail", *block(columns(ring, (corner + gap,) * 2, (outer - sign * .1,) * 2, 3, True), skin, -.55, -deep)))
    return out


def fog():
    """Round-cornered fog lamp in the recess of the bumper, where the old one stood."""
    x, y, z = 209.7, -52.6, 31.
    t = np.radians([20, 45, 70, 110, 135, 160, 200, 225, 250, 290, 315, 340])
    c, s = (np.sign(f(t)) * abs(f(t)) ** .36 for f in (np.cos, np.sin))
    ring = lambda at, a, b: np.c_[np.full(len(t), at), y + a * c, z + b * s]
    core = lambda q: q.mean(1) - [x - 1, y, z]
    R = [ring(x - 4, 4.9, 3.5), ring(x + 2.6, 5.5, 3.9), ring(x + 4.05, 5.0, 3.45), ring(x + 4.05, 4.4, 2.95), ring(x + 3.4, 4.25, 2.8)]
    p = np.vstack([band(a, b) for a, b in zip(R[:3], R[1:4])])
    p, _ = face(p, core(p))
    inner = band(R[3], R[4])
    inner, _ = face(inner, [x, y, z] - inner.mean(1) + [9, 0, 0])
    p = np.vstack([p, inner])
    glass = [ring(x + 3.45, 4.25, 2.8), ring(x + 4.0, 3., 1.9)]
    q = np.vstack([band(*glass), np.stack([glass[1], np.roll(glass[1], -1, 0), np.repeat([[x + 4.2, y, z]], len(t), 0)], 1)])
    q, _ = face(q, (1., 0, 0))
    r = q - [x - 14, y, z]
    return [("LampHouse", p, crease(p, 35)), ("LampClear", q, r / np.linalg.norm(r, axis=2, keepdims=True))]


def pieces_of(p):
    """Number of the loose piece each face belongs to."""
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    ids = np.unique(p.reshape(-1, 3).round(2), axis=0, return_inverse=True)[1].ravel()
    k = np.repeat(np.arange(len(p)), 3)
    size = len(p) + ids.max() + 1
    return connected_components(coo_matrix((np.ones(len(ids)), (k, ids + len(p))), shape=(size, size)), directed=False)[1][:len(p)]


def build(p, n, slot):
    """p, n: faces of the body on y<0. slot: their names. Returns the faces to take out and the new pieces."""
    c = p.mean(1)
    lens = slot == "Bay8B98A6"
    rear = np.isin(slot, ["ruby", "amber"]) & (c[:, 0] < -190)
    gone = lens | rear | np.isin(slot, ["Bay27384C", "BayECF6FF"]) & (c[:, 0] > 185)
    gone |= (slot == "BayD8DFE4") & ((c[:, 0] > 185) & (c[:, 2] > 55) | (c[:, 0] < -195) & (c[:, 2] > 60))
    for pick, centre in ((lens, (150., -25.)), (rear, (-150., -25.))):  # ribbons that lay on the lens
        near = np.isin(slot, ["Bay121820"]) & (abs(c[:, 0]) > 180) & (np.sign(c[:, 0]) == np.sign(centre[0]))
        skin = Skin(p[pick], n[pick], centre)
        ids = np.flatnonzero(near)
        deep = inside(skin.flat(c[ids]), offset(skin.flat(border(p[pick])), .5))
        part = pieces_of(p[ids])  # the frame round the lens is another piece and stays
        gone[ids[(np.bincount(part, deep) >= .5 * np.bincount(part))[part]]] = True
    lamp = (abs(c[:, 1] + 52.6) < 6.4) & (abs(c[:, 2] - 31) < 4.6) & (c[:, 0] > 200)
    gone |= lamp & np.isin(slot, ["Bay414D59", "BayD8DFE4"]) & (abs(p[..., 1] + 52.6).max(1) < 6.5)
    pieces = headlight(p[lens], n[lens]) + taillight(p[rear], n[rear]) + fog()
    return gone, pieces
