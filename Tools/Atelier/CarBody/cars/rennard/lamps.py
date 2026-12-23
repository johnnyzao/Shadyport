"""Headlights and tail lights of the Rennard with real depth. Called by game_car.py on the half y<0, in car space.

The round lens and the smoked band of the tail are taken out along their own drawn borders, so the skin around them does not move.
LampRun: the four points round the projector and the line in the front intake. LampHead: the projector. LampTail: the bar across the
tail and the outer end of the cluster. LampBrake: the strip under the bar. LampReverse: the inner end of the cluster.
The third brake light swings with the engine cover, where the game sends no lamp switch: it stays a red lens.
"""
import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator

PROJECTOR = (171.0, -69.4)
POINTS = ((164.4, -64.6), (163.6, -74.6), (178.4, -63.4), (177.2, -73.6))


def face(p, out):
    """Flat faces that look towards out."""
    p = np.array(p, float).reshape(-1, 3, 3)
    n = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    out = np.broadcast_to(np.asarray(out, float), n.shape)
    turn = (n * out).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    n[turn] *= -1
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    return p, np.repeat(n[:, None], 3, 1)


def welded(p):
    key, ids = np.unique(p.reshape(-1, 3).round(2), axis=0, return_inverse=True)
    return key, ids.reshape(-1, 3)


def open_edges(f):
    """Edges with one face only, and that face."""
    e = f[:, [0, 1, 1, 2, 2, 0]].reshape(-1, 2)
    _, first, count = np.unique(np.sort(e, 1), axis=0, return_index=True, return_counts=True)
    k = first[count == 1]
    return e[k], k // 3


def border(p):
    """Outer loop of a patch of triangles, in order."""
    key, f = welded(p)
    go = {}
    for a, b in open_edges(f)[0].tolist():
        go.setdefault(a, []).append(b)
        go.setdefault(b, []).append(a)
    loop, before = [next(iter(go))], None
    while True:
        after = [x for x in go[loop[-1]] if x != before]
        if not after or after[0] == loop[0]:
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
    return face(t, (centre - t.mean(1)) * (1 if inside else -1))


def bar(q, lift, sheet, down):
    """Raised solid from a flat outline: top and sides."""
    top, foot = sheet(q, lift), sheet(q, down)
    p1, n1 = face(top[ears(q)], (sheet(q, lift + 1) - top).mean(0))
    p2, n2 = wall(top, foot, top.mean(0) * .5 + foot.mean(0) * .5, False)
    return np.vstack([p1, p2]), np.vstack([n1, n2])


def tube(centre, axis, rings, sides):
    u = np.cross(axis, (0, 1., 0))
    u /= np.linalg.norm(u)
    v = np.cross(axis, u)
    a = 2 * np.pi * (np.arange(sides) + .5) / sides
    return [centre + axis * x + r * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * v) for x, r in rings]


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


def between(a, b):
    a2, b2 = np.roll(a, -1, 0), np.roll(b, -1, 0)
    return np.stack([np.stack([a, a2, b2], 1), np.stack([a, b2, b], 1)], 1).reshape(-1, 3, 3)


def headlight(p, n):
    out = []
    edge = border(p)
    pts = p.reshape(-1, 3)
    lin, near = LinearNDInterpolator(pts[:, :2], pts[:, 2]), NearestNDInterpolator(pts[:, :2], pts[:, 2])
    up = n.reshape(-1, 3).mean(0)
    up /= np.linalg.norm(up)

    def sheet(q, lift):
        """Points over the plan, lift centimetres above (or under) the old lens."""
        z = lin(q[:, 0], q[:, 1])
        return np.c_[q, np.where(np.isfinite(z), z, near(q[:, 0], q[:, 1]))] + up * lift
    out.append(("glass", p - up * .12, n))
    plan = edge[:, :2]
    middle = edge.mean(0) - up * 2
    lip, floor = sheet(offset(plan, .9), -.7), sheet(offset(plan, 2.2), -5.4)
    out.append(("LampRim", *wall(edge, lip, middle)))
    out.append(("LampHouse", *wall(lip, floor, middle)))
    out.append(("LampHouse", *face(floor[ears(floor[:, :2])], up)))
    axis = up + [.45, 0, 0]
    axis /= np.linalg.norm(axis)
    # projector in the middle: a barrel with a bright ring round its lens
    seat = sheet(np.array([PROJECTOR]), -5.)[0]
    S = 14
    r = tube(seat, axis, [(-1, 4.9), (2.5, 4.9), (2.9, 4.5), (2.3, 3.9), (2.9, 2.7), (3.2, 1.3)], S)
    c = seat + axis
    out.append(("LampHouse", *wall(r[0], r[1], c, False)))
    out.append(("LampRim", *wall(r[1], r[2], c - axis * 3, False)))
    out.append(("LampRim", *face(between(r[2], r[3]), axis)))
    tip = np.repeat((seat + axis * 3.35)[None], S, 0)
    q, _ = face(np.vstack([between(r[3], r[4]), between(r[4], r[5]), np.stack([r[5], np.roll(r[5], -1, 0), tip], 1)]), axis)
    way = q - (seat - axis * 3.4)
    out.append(("LampHead", q, way / np.linalg.norm(way, axis=2, keepdims=True)))
    # the four points of the day light, small pads that lean towards the projector
    a = np.radians(np.arange(8) * 45 + 22.5)
    for x, y in POINTS:
        d = np.subtract(PROJECTOR, (x, y)) / np.linalg.norm(np.subtract(PROJECTOR, (x, y)))
        pad = np.c_[np.cos(a) * 2.3, np.sin(a) * 1.9] @ np.array([[-d[1], d[0]], d]) + [x, y]
        rim = offset(pad, -.45)
        out.append(("LampHouse", *bar(rim, -2., sheet, -5.)))
        out.append(("LampRun", *bar(pad, -1.4, sheet, -2.1)))
    return out


