"""Lamps of the Stern with real depth. Called by game_car.py on the half y<0, in car space.

The flat lens is taken out along its own drawn border, so the skin around it does not move. The light guides keep the places of the drawn ones:
in front the long brow and two hooks, now with a projector over each hook; behind three hooks, two on the wing and one on the lid,
between a line along the top edge and the brake light along the lower one. Everything flat is given in centimetres from the lower left corner of the lens.
"""
import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator
from scipy.spatial import Delaunay, cKDTree

from light import crease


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
    start = next(iter(go))
    loop, before = [start], None
    while True:
        after = [x for x in go[loop[-1]] if x != before]
        if not after or after[0] == start:
            break
        before = loop[-1]
        loop.append(after[0])
    return key[loop]


def ears(q):
    """Triangles of a simple polygon in the plane."""
    q = np.asarray(q, float)
    area = lambda a, b, c: (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    ids = list(range(len(q)))
    if sum(q[i - 1][0] * q[i][1] - q[i][0] * q[i - 1][1] for i in ids) < 0:
        ids.reverse()
    out = []
    while len(ids) > 3:
        best = None
        for k in range(len(ids)):
            a, b, c = ids[k - 1], ids[k], ids[(k + 1) % len(ids)]
            s = area(q[a], q[b], q[c])
            if s <= 1e-9 or any(min(area(q[a], q[b], q[x]), area(q[b], q[c], q[x]), area(q[c], q[a], q[x])) > 1e-9 for x in ids if x not in (a, b, c)):
                continue
            long = max(np.linalg.norm(q[a] - q[b]), np.linalg.norm(q[b] - q[c]), np.linalg.norm(q[c] - q[a]))
            if best is None or s / long ** 2 > best[0]:
                best = (s / long ** 2, k, (a, b, c))
        if best is None:
            break
        out.append(best[2])
        ids.pop(best[1])
    return np.array(out + [tuple(ids[:3])])


def wall(a, b, centre, inside=True):
    """Band between two loops, seen from inside the lamp, or from outside a bar."""
    a2, b2 = np.roll(a, -1, 0), np.roll(b, -1, 0)
    t = np.stack([np.stack([a, a2, b2], 1), np.stack([a, b2, b], 1)], 1).reshape(-1, 3, 3)
    n = np.cross(t[:, 2] - t[:, 0], t[:, 1] - t[:, 0])
    if (n * (centre - t.mean(1))).sum() * (1 if inside else -1) < 0:  # the band turns as one, or its narrow faces in the corners look the wrong way
        t, n = t[:, [0, 2, 1]], -n
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    return t, np.repeat(n[:, None], 3, 1)


def cover(loop, sheet, lift, step=5.):
    """Floor inside a closed outline that follows the bend of the lens."""
    from draw import inside
    rows = []
    for a, b in zip(loop, np.roll(loop, -1, 0)):
        k = max(1, int(np.ceil(np.linalg.norm(b - a) / step)))
        rows.append(a + np.arange(k)[:, None] / k * (b - a))
    ring = np.vstack(rows)
    q = sheet.flat(ring)
    u, v = np.meshgrid(*(np.arange(lo + step / 2, hi, step) for lo, hi in zip(q.min(0), q.max(0))))
    grid = np.c_[u.ravel(), v.ravel()]
    grid = grid[inside(grid, offset(sheet.flat(loop), 1.2))]
    grid = grid[cKDTree(q).query(grid)[0] > 1.2]
    at = np.vstack([ring, sheet(grid, lift)]) if len(grid) else ring
    flat = sheet.flat(at)
    t = Delaunay(np.vstack([q, grid])).simplices if len(grid) else Delaunay(q).simplices
    e, g = flat[t[:, 1]] - flat[t[:, 0]], flat[t[:, 2]] - flat[t[:, 0]]
    t = t[inside(np.vstack([q, grid])[t].mean(1), q) & (abs(e[:, 0] * g[:, 1] - e[:, 1] * g[:, 0]) > .002)]
    p, _ = face(at[t], sheet.w)
    return p, crease(p, 80)  # one soft surface, or every facet flashes on its own


def offset(loop2, by):
    """Outline moved inwards. by in cm; the loop may turn either way."""
    q = loop2
    e = np.roll(q, -1, 0) - q
    e /= np.maximum(np.linalg.norm(e, axis=1, keepdims=True), 1e-9)
    n = np.c_[-e[:, 1], e[:, 0]]
    if (q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1]).sum() < 0:
        n = -n
    m = n + np.roll(n, 1, 0)
    m /= np.maximum((m * n).sum(1, keepdims=True), .6)
    return q + m * by


