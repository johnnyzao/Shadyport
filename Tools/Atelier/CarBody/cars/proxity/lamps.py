"""Headlamps and tail lamps of the van with real depth. Called by game_car.py on the half y<0, in car space.

The lens is taken out along its own drawn border, so the skin around it does not move. Slots that light up:
LampRun (with the engine on), LampHead (headlight), LampTail (tail, brighter when braking), LampBrake and LampReverse.
The high brake lamp stands on the left rear leaf and gets its slot in look.py.
"""
import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator


def face(p, out, n=None):
    """Faces that look towards out. Flat unless they bring normals."""
    p = np.asarray(p, float).reshape(-1, 3, 3).copy()
    f = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    out = np.broadcast_to(np.asarray(out, float), f.shape)
    turn = (f * out).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    if n is None:
        f[turn] *= -1
        return p, np.repeat((f / np.maximum(np.linalg.norm(f, axis=1, keepdims=True), 1e-9))[:, None], 3, 1)
    n = np.asarray(n, float).copy()
    n[turn] = n[turn][:, [0, 2, 1]]
    return p, n / np.maximum(np.linalg.norm(n, axis=2, keepdims=True), 1e-9)


def border(p):
    """Outer loop of a patch of triangles, in order."""
    key, ids = np.unique(p.reshape(-1, 3).round(2), axis=0, return_inverse=True)
    f = ids.reshape(-1, 3)
    e = f[:, [0, 1, 1, 2, 2, 0]].reshape(-1, 2)
    _, first, count = np.unique(np.sort(e, 1), axis=0, return_index=True, return_counts=True)
    go = {}
    for a, b in e[first[count == 1]].tolist():
        if a != b:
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


def quads(a, b, closed=True):
    a2, b2 = np.roll(a, -1, 0), np.roll(b, -1, 0)
    t = np.stack([np.stack([a, a2, b2], 1), np.stack([a, b2, b], 1)], 1)
    return (t if closed else t[:-1]).reshape(-1, 3, 3)


def wall(a, b, centre, inside=True):
    """Band between two loops, seen from inside the lamp, or from outside a block."""
    t = quads(a, b)
    f = np.cross(t[:, 2] - t[:, 0], t[:, 1] - t[:, 0])
    way = (f * (centre - t.mean(1))).sum() * (1 if inside else -1)  # one turn for the whole band: a twisted face at a sharp corner alone would look away
    return face(t, f if way > 0 else -f)


def clip(p, n, plan, poly):
    """The part of the lens faces inside a convex outline of the plan, with their normals. It bends exactly as the lens does."""
    poly = np.asarray(poly, float)
    turn = (poly[:, 0] * np.roll(poly[:, 1], -1) - np.roll(poly[:, 0], -1) * poly[:, 1]).sum() < 0
    poly = poly[::-1] if turn else poly
    P, N = [], []
    for tri in np.concatenate([p, n, plan], 2):
        q = list(tri)
        for a, b in zip(poly, np.roll(poly, -1, 0)):
            side = [(b[0] - a[0]) * (v[7] - a[1]) - (b[1] - a[1]) * (v[6] - a[0]) for v in q]
            new = []
            for i in range(len(q)):
                j = (i + 1) % len(q)
                if side[i] >= 0:
                    new.append(q[i])
                if side[i] * side[j] < 0:
                    new.append(q[i] + (q[j] - q[i]) * (side[i] / (side[i] - side[j])))
            q = new
            if len(q) < 3:
                break
        for i in range(1, len(q) - 1):
            t = np.array([q[0], q[i], q[i + 1]])
            if np.linalg.norm(np.cross(t[1, :3] - t[0, :3], t[2, :3] - t[0, :3])) > .01:
                P.append(t[:, :3])
                N.append(t[:, 3:6])
    return np.array(P), np.array(N)


def block(p, n, up, top, foot):
    """A solid with the shape of a piece of lens: its face and its sides."""
    edge = border(p)
    a, na = face(p + up * top, n.mean(1), n)  # its own normals: round the corner the lens looks away from up
    b, nb = wall(edge + up * top, edge + up * foot, edge.mean(0) + up * (top + foot) / 2, False)
    return np.vstack([a, b]), np.vstack([na, nb])


def rail(line, up, width, top, foot):
    """A light guide along points on the lens."""
    t = np.gradient(line, axis=0)
    side = np.cross(t, up)
    side *= width / 2 / np.linalg.norm(side, axis=1, keepdims=True)
    rows = [line - side + up * foot, line - side * .8 + up * top, line + side * .8 + up * top, line + side + up * foot]
    middle = line.mean(0)
    out = [face(quads(a, b, False), way) for a, b, way in ((rows[0], rows[1], -side.mean(0)), (rows[1], rows[2], up), (rows[2], rows[3], side.mean(0)))]
    for k in (0, -1):
        q = np.array([r[k] for r in rows])
        out.append(face(np.array([q[[0, 1, 2]], q[[0, 2, 3]]]), line[k] - middle))
    return np.vstack([o[0] for o in out]), np.vstack([o[1] for o in out])


def tube(centre, axis, rings, sides):
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    u = np.cross(axis, (0, 0, 1.))
    u /= np.linalg.norm(u)
    v = np.cross(axis, u)
    a = 2 * np.pi * (np.arange(sides) + .5) / sides
    return [centre + axis * x + r * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * v) for x, r in rings], axis


