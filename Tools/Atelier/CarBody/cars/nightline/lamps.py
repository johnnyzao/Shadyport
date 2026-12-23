"""Headlights and round tail lights of the Nightline with real depth. Called by game_car.py on the half y<0, in car space.

Each flat lens is taken out along its own drawn border, so the skin around it does not move. Slots that light up:
LampRun (rings, with the engine on), LampHead (the two projectors), LampTail (tail rings), LampBrake (middle of the big round ones) and LampReverse (bumper).
Amber does not light: there are no indicators in the game.
"""
import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator

OLD = "BayD9772B"  # on the approved car
AMBER = "LampAmber"  # a lamp by name only, so the far levels keep its shape


def face(p, out):
    """Flat faces that look towards out."""
    p = np.asarray(p, float).reshape(-1, 3, 3)
    n = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    good = np.linalg.norm(n, axis=1) > 1e-6
    out = np.broadcast_to(np.asarray(out, float), n.shape)[good]
    p, n = p[good], n[good]
    turn = (n * out).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    n[turn] *= -1
    n /= np.linalg.norm(n, axis=1, keepdims=True)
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
    assert len(loop) == len(go), "the border is not one loop"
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


def band(a, b):
    """Faces between two loops of the same length."""
    a2, b2 = np.roll(a, -1, 0), np.roll(b, -1, 0)
    return np.stack([np.stack([a, a2, b2], 1), np.stack([a, b2, b], 1)], 1).reshape(-1, 3, 3)


def wall(a, b, centre, inside=True):
    """Band between two loops, seen from inside the lamp, or from outside a bar."""
    t = band(a, b)
    return face(t, (centre - t.mean(1)) * (1 if inside else -1))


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


def thin(loop, step=2.2):
    """Same corners, fewer points on the soft bends."""
    keep = [0]
    for i in range(1, len(loop)):
        a, b = loop[i] - loop[keep[-1]], loop[(i + 1) % len(loop)] - loop[i]
        c = (a @ b) / max(np.linalg.norm(a) * np.linalg.norm(b), 1e-9)
        if np.linalg.norm(a) > step * 3 or np.arccos(np.clip(c, -1, 1)) > .22 and np.linalg.norm(a) > .5:
            keep.append(i)
    return loop[keep]


def bar(q, lift, sheet, down):
    """Raised solid from a flat outline: top and sides."""
    top, foot = sheet(q, lift), sheet(q, down)
    way = np.array(sheet(q, lift + 1) - top).mean(0)
    p1, n1 = face(top[ears(q)], way)
    p2, n2 = wall(top, foot, top.mean(0) * .5 + foot.mean(0) * .5, False)
    return np.vstack([p1, p2]), np.vstack([n1, n2])


def turned(profile, centre, axis, sides, way):
    """Soft turned skin: profile of (radius, along the axis). way: the side to look at, (outwards, along)."""
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    u = np.cross(axis, (0, 0, 1.))
    u /= np.linalg.norm(u)
    v = np.cross(axis, u)
    a = 2 * np.pi * np.arange(sides) / sides
    spin = np.cos(a)[:, None] * u + np.sin(a)[:, None] * v
    pr = np.asarray(profile, float)
    P, N = [], []
    slope = np.diff(pr, axis=0)
    tilt = np.c_[slope[:, 1], -slope[:, 0]]
    tilt /= np.linalg.norm(tilt, axis=1, keepdims=True)
    tilt *= np.where(tilt @ np.asarray(way, float) < 0, -1, 1)[:, None]
    soft = np.array([tilt[max(i - 1, 0)] + tilt[min(i, len(tilt) - 1)] for i in range(len(pr))])
    soft /= np.linalg.norm(soft, axis=1, keepdims=True)
    points = [centre + axis * h + r * spin for r, h in pr]
    ways = [axis * h + r * spin for r, h in soft]
    for i in range(len(pr) - 1):
        p, n = band(points[i], points[i + 1]), band(ways[i], ways[i + 1])
        ok = np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) > 1e-6
        P.append(p[ok])
        N.append(n[ok])
    return np.vstack(P), np.vstack(N)


# two units, as (y, z, radius) of the approved rings
UNITS = ((-46.4, 63.6, 3.5), (-61.0, 64.6, 4.2))
CORNER = np.array([(-72.2, 70.4), (-74.4, 68.6), (-75.1, 65.2), (-74.2, 62.6), (-71.6, 61.2)])