def corners(edge, error=.2):
    """Which points of a closed outline are enough to stay within error, starting at its sharpest corner."""
    a, b = edge - np.roll(edge, 1, 0), np.roll(edge, -1, 0) - edge
    bend = (a * b).sum(1) / np.maximum(np.linalg.norm(a, axis=1) * np.linalg.norm(b, axis=1), 1e-9)
    bend[np.linalg.norm(a, axis=1) < .3] = 1  # a notch of a millimetre is no corner
    turn = int(bend.argmin())
    q = np.roll(edge, -turn, 0)
    q = np.vstack([q, q[:1]])
    keep, todo = {0, len(edge)}, []
    middle = int(np.linalg.norm(q - q[0], axis=1).argmax())
    keep.add(middle)
    todo = [(0, middle), (middle, len(edge))]
    while todo:
        i, j = todo.pop()
        if j - i < 2:
            continue
        d = q[j] - q[i]
        t = np.clip((q[i + 1:j] - q[i]) @ d / max(d @ d, 1e-9), 0, 1)
        off = np.linalg.norm(q[i + 1:j] - q[i] - t[:, None] * d, axis=1)
        if off.max() > error:
            k = i + 1 + int(off.argmax())
            keep.add(k)
            todo += [(i, k), (k, j)]
    return np.array(sorted((k + turn) % len(edge) for k in keep if k < len(edge)))


class Sheet:
    """The old lens as a height over its own plane: q in (across, up) centimetres, lift out of the car."""

    def __init__(self, p, way=None, deep=None):
        n = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0]).sum(0) if way is None else np.asarray(way, float)
        if n @ (p.reshape(-1, 3).mean(0) - (0, 0, 60)) < 0:
            n = -n
        self.w = n / np.linalg.norm(n)
        self.deep = deep or (lambda at: self.w)  # which way out is, at a point of the lens
        self.u = np.cross((0, 0, 1), self.w)
        self.u /= np.linalg.norm(self.u)
        self.v = np.cross(self.w, self.u)
        q = p.reshape(-1, 3)
        self.lin, self.near = LinearNDInterpolator(self.flat(q), q @ self.w), NearestNDInterpolator(self.flat(q), q @ self.w)

    def flat(self, p):
        return np.c_[p @ self.u, p @ self.v]

    def __call__(self, q, lift=0.):
        q = np.asarray(q, float)
        h = self.lin(q)
        h = np.where(np.isfinite(h), h, self.near(q))
        at = q[:, :1] * self.u + q[:, 1:] * self.v + h[:, None] * self.w
        return at + lift * self.deep(at)


def bar(q, lift, sheet, down):
    """Raised solid from a flat outline: top and sides."""
    top, foot = sheet(q, lift), sheet(q, down)
    p1, n1 = face(top[ears(q)], sheet.w)
    e = np.roll(q, -1, 0) - q
    turn = 1 if (q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1]).sum() > 0 else -1
    out = turn * (e[:, 1:] * sheet.u - e[:, :1] * sheet.v)
    a, b = np.roll(top, -1, 0), np.roll(foot, -1, 0)
    p2, n2 = face(np.stack([np.stack([top, a, b], 1), np.stack([top, b, foot], 1)], 1), np.repeat(out, 2, 0))
    return np.vstack([p1, p2]), np.vstack([n1, n2])