# (y, z) seen from the front, the same lines as the drawn lamp of the full car
GUIDES = (np.array([(53.4, 90), (56, 90), (58.4, 90.3), (59.9, 91.2), (61, 93), (62.6, 96)]), np.array([(65.4, 90.8), (72, 91.8), (75.4, 92.6), (77.2, 94), (78, 96), (78.6, 99.4)]))
AHEAD = np.array([.83, -.45, .33]) / np.linalg.norm([.83, -.45, .33])
STRIP = np.array([(65.6, 87.2), (70.8, 88.4), (76, 89.6)])
BARRELS = ((55.6, 93.4, 2.0), (69.6, 95.9, 2.5))  # projectors behind the guides: place and radius


def headlamp(p, n):
    out = []
    up = AHEAD  # the housing sinks backwards more than sideways, or its inner end slips behind the bonnet skin
    pts = p.reshape(-1, 3)
    lin, near = LinearNDInterpolator(pts[:, 1:], pts[:, 0]), NearestNDInterpolator(pts[:, 1:], pts[:, 0])

    def sheet(q):
        q = np.atleast_2d(q) * [-1, 1]
        x = lin(q)
        return np.c_[np.where(np.isfinite(x), x, near(q)), q]
    edge = border(p)
    middle = edge.mean(0)
    out.append(("glass", p - up * .1, n))
    lip = middle + (edge - middle) * .965 - up * .7
    sunk = lambda q: middle + (q - middle) * .79 - up * 4.2
    out.append(("LampRim", *wall(edge, lip, middle - up)))
    out.append(("LampHouse", *wall(lip, sunk(edge), middle - up * 2)))
    out.append(("LampHouse", *face(sunk(p), up)))
    for g in GUIDES:
        out.append(("LampRun", *rail(sheet(g), up, 1.15, -1.0, -3.4)))
    out.append(("LampHead", *rail(sheet(STRIP), up, 1.9, -1.2, -3.4)))
    for y, z, r in BARRELS:
        seat = sheet((y, z))[0] - up * 4.2
        rings, axis = tube(seat, (.86, -.42, .16), [(-1.6, r), (1.5, r), (1.7, r * .84), (1.2, r * .76), (1.75, r * .5)], 12)
        c = seat + axis
        out.append(("LampHouse", *wall(rings[0], rings[1], c, False)))
        out.append(("LampRim", *face(quads(rings[1], rings[2]), axis)))
        out.append(("LampRim", *wall(rings[2], rings[3], seat + axis * 1.5)))
        tip = np.repeat((seat + axis * 1.95)[None], 12, 0)
        lens, flat = face(np.vstack([quads(rings[3], rings[4]), np.stack([rings[4], np.roll(rings[4], -1, 0), tip], 1)]), axis)
        way = lens - (seat - axis * r)
        out.append(("LampHead", lens, way / np.linalg.norm(way, axis=2, keepdims=True)))
    return out


# blocks of the tail lamp: slot, from and to round the corner (0 the inner edge, 1 the front edge on the side), from and to in height
TAIL = (("LampTail", .60, .96, 80, 118.6), ("LampBrake", .09, .565, 106.6, 118.6), ("LampReverse", .13, .53, 94.8, 105.4), ("LampTail", .09, .565, 80, 93.6))


def taillamp(p, n):
    """A dark pocket with blocks that bend round the corner like the old lens."""
    out = []
    up = np.array([-.97, -.243, 0])  # mostly backwards: sideways the pocket would come out in the frame of the rear doors
    edge = border(p)
    middle = edge.mean(0)
    sunk = lambda q: middle + (q - middle) * [1, .90, .955] - up * 1.3  # the flange of the door opening stands 1.1 cm behind the edge
    out.append(("LampDark", *wall(edge, sunk(edge), middle - up)))
    out.append(("LampDark", *face(sunk(p), n.mean(1))))  # bends with the lens: a flat floor leaves a slit at the outline of the corner
    t = np.array([.55, -.83, 0])
    if (edge @ t)[edge[:, 0].argmax()] < (edge @ t)[edge[:, 0].argmin()]:
        t = -t
    u = p @ t
    lo, hi = u.min(), u.max()
    plan = np.stack([(u - lo) / (hi - lo), p[..., 2]], 2)
    for slot, a, b, low, high in TAIL:
        c, k = (.02, .7)
        shape = [(a + c, low), (b - c, low), (b, low + k), (b, high - k), (b - c, high), (a + c, high), (a, high - k), (a, low + k)]
        out.append((slot, *block(*clip(p, n, plan, shape), up, -.25, -1.35)))
    return out


def build(p, n, slot):
    """p, n: faces of the body on y<0. slot: their names. Returns the faces to take out and the new pieces."""
    c = p.mean(1)
    front = (slot == "Bay27384C") & (c[:, 0] > 150)
    bright = (slot == "BayECF6FF") & (c[:, 0] > 150) | (slot == "BayD8DFE4") & (c[:, 0] > 200) & (c[:, 1] < -60)
    red = (slot == "ruby") & (c[:, 0] < -205)
    marks = (slot == "Bay3C0A10") | (slot == "BayD8DFE4") & (c[:, 0] < -219) & (c[:, 1] < -65)
    return front | bright | red | marks, headlamp(p[front], n[front]) + taillamp(p[red], n[red])