def headlight(lens_p, lens_n):
    out = []
    edge = border(lens_p)
    pts = lens_p.reshape(-1, 3)
    lin, near = LinearNDInterpolator(pts[:, 1:], pts[:, 0]), NearestNDInterpolator(pts[:, 1:], pts[:, 0])
    up = lens_n.reshape(-1, 3).mean(0)
    up /= np.linalg.norm(up)

    def sheet(q, lift):
        """Points over the front view, lift centimetres above (or under) the old lens."""
        q = np.asarray(q, float)
        x = lin(q[:, 0], q[:, 1])
        x = np.where(np.isfinite(x), x, near(q[:, 0], q[:, 1]))
        return np.c_[x, q] + up * lift
    out.append(("glass", lens_p - up * .12, lens_n))
    small = thin(edge)
    lip, floor = sheet(offset(small[:, 1:], .55), -.5), sheet(offset(small[:, 1:], 1.2), -7.)
    middle = edge.mean(0) - up * 3
    # the first band starts on the real border, point by point, so nothing opens beside the skin
    out.append(("LampRim", *wall(edge, sheet(offset(edge[:, 1:], .55), -.5), middle)))
    out.append(("LampHouse", *wall(lip, floor, middle)))
    out.append(("LampHouse", *face(floor[ears(floor[:, 1:])], up)))
    axis = np.array([.985, -.17, .02])
    for y, z, r in UNITS:
        # the lens falls away outwards: the ring stands under its lowest point
        a = 2 * np.pi * np.arange(16) / 16
        x = (sheet(np.c_[y + r * np.cos(a), z + r * np.sin(a)], -.9)[:, 0] + (.17 / .985) * r * np.cos(a)).min() - .1
        c = np.array([x, y, z])
        out.append(("LampHouse", *turned([(r, -7.5), (r, 0)], c, axis, 16, (1, 0))))
        out.append(("LampRun", *turned([(r, 0), (r - .3, .3), (r - .75, .1)], c, axis, 16, (0, 1))))
        out.append(("LampRim", *turned([(r - .75, .1), (r * .66, -1.7), (r * .56, -2.2)], c, axis, 16, (-1, .6))))
        out.append(("LampHead", *turned([(r * .56, -2.2), (r * .42, -1.45), (r * .22, -1.05), (0, -.95)], c, axis, 16, (.2, 1))))
    # dark step between the two units
    out.append(("LampHouse", *bar(np.array([(-52.6, 60.4), (-53.8, 60.4), (-54.4, 69.6), (-53.2, 69.4)]), -2.6, sheet, -7.)))
    # amber guide in the corner
    d = np.gradient(CORNER, axis=0)
    d /= np.linalg.norm(d, axis=1, keepdims=True)
    side = np.c_[-d[:, 1], d[:, 0]] * .7
    out.append((AMBER, *bar(np.vstack([CORNER + side, (CORNER - side)[::-1]]), -1.0, sheet, -4.)))
    return out


def pocket(p):
    """Border of a flat patch in the rear, and a function for points behind it."""
    edge = border(p)
    pts = p.reshape(-1, 3)
    fit = np.linalg.lstsq(np.c_[pts[:, 1:], np.ones(len(pts))], pts[:, 0], rcond=None)[0]
    return edge, lambda q, lift: np.c_[np.asarray(q) @ fit[:2] + fit[2] - lift, q], np.array([-1, fit[0], fit[1]])


def tail_round(p, big):
    """Red ring, dark groove and a round middle: red and braking in the big one, amber in the small one."""
    out = []
    edge, sheet, axis = pocket(p)
    q = edge[:, 1:]
    m = (q.max(0) + q.min(0)) / 2
    r = float(np.linalg.norm(q - m, axis=1).mean())
    c = sheet(m[None], 0)[0]
    deep = m + (q - m) * (r - .55) / r
    out.append(("LampRim", *wall(edge, sheet(deep, -1.4), c + axis * 6)))
    s, i = (28, 5.5) if big else (22, 3.75)
    ring = [(r - .6, -1.45), (r - .8, -.3), ((r + i) / 2 + .4, .25), (i + .85, -.15), (i + .6, -1.5)]
    out.append(("LampTail", *turned(ring, c, axis, s, (0, 1))))
    back = sheet(deep, -1.4)
    out.append(("LampDark", *face(back[ears(back[:, 1:])], axis)))
    out.append(("LampBrake" if big else AMBER, *turned([(i, -1.45), (i - .15, -.45), (i * .66, .2), (i * .3, .5), (0, .55)] if big else [(i, -1.45), (i - .15, -.45), (i * .58, .3), (0, .55)], c, axis, s, (.3, 1))))
    return out


def bumper(p):
    """Small lamp of the bumper: white for reverse beside the plate, red outside."""
    out = []
    edge, sheet, axis = pocket(p)
    q = edge[:, 1:]
    out.append(("LampRim", *wall(edge, sheet(offset(q, .35), -1.5), edge.mean(0) + axis * 6)))
    back = sheet(offset(q, .3), -1.5)
    out.append(("LampDark", *face(back[ears(back[:, 1:])], axis)))
    lo, hi = q.min(0) + .55, q.max(0) - .55
    cut = hi[0] - .36 * (hi[0] - lo[0])
    for slot, a, b in (("LampReverse", cut + .15, hi[0]), ("LampTail", lo[0], cut - .15)):
        w = .5
        box = np.array([(a + w, lo[1]), (b - w, lo[1]), (b, lo[1] + w), (b, hi[1] - w), (b - w, hi[1]), (a + w, hi[1]), (a, hi[1] - w), (a, lo[1] + w)])
        out.append((slot, *bar(box, -.35, sheet, -1.5)))
    return out


def build(p, n, slot):
    """p, n: faces of the body on y<0. slot: their names. Returns the faces to take out and the new pieces."""
    c = p.mean(1)
    lens = slot == "Bay27384C"
    # what stood on the old lens: rings, discs and the amber guide
    old = np.isin(slot, ["Bay7C828A", "BayECF6FF", OLD]) & (c[:, 0] > 190) & (c[:, 2] > 56)
    rear = c[:, 0] < -205
    red = (slot == "ruby") & rear
    old |= np.isin(slot, ["Bay3C0A10", "BayFF5A4A", OLD]) & rear
    y = abs(c[:, 1])
    pieces = headlight(p[lens], n[lens])
    pieces += tail_round(p[red & (y > 55)], True) + tail_round(p[red & (y > 38) & (y < 55)], False) + bumper(p[red & (y < 38)])
    return lens | old | red, pieces