def strip(sheet, ys, low, high, near, far):
    """Light strip behind the smoked cover: follows it at near cm and is deep to far cm."""
    R = []
    for y in ys:
        lo, hi = low(y), high(y)
        R.append([sheet(y, lo, far), sheet(y, lo, near), sheet(y, hi, near), sheet(y, hi, far)])
    R = np.array(R)
    c = (R[:-1].mean(1) + R[1:].mean(1)) / 2
    out = []
    for k in range(3):
        a, b, d, e = R[:-1, k], R[1:, k], R[1:, k + 1], R[:-1, k + 1]
        for t in (np.stack([a, b, d], 1), np.stack([a, d, e], 1)):
            out.append(face(t, t.mean(1) - c))
    for r, other in ((R[0], R[1]), (R[-1], R[-2])):
        out.append(face(r[[[0, 1, 2], [0, 2, 3]]], r.mean(0) - other.mean(0)))
    return np.vstack([o[0] for o in out]), np.vstack([o[1] for o in out])


def taillight(p, n, deep=2.6):
    """The smoked band becomes a clear cover over a dark box that follows it round the corner."""
    out = [("glass", p - n * .12, n)]
    key, f = welded(p)
    way = np.stack([np.bincount(f.ravel(), n[..., k].ravel(), len(key)) for k in range(3)], 1)
    way /= np.linalg.norm(way, axis=1, keepdims=True)
    way[abs(key[:, 1]) < .1, 1] = 0
    back = key - way * deep
    out.append(("LampDark", back[f], way[f]))
    e, owner = open_edges(f)
    ok = abs(key[e][..., 1]).max(1) > .1  # the two halves meet in the middle
    e, owner = e[ok], owner[ok]
    a, b = e.T
    t = np.stack([np.stack([key[a], key[b], back[b]], 1), np.stack([key[a], back[b], back[a]], 1)], 1).reshape(-1, 3, 3)
    out.append(("LampDark", *face(t, np.repeat(key[f[owner]].mean(1) - key[e].mean(1), 2, 0))))
    # position on the band from the way round the tail and the height
    turn = np.unwrap(np.arctan2(key[:, 1], -120 - key[:, 0]))
    spots, ways = NearestNDInterpolator(np.c_[turn * 100, key[:, 2]], key), LinearNDInterpolator(np.c_[turn * 100, key[:, 2]], np.c_[key, way])

    def sheet(t, z, under):
        v = ways(t, z)[0] if np.ndim(ways(t, z)) == 2 else ways(t, z)
        if not np.isfinite(v).all():
            q = spots(t, z).reshape(3)
            v = np.r_[q, way[np.linalg.norm(key - q, axis=1).argmin()]]
        return v[:3] - v[3:] * under
    angle = lambda y: np.interp(y, *np.array(sorted(zip(-key[:, 1], turn * 100))).T)
    lo = lambda t: key[abs(turn * 100 - t) < 6, 2].min()
    cluster = lambda y0, y1, k: np.linspace(angle(y0), angle(y1), k)
    line = lambda a, b: (lambda t: lo_line(t) + a, lambda t: lo_line(t) + b)
    grid = np.linspace(angle(46), angle(82), 12)
    lows = np.array([lo(t) for t in grid])
    lo_line = lambda t: np.interp(t, grid, np.convolve(np.pad(lows, 1, "edge"), [.25, .5, .25], "valid"))
    out.append(("LampBrake", *strip(sheet, cluster(51, 80, 9), *line(3.9, 5.4), .9, deep)))
    out.append(("LampReverse", *strip(sheet, cluster(51, 64, 5), *line(1.3, 2.8), .9, deep)))
    out.append(("LampTail", *strip(sheet, cluster(65.5, 80, 5), *line(1.3, 2.8), .9, deep)))
    return out


def build(p, n, slot):
    """p, n: faces of the body on y<0. slot: their names. Returns the faces to take out and the new pieces."""
    c = p.mean(1)
    front = (c[:, 0] > 150) & (c[:, 1] > -84) & (c[:, 2] > 52)
    lens = front & (slot == "Bay343B43")
    solids = front & np.isin(slot, ["Bay8B98A6", "Bay14181D", "BayECF6FF"])
    line = (slot == "BayD8DFE4") & (c[:, 0] > 0)
    amber = slot == "amber"  # drawn in the texture of its lens
    band = slot == "Bay22151A"
    across = (slot == "ruby") & (c[:, 2] > 60)
    pieces = headlight(p[lens], n[lens]) + [("LampRun", p[line], n[line])] + taillight(p[band], n[band]) + [("LampTail", p[across], n[across])]
    # the lining that lay against the back of the old headlamp would now hang behind its clear cover
    from scipy.spatial import cKDTree
    backing = slot == "Bay242932"
    backing[backing] = (cKDTree(p[lens].reshape(-1, 3)).query(p[backing])[0] < .4).all(1)
    print("backing of the headlamps", int(backing.sum()))
    return lens | solids | line | amber | band | across | backing, pieces