def pocket(edge, sheet, lip, floor):
    """Rim that starts on the real border, point by point, and a dark floor behind. lip, floor: (inwards, depth)."""
    ids = corners(edge)
    small = sheet.flat(edge[ids])
    a, b = sheet(offset(small, lip[0]), -lip[1]), sheet(offset(small, floor[0]), -floor[1])
    near = np.empty_like(edge)  # every point of the border has its place on the same straight sides as the wall, so nothing opens between them
    for k, i in enumerate(ids):
        j = ids[(k + 1) % len(ids)]
        run = np.arange(i, j + 1 if j > i else j + 1 + len(edge)) % len(edge)
        t = np.r_[0, np.cumsum(np.linalg.norm(np.diff(edge[run], axis=0), axis=1))]
        near[run] = a[k] + (t / t[-1])[:, None] * (a[(k + 1) % len(ids)] - a[k])
    middle = edge.mean(0) + sheet.w * 3
    return wall(edge, near, middle), wall(a, b, middle), cover(b, sheet, -floor[1])


def strip(line, wide):
    """Outline of a band along a drawn line, with mitred corners."""
    q = np.asarray(line, float)
    e = np.diff(q, axis=0)
    e /= np.linalg.norm(e, axis=1, keepdims=True)
    n = np.c_[-e[:, 1], e[:, 0]]
    a, b = np.vstack([n[:1], n]), np.vstack([n, n[-1:]])
    m = (a + b) / (1 + (a * b).sum(1))[:, None] * wide / 2
    return np.vstack([q + m, (q - m)[::-1]])


def projector(at, sheet, r, axis, high, long=4.):
    """A barrel that looks along axis, with a bright ring and a lens. Its mouth stands high centimetres under the glass."""
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    u = np.cross((0, 0, 1), axis)
    u /= np.linalg.norm(u)
    v = np.cross(axis, u)
    a = 2 * np.pi * (np.arange(12) + .5) / 12
    c = sheet(np.array([at]), -high)[0]
    ring = lambda k, h: c + k * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * v) + h * axis
    rows = [ring(r, -long), ring(r, -.3), ring(r - .3, 0), ring(r - .65, -.5), ring(r * .5, -.05)]
    band = lambda x, y: np.stack([np.stack([x, np.roll(x, -1, 0), np.roll(y, -1, 0)], 1), np.stack([x, np.roll(y, -1, 0), y], 1)], 1).reshape(-1, 3, 3)
    side, _ = face(band(rows[0], rows[1]), (0, 0, 1))
    middle = side.mean(1) - c
    out = [("LampHouse", *face(side, middle - (middle @ axis)[:, None] * axis)), ("LampRim", *face(np.vstack([band(rows[1], rows[2]), band(rows[2], rows[3])]), axis))]
    tip = np.repeat((c + axis * .2)[None], 12, 0)
    p, _ = face(np.vstack([band(rows[3], rows[4]), np.stack([rows[4], np.roll(rows[4], -1, 0), tip], 1)]), axis)
    n = p - (c - axis * r)
    out.append(("LampHead", p, n / np.linalg.norm(n, axis=2, keepdims=True)))
    return out


BROW = [(7.4, 17.2), (12.4, 16.), (17., 14.7), (21.8, 13.4), (26.5, 12.1), (31.6, 10.8), (37.2, 9.5)]
HOOKS = [[(10.6, 4.4), (15.9, 3.9), (21.6, 8.8)], [(24.4, 1.9), (32., 2.5), (38.6, 7.7)]]
EYES = [(13.4, 9.3), (27.7, 6.9)]


def headlight(p, n):
    s = Sheet(p)
    edge = border(p)
    low = s.flat(edge).min(0)
    rim, side, back = pocket(edge, s, (.5, .5), (1.3, 5.))
    out = [("glass", p - s.w * .12, n), ("LampRim", *rim), ("LampHouse", *side), ("LampHouse", *back)]
    out.append(("LampRun", *bar(strip(BROW, 1.05) + low, -.8, s, -2.4)))
    out += [("LampRun", *bar(strip(q, 1.1) + low, -1.1, s, -3.4)) for q in HOOKS]
    for q in EYES:
        out += projector(np.array(q) + low, s, 2.75, (.88, -.36, .30), 2.4)
    return out


