"""Headlights, fog lamps and tail lights of the pickup with real depth. Called by game_car.py on the half y<0, in car space.

Every lamp bends round a corner of the body, so its parts are drawn on the sheet of the old lens: along it by the turn round an upright
axis inside the car, and up. The lens itself becomes the cover, so the skin around it does not move. Slots that light up: LampRun and
LampHead (engine on), LampTail, LampBrake and LampReverse. The amber corner is only drawn: the game has no indicators.
"""
import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator

from light import crease

SCALE = 45.  # cm for one radian, so that both directions of the drawing are about as long as on the car
LENS, PLATE = "Bay20262D", -291.5
OLD = (LENS, "ruby", "amber", "BayECF6FF", "Bay3C0A10", "BayD8DFE4")


def face(p, out):
    """Flat faces that look towards out."""
    p = np.asarray(p, float).reshape(-1, 3, 3)
    n = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    out = np.broadcast_to(np.asarray(out, float), n.shape)
    turn = (n * out).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    n[turn] *= -1
    size = np.linalg.norm(n, axis=1)
    n /= np.maximum(size, 1e-9)[:, None]
    good = size > 1e-3
    return p[good], np.repeat(n[good][:, None], 3, 1)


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
    start = next(iter(go))
    loop, before = [start], None
    while True:
        after = [x for x in go[loop[-1]] if x != before]
        if not after or after[0] == start:
            break
        before = loop[-1]
        loop.append(after[0])
    return key[loop]


class Lens:
    """The sheet of one old lens. axis: upright line (x, y) inside the car. bend: where |y| goes from the end face to the side."""

    def __init__(self, p, axis, bend):
        self.axis, self.bend, self.front = np.array(axis, float), bend, axis[0] > 0
        self.edge = border(p)
        self.loop = self.flat(self.edge)
        q = p.reshape(-1, 3)
        r = np.hypot(*(q[:, :2] - self.axis).T)
        self.lin, self.near = LinearNDInterpolator(self.flat(q), r), NearestNDInterpolator(self.flat(q), r)
        self.lo, self.hi = self.loop.min(0), self.loop.max(0)

    def flat(self, p):
        """Along the lens from the middle of the car outwards, and up."""
        d = np.asarray(p, float)[..., :2] - self.axis
        return np.stack([np.arctan2(-d[..., 1], abs(d[..., 0])) * SCALE, np.asarray(p, float)[..., 2]], -1)

    def at(self, q, deep=0.):
        """Points on the car, deep centimetres inside the lens: backwards, and also inwards where it faces the side."""
        q = np.asarray(q, float)
        r = self.lin(q[..., 0], q[..., 1])
        r = np.where(np.isfinite(r), r, self.near(q[..., 0], q[..., 1]))
        a, way = q[..., 0] / SCALE, 1 if self.front else -1
        p = np.stack([self.axis[0] + way * r * np.cos(a), self.axis[1] - r * np.sin(a), q[..., 1]], -1)
        return self.sunk(p, deep)

    def sunk(self, p, deep):
        t = np.clip((abs(p[..., 1]) - self.bend[0]) / (self.bend[1] - self.bend[0]), 0, 1)
        t = t * t * (3 - 2 * t)
        return p + np.stack([np.full(t.shape, -1. if self.front else 1.), t, 0 * t], -1) * np.asarray(deep)[..., None]

    def along(self, z, **where):
        """Place along the lens of a given x or y at height z."""
        k, v = next(iter(where.items()))
        s = np.linspace(self.lo[0], self.hi[0], 400)
        c = self.at(np.c_[s, np.full(400, z)])[:, "xy".index(k)]
        return float(s[abs(c - v).argmin()])

    def span(self, s):
        """Lowest and highest point of the outline at each place along it."""
        a, b = self.loop, np.roll(self.loop, -1, 0)
        out = []
        for v in s:
            k = (np.minimum(a[:, 0], b[:, 0]) <= v) & (np.maximum(a[:, 0], b[:, 0]) >= v) & (abs(a[:, 0] - b[:, 0]) > 1e-6)
            z = a[k, 1] + (v - a[k, 0]) / (b[k, 0] - a[k, 0]) * (b[k, 1] - a[k, 1])
            out.append((z.min(), z.max()))
        return np.array(out).T

    def out(self, p):
        """Direction in which the lens looks, for each point."""
        return self.sunk(p, 0.) - self.sunk(p, 1.)

    def band(self, s, lo, hi, top, foot=None, ends=True):
        """A raised strip that follows the lens between two heights. top and foot: how deep its face and its root stand."""
        s = np.asarray(s, float)
        lo, hi = np.broadcast_to(lo, s.shape), np.broadcast_to(hi, s.shape)
        row = lambda z, d: self.at(np.c_[s, z], np.full(s.shape, float(d)))
        strip = lambda a, b: np.stack([np.stack([a[:-1], a[1:], b[1:]], 1), np.stack([a[:-1], b[1:], b[:-1]], 1)], 1).reshape(-1, 3, 3)
        a, b = row(lo, top), row(hi, top)
        t = strip(a, b)
        parts = [face(t, self.out(t.mean(1)))]
        if foot is not None:
            c, d = row(lo, foot), row(hi, foot)
            parts += [face(strip(a, c), (0, 0, -1)), face(strip(b, d), (0, 0, 1))]
            if ends:
                for i, j in ((0, 1), (-1, -2)):
                    q = np.stack([np.stack([a[i], b[i], d[i]]), np.stack([a[i], d[i], c[i]])])
                    parts.append(face(q, a[i] - a[j]))
        return tuple(np.concatenate([x[k] for x in parts]) for k in (0, 1))

    def steps(self, a, b, most=6.):
        return np.linspace(a, b, max(2, int(np.ceil(abs(b - a) / most)) + 1))

    def wall(self, deep, slot):
        """From the real border inwards, so nothing opens beside the skin."""
        a, b = self.edge, self.sunk(self.edge, np.full(len(self.edge), deep))
        a2, b2 = np.roll(a, -1, 0), np.roll(b, -1, 0)
        q, q2 = self.loop, np.roll(self.loop, -1, 0)
        area = (q[:, 0] * q2[:, 1] - q2[:, 0] * q[:, 1]).sum()
        n = np.c_[q[:, 1] - q2[:, 1], q2[:, 0] - q[:, 0]] * np.sign(area)
        n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
        m = (q + q2) / 2
        way = self.at(m + n * .5) - self.at(m)
        t = np.stack([np.stack([a, a2, b2], 1), np.stack([a, b2, b], 1)], 1).reshape(-1, 3, 3)
        return (slot, *face(t, np.repeat(way, 2, 0)))

    def floor(self, deep, slot):
        """Closed back that runs a hair past the outline."""
        s = np.unique(np.r_[self.steps(self.lo[0] + .02, self.hi[0] - .02), self.loop[:, 0].clip(self.lo[0] + .02, self.hi[0] - .02)].round(1))
        s = s[np.r_[True, np.diff(s) > .8]]
        s[0], s[-1] = self.lo[0] + .02, self.hi[0] - .02
        lo, hi = self.span(s)
        return (slot, *self.band(s, lo, hi, deep))


