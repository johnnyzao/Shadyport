"""Headlights and tail lights of the Tartan with real depth. Called by game_car.py on the half y<0, in car space.

Both lamps wrap round a corner of the car, so they are drawn on their unrolled lens: u runs round the corner, z is the height.
The flat lens goes out along its own drawn border and the skin around it does not move. Slots that light up:
LampRun and LampHead (front), LampTail (tail, brighter when braking), LampBrake and LampReverse. The inner half of the tail lamp is on the tailgate.
"""
import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator


def face(p, out):
    """Flat faces that look towards out."""
    p = np.asarray(p, float).reshape(-1, 3, 3)
    n = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    out = np.broadcast_to(np.asarray(out, float), n.shape)
    turn = (n * out).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    n[turn] *= -1
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    return p, np.repeat(n[:, None], 3, 1)


def border(p):
    """Outer loop of a patch of triangles, in order."""
    key, ids = np.unique(p.reshape(-1, 3).round(2), axis=0, return_inverse=True)
    f = ids.reshape(-1, 3)
    e = f[:, [0, 1, 1, 2, 2, 0]].reshape(-1, 2)
    _, first, count = np.unique(np.sort(e, 1), axis=0, return_index=True, return_counts=True)
    go = {}
    for a, b in e[first[count == 1]].tolist():
        go.setdefault(a, []).append(b)
        go.setdefault(b, []).append(a)
    assert all(len(v) == 2 for v in go.values()), "the lens is not one patch"
    start = next(iter(go))
    loop, before = [start], None
    while True:
        after = [x for x in go[loop[-1]] if x != before]
        if after[0] == start:
            break
        before = loop[-1]
        loop.append(after[0])
    assert len(loop) == len(go), "the lens has more than one border"
    return key[loop]


def band(a, b, closed=True):
    """Faces between two lines of points."""
    a2, b2 = np.roll(a, -1, 0), np.roll(b, -1, 0)
    t = np.stack([np.stack([a, a2, b2], 1), np.stack([a, b2, b], 1)], 1)
    return (t if closed else t[:-1]).reshape(-1, 3, 3)


def tidy(p):
    return p[np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 1e-4]


def cut(q, axis, at, way):
    """Convex or nearly convex outline cut by a line across one axis. way 1 keeps what is above."""
    out = []
    for a, b in zip(q, np.roll(q, -1, 0)):
        x, y = (a[axis] - at) * way, (b[axis] - at) * way
        if x >= 0:
            out.append(a)
        if x * y < 0:
            out.append(a + (b - a) * x / (x - y))
    return np.array(out).reshape(-1, 2)


def offset(q, by):
    """Outline moved inwards by centimetres. The loop may turn either way."""
    e = np.roll(q, -1, 0) - q
    e /= np.maximum(np.linalg.norm(e, axis=1, keepdims=True), 1e-9)
    n = np.c_[-e[:, 1], e[:, 0]]
    if (q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1]).sum() < 0:
        n = -n
    m = n + np.roll(n, 1, 0)
    m /= np.maximum((m * n).sum(1, keepdims=True), .6)
    return q + m * by