def round_corner(at):
    """The lamp on the wing goes round the corner: straight back beside the lid, so its pocket stays out of the gap, and sideways at its tip."""
    t = np.clip((at[:, :1] + 244) / 24, 0, 1)
    d = (1 - t) * [-1., -.12, .1] + t * [-.4, -.95, .1]
    return d / np.linalg.norm(d, axis=1, keepdims=True)


def tail(p, bars, floor=1.3, deep=None):
    """A red pocket with light guides standing in it. bars: (slot, line, width, how far the top lies under the old lens)."""
    s = Sheet(p, deep=deep)
    edge = border(p)
    low = s.flat(edge).min(0)
    rim, side, back = pocket(edge, s, (.35, .4), (.9, floor))
    out = [("LampDark", *rim), ("LampDark", *side), ("LampDark", *back)]
    return out + [(slot, *bar(strip(line, wide) + low, -under, s, -floor + .1)) for slot, line, wide, under in bars]


WING = [("LampTail", [(5.2, 13.2), (16.6, 12.6), (26.5, 12.6), (32.9, 12.9), (39., 12.8), (43.8, 12.2)], .7, .35),
        ("LampTail", [(3.4, 10.9), (7., 10.6), (8.1, 6.4)], 1.1, .25), ("LampTail", [(11., 9.6), (15.4, 9.2), (16.6, 5.)], 1.1, .25),
        ("LampBrake", [(7.2, 3.8), (14.6, 1.9), (20.4, 2.4), (27., 4.2), (32.6, 6.3), (37.6, 8.8)], 1.1, .3)]
LID = [("LampTail", [(3.4, 8.4), (11.6, 8.3), (21.2, 8.4), (31.4, 8.6)], .7, .35), ("LampTail", [(22.6, 6.6), (26.6, 6.6), (27.8, 3.)], 1.1, .25),
       ("LampReverse", [(8.6, 6.9), (13.1, 5.7), (19.6, 3.9)], 1.4, .35), ("LampBrake", [(20.8, 3.4), (25.6, 2.1)], .9, .3)]


def clear(m, slots, parts, deep=6.5):
    """The lining stood close behind the flat lenses and would come out in front of the new floors: it moves back behind them. Returns the corners moved."""
    from draw import inside
    c, slot, part = m["p"].mean(1), np.array(slots)[m["slot"]], np.array(parts)[m["part"]]
    here = slot == "Bay242932"
    q = m["p"][here].reshape(-1, 3).copy()
    moved = np.zeros(len(q), bool)
    for lens, floor in (((slot == "Bay27384C") & (c[:, 0] > 150), 5.), ((slot == "ruby") & (c[:, 2] > 70) & (part == "Body"), 1.3), ((slot == "ruby") & (part == "Boot"), 1.3)):
        for side in (1, -1):
            s = Sheet(m["p"][lens & (c[:, 1] * side < 0)] * [1, side, 1])
            r = q * [1, side, 1]
            f = s.flat(r)
            lift = r @ s.w - s(f) @ s.w
            k = inside(f, offset(s.flat(border(m["p"][lens & (c[:, 1] * side < 0)] * [1, side, 1])), -.4)) & (lift > -min(deep, floor + 1.)) & (lift < .5)
            r[k] -= s.w * (lift[k] + floor + 1.4)[:, None]
            q[k] = r[k] * [1, side, 1]
            moved |= k
    m["p"][here] = q.reshape(-1, 3, 3)
    return int(moved.sum())


def build(p, n, slot, part):
    """p, n: faces of the body and the boot lid on y<0. slot, part: their names. Returns the faces to take out and the new pieces."""
    c = p.mean(1)
    front = np.isin(slot, ["Bay27384C", "BayECF6FF"]) & (c[:, 0] > 150)
    red, old = (slot == "ruby") & (c[:, 2] > 70), slot == "BayFF5A4A"  # the reflectors in the bumper stay
    pieces = headlight(p[slot == "Bay27384C"], n[slot == "Bay27384C"]) + tail(p[red & (part == "Body")], WING, deep=round_corner)
    pieces += [(*q, "Boot") for q in tail(p[red & (part == "Boot")], LID)]
    return front | red | old, pieces