def module(k, y, z, deep=1.6, root=4.2):
    """A light unit: bright frame and the lens that stands in it. y: from, to. z: from, to."""
    m = sum(z) / 2
    a, b = k.along(m, y=-y[0]), k.along(m, y=-y[1])
    s = k.steps(a, b, 5)
    inner = k.steps(a + .55, b - .55, 5)
    return [("LampRim", *k.band(s, z[0], z[1], deep, root)), ("LampHead", *k.band(inner, z[0] + .5, z[1] - .5, deep - .45, deep + .1))]


def headlight(p, n):
    k = Lens(p, (235, -50), (66, 92))
    out = [("glass", k.sunk(p, np.full(p.shape[:2], .12)), n), k.wall(4.6, "LampHouse"), k.floor(4.2, "LampHouse")]
    height = k.hi[1]
    if height > 110:  # upper lamp: light guide along the top, two units under it, amber corner
        a, b = k.along(116.4, y=-60), k.along(116.4, y=-90)
        out.append(("LampRun", *k.band(k.steps(a, b, 4), 115.5, 117.2, .7, 2.4)))
        out += module(k, (69, 76.5), (110.4, 114.4)) + module(k, (80, 88), (110.4, 114.4))
        a, b = k.along(113, x=258.8), k.along(113, x=249.8)
        out.append(("LampAmber", *k.band(k.steps(a, b, 5), 110.6, 115.6, 1., 3.4)))
    elif height > 90:
        out += module(k, (72.6, 80.4), (95.9, 100.7)) + module(k, (83, 90.4), (95.9, 100.7))
    else:
        a, b = k.along(68.8, y=-71.5), k.along(68.8, y=-87.4)
        out.append(("LampRun", *k.band(k.steps(a, b, 4), 67.7, 69.9, .8, 2.6)))
        for z in (61.2, 63.4, 65.6):  # dark blades under the bar
            a, b = k.along(z, y=-72.5), k.along(z, y=-86.5)
            out.append(("LampHouse", *k.band(k.steps(a, b, 8), z - .35, z + .35, 2., 4.2)))
    return out