class Lens:
    """The drawn lens unrolled round a vertical axis."""

    def __init__(self, p, n, axis):
        self.p, self.n, self.axis = p, n, np.array(axis, float)
        self.edge = border(p)
        flat = p.reshape(-1, 3)
        self.radius = np.linalg.norm(flat[:, :2] - self.axis, axis=1).mean()
        way = flat[:, :2].mean(0) - self.axis
        self.zero = np.arctan2(way[1], way[0])
        uz = self.flat(flat)
        data = np.c_[flat, n.reshape(-1, 3)]
        self.inner, self.outer = LinearNDInterpolator(uz, data), NearestNDInterpolator(uz, data)
        self.rim = self.flat(self.edge)

    def flat(self, p):
        d = p[..., :2] - self.axis
        a = np.arctan2(d[..., 1], d[..., 0]) - self.zero
        return np.stack([(a + np.pi) % (2 * np.pi) * self.radius - np.pi * self.radius, p[..., 2]], -1)

    def at(self, q, lift=0.):
        """Point on the lens and its normal, lift centimetres over it (or under)."""
        q = np.asarray(q, float).reshape(-1, 2)
        v = self.inner(q)
        v = np.where(np.isfinite(v), v, self.outer(q))
        n = v[:, 3:] / np.linalg.norm(v[:, 3:], axis=1, keepdims=True)
        return v[:, :3] + n * lift, n

    def panel(self, q, lift, foot, step=5.):
        """A raised piece that follows the curve of the lens: a top in slices, and the sides down to foot."""
        cuts = np.linspace(q[:, 0].min(), q[:, 0].max(), max(2, int(np.ceil(np.ptp(q[:, 0]) / step)) + 1))
        tops, normals = [], []
        for a, b in zip(cuts, cuts[1:]):
            s = cut(cut(q, 0, a, 1), 0, b, -1)
            s = s[np.linalg.norm(s - np.roll(s, 1, 0), axis=1) > 1e-6]
            if len(s) < 3:
                continue
            p, n = self.at(s, lift)
            i = np.array([(0, k, k + 1) for k in range(1, len(s) - 1)])
            tops.append(p[i])
            normals.append(n[i])
        p, n = np.vstack(tops), np.vstack(normals)
        turn = (np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0]) * n.sum(1)).sum(1) < 0
        p[turn], n[turn] = p[turn][:, [0, 2, 1]], n[turn][:, [0, 2, 1]]
        loop = border(p)
        low = self.at(self.flat(loop), foot)[0]
        side = tidy(band(loop, low))
        middle = np.array([q.mean(0)])
        # sides look away from the middle line of the piece
        c = side.mean(1)
        heart = self.at(np.c_[np.clip(self.flat(c)[:, 0], *(middle[0, 0] + np.array([-.5, .5]) * max(0, np.ptp(q[:, 0]) - np.ptp(q[:, 1])))), np.full(len(c), middle[0, 1])], (lift + foot) / 2)[0]
        a, b = face(side, c - heart)
        big = np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 1e-4
        return np.vstack([p[big], a]), np.vstack([n[big], b])

    def housing(self, lip, depth, room):
        """Walls from the real border, point by point so that nothing opens beside the skin, and a floor that follows the lens."""
        rim = self.rim
        mouth, floor = self.at(offset(rim, room), -lip)[0], self.at(offset(rim, room), -depth)[0]
        middle = self.at(rim.mean(0)[None], -depth * .4)[0][0]
        axis = lambda t: np.c_[np.tile(middle[:2], (len(t), 1)), np.full(len(t), middle[2])]
        w1, w2 = tidy(band(self.edge, mouth)), tidy(band(mouth, floor))
        n = np.repeat(self.n.mean(1)[:, None], 3, 1)
        p, n = self.p - self.n * depth, self.n
        return face(w1, axis(w1) - w1.mean(1)), face(w2, axis(w2) - w2.mean(1)), (p, n)


def guide(lens, line, width, lift, foot):
    """Raised bar along a line of the lens, with bevelled sides and closed ends."""
    t = np.gradient(line, axis=0)
    t /= np.linalg.norm(t, axis=1, keepdims=True)
    s = np.c_[-t[:, 1], t[:, 0]]
    rows = [lens.at(line + s * width * k, h)[0] for k, h in ((-.5, foot), (-.5, lift - .35), (-.28, lift), (.28, lift), (.5, lift - .35), (.5, foot))]
    heart = lens.at(line, (lift + foot) / 2 - .4)[0]
    out = []
    for a, b in zip(rows, rows[1:]):
        p = band(a, b, False)
        out.append(face(p, p.mean(1) - np.repeat((heart[1:] + heart[:-1]) / 2, 2, 0)))
    for k, w in ((0, -1), (-1, 1)):
        ring = np.array([r[k] for r in rows])
        out.append(face([[ring[0], ring[i], ring[i + 1]] for i in range(1, 5)], (heart[k] - heart[k - 1 if w > 0 else 1])))
    return tuple(np.vstack(x) for x in zip(*out))


def turned(centre, axis, rings, sides):
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    u = np.cross(axis, (0, 0, 1.))
    u /= np.linalg.norm(u)
    v = np.cross(axis, u)
    a = 2 * np.pi * (np.arange(sides) + .5) / sides
    return [centre + axis * x + r * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * v) for x, r in rings], axis