def soft(p, n, angle=40):
    """Round normals over the folds: under lacquer a flat face flashes like a white triangle."""
    p = p.copy()
    turn = (np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0]) * n.sum(1)).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    return p, crease(p, angle)


def taillight(p, n):
    """A red body that fills the corner, with a pocket for the brake light between the two white ones."""
    k = Lens(p, (-258, -78), (84, 97))
    out = [("glass", k.sunk(p, np.full(p.shape[:2], .12)), n), k.wall(3.4, "LampDark"), k.floor(3., "LampDark")]
    first, last = k.lo[0] + .3, k.hi[0] - .35
    a, b = k.along(113, y=-84.3), k.along(113, y=-94.7)
    low, high = 100.9, 126.2
    edge = lambda s: (k.span(s)[0] + .35, k.span(s)[1] - .35)
    s = np.array([first, a])
    out.append(("LampTail", *soft(*k.band(s, *edge(s), .7, 3.))))
    s = np.unique(np.r_[k.steps(b, last, 4), k.loop[(k.loop[:, 0] > b + 1) & (k.loop[:, 0] < last - .5), 0]])
    s = s[np.r_[True, np.diff(s) > .7]]
    s[-1] = last
    out.append(("LampTail", *soft(*k.band(s, *edge(s), .7, 3.))))
    s = k.steps(a, b, 5)
    lo, hi = edge(s)
    out.append(("LampTail", *soft(*k.band(s, lo, low, .7, 3., False))))
    out.append(("LampTail", *soft(*k.band(s, high, hi, .7, 3., False))))
    a, b = k.along(113, y=-85.4), k.along(113, y=-93.6)
    s = k.steps(a, b, 5)
    out.append(("LampReverse", *k.band(s, 102.2, 106.6, 1.3, 3.)))
    out.append(("LampBrake", *k.band(s, 108., 119., 1.1, 3.)))
    out.append(("LampReverse", *k.band(s, 120.4, 124.8, 1.3, 3.)))
    return out


def high():
    """Brake light over the rear window, up to the middle of the car, with the white bed lamp in the centre."""
    def cap(y, z, x, foot, y0=0.):
        c = .9
        ring = np.array([(y0, z[0]), (-y + c, z[0]), (-y, z[0] + c), (-y, z[1] - c), (-y + c, z[1]), (y0, z[1])])
        top = np.c_[np.full(6, x), ring * [1, 1]]
        wide = np.array([(y0, z[0] - .5), (-y + c, z[0] - .5), (-y - .5, z[0] + c), (-y - .5, z[1] - c), (-y + c, z[1] + .5), (y0, z[1] + .5)])
        root = np.c_[np.full(6, foot), wide]
        t = [face([[top[0], top[i], top[i + 1]] for i in range(1, 5)], (-1, 0, 0))]
        side = np.array([[[top[i], top[i + 1], root[i + 1]], [top[i], root[i + 1], root[i]]] for i in range(5)]).reshape(-1, 3, 3)
        t.append(face(side, side.mean(1) - [foot, -y / 2, sum(z) / 2]))
        return tuple(np.concatenate([x[k] for x in t]) for k in (0, 1))
    return [("LampBrake", *cap(18.1, (190., 194.8), -79.4, -76.)), ("LampWhite", *cap(5., (191., 193.8), -79.8, -79.))]


def build(p, n, slot):
    """p, n: faces of the body on y<0. slot: their names. Returns the faces to take out and the new pieces."""
    c = p.mean(1)
    gone = np.isin(slot, OLD) & ~((slot == "BayD8DFE4") & (c[:, 0] < PLATE))
    pieces = []
    for low, top in ((104, 125), (90, 104), (50, 80)):
        k = (slot == LENS) & (c[:, 2] > low) & (c[:, 2] < top)
        pieces += headlight(p[k], n[k])
    k = (slot == "ruby") & (c[:, 0] < -200)
    return gone, pieces + taillight(p[k], n[k]) + high()