def projector(seat, axis, r):
    """Barrel with a bright ring and a round lens that looks ahead."""
    k = 14
    rings, axis = turned(seat, axis, [(-4., r), (.9, r), (1.3, .9 * r), (.7, .78 * r), (1.25, .54 * r), (1.55, .27 * r)], k)
    c = seat + axis * -1.
    out = [("LampHouse", *face(band(rings[0], rings[1]), band(rings[0], rings[1]).mean(1) - c))]
    p = band(rings[1], rings[2])
    out.append(("LampRim", *face(p, p.mean(1) - c + axis * 4)))
    out.append(("LampRim", *face(band(rings[2], rings[3]), axis)))
    tip = seat + axis * 1.65
    dome = np.vstack([band(a, b) for a, b in zip(rings[3:], rings[4:])] + [np.stack([rings[5], np.roll(rings[5], -1, 0), np.repeat(tip[None], k, 0)], 1)])
    p, _ = face(dome, axis)
    q = p - (seat - axis * 2.4)
    out.append(("LampHead", p, q / np.linalg.norm(q, axis=2, keepdims=True)))
    return out


# the two light guides, in the front view (y, z), as on the full car
OUTER = [(79.6, 72.6), (79.4, 66), (77.6, 62.4), (71, 60.9), (65.6, 61.2), (64, 64), (64.3, 69)]
INNER = [(60.4, 69.4), (59.8, 63.8), (57.6, 60.9), (52, 60.2), (47.6, 61), (47.4, 63.6)]


def curved(q, count):
    """Fair line through points of the front view."""
    from scipy.interpolate import PchipInterpolator
    q = np.array(q, float)
    t = np.r_[0, np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]
    return PchipInterpolator(t, q)(np.linspace(0, t[-1], count))


def headlight(p, n):
    lens = Lens(p, n, (150, -35))
    pts = p.reshape(-1, 3)
    ahead, near = LinearNDInterpolator(pts[:, 1:], pts[:, 0]), NearestNDInterpolator(pts[:, 1:], pts[:, 0])

    def seen(yz):
        """Points of the front view on the unrolled lens."""
        q = np.c_[-np.asarray(yz, float)[:, 0], np.asarray(yz, float)[:, 1]]
        x = ahead(q)
        return lens.flat(np.c_[np.where(np.isfinite(x), x, near(q)), q])
    out = [("glass", p - n * .1, n)]
    lip, wall, floor = lens.housing(.5, 4.6, .55)
    out += [("LampHouse", *lip), ("LampHouse", *wall), ("LampHouse", *floor)]
    for line, count in ((OUTER, 13), (INNER, 11)):
        out.append(("LampRun", *guide(lens, seen(curved(line, count)), 1.25, -.9, -4.7)))
    for y, z, r in ((71.6, 67.6, 3.1), (54., 65.6, 2.7)):
        seat, way = lens.at(seen([(y, z)]), -3.4)
        out += projector(seat[0], way[0] * .45 + np.array([.55, 0, 0]), r)
    return out


# heights of the light bands, and of the dark grooves between them, as on the full car
BANDS = dict(high=(89.7, 99.), middle=(85.1, 88.6), low=(70., 83.7))


def taillight(p, n, part):
    """Three bands that stand in a dark pocket and follow the old lens."""
    lens = Lens(p, n, (-165, -55))
    lip, wall, floor = lens.housing(.25, 1.5, .3)
    out = [("LampDark", *x) for x in (lip, wall, floor)]
    shape = offset(lens.rim, .55)
    for name, (lo, hi) in BANDS.items():
        q = cut(cut(shape, 1, lo, 1), 1, hi, -1)
        if name == "low" and part == "Boot":  # the white lamp is the lower band of the tailgate
            out.append(("LampReverse", *lens.panel(q, -.1, -1.55)))
        else:
            out.append(("LampBrake" if name == "middle" else "LampTail", *lens.panel(q, -.1, -1.55)))
    return [(*x, part) for x in out]


def build(p, n, slot, part):
    """p, n: faces of the car on y<0. slot, part: their names. Returns the faces to take out and the new pieces."""
    c = p.mean(1)
    front = (slot == "Bay27384C") & (c[:, 0] > 150)
    tail = (slot == "ruby") & (c[:, 2] > 60) & (c[:, 0] < -160)
    gone = front | tail | (slot == "BayECF6FF") | (slot == "Bay3C0A10")
    pieces = headlight(p[front], n[front])
    for name in ("Body", "Boot"):
        k = tail & (part == name)
        pieces += taillight(p[k], n[k], name)
    return gone, pieces
