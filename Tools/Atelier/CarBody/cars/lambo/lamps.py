"""Headlights and tail lights of the Lambo with real depth. Called by game_car.py on the half y<0, in car space.

The flat lens is taken out along its own drawn border, so the skin around it does not move. Slots that light up:
LampRun (with the engine on), LampHead (headlight), LampTail (tail, brighter when braking), LampBrake and LampReverse.
"""
import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator

from car import LED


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
    way = (centre - t.mean(1)) * (1 if inside else -1)
    return face(t, way)


def bar(q, lift, sheet, down):
    """Raised solid from a flat outline: top and sides."""
    top, foot = sheet(q, lift), sheet(q, down)
    way = np.array(sheet(q, lift + 1) - top).mean(0)
    p1, n1 = face(top[ears(q)], way)
    p2, n2 = wall(top, foot, top.mean(0) * .5 + foot.mean(0) * .5, False)
    return np.vstack([p1, p2]), np.vstack([n1, n2])


def tube(centre, axis, rings, sides):
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    u = np.cross(axis, (0, 1., 0))
    u /= np.linalg.norm(u)
    v = np.cross(axis, u)
    a = 2 * np.pi * (np.arange(sides) + .5) / sides
    return [centre + axis * x + r * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * v) for x, r in rings], axis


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


def thin(loop, step=2.2):
    """Same corners, fewer points on the soft bends."""
    keep = [0]
    for i in range(1, len(loop)):
        a, b = loop[i] - loop[keep[-1]], loop[(i + 1) % len(loop)] - loop[i]
        c = (a @ b) / max(np.linalg.norm(a) * np.linalg.norm(b), 1e-9)
        if np.linalg.norm(a) > step * 3 or np.arccos(np.clip(c, -1, 1)) > .22 and np.linalg.norm(a) > .5:
            keep.append(i)
    return loop[keep]


def headlight(lens_p, lens_n):
    out = []
    edge = border(lens_p)
    pts = lens_p.reshape(-1, 3)
    lin, near = LinearNDInterpolator(pts[:, :2], pts[:, 2]), NearestNDInterpolator(pts[:, :2], pts[:, 2])

    def sheet(q, lift):
        """Points over the plan, lift centimetres above (or under) the old lens."""
        z = lin(q[:, 0], q[:, 1])
        z = np.where(np.isfinite(z), z, near(q[:, 0], q[:, 1]))
        return np.c_[q, z] + up * lift
    up = lens_n.reshape(-1, 3).mean(0)
    up /= np.linalg.norm(up)
    out.append(("glass", lens_p - up * .12, lens_n))
    plan = edge[:, :2]
    small = thin(edge)
    lip, floor = sheet(offset(small[:, :2], .55), -.5), sheet(offset(small[:, :2], 1.5), -5.2)
    low = floor.mean(0)
    # flat floor, tilted like the lens but level across, so the reflector reads as a dish
    floor[:, 2] = low[2] + .55 * (floor[:, 2] - low[2])
    middle = edge.mean(0) - up * 2
    # the first band starts on the real border, point by point, so nothing opens beside the skin
    near_lip = sheet(offset(plan, .55), -.5)
    out.append(("LampRim", *wall(edge, near_lip, middle)))
    out.append(("LampHouse", *wall(lip, floor, middle)))
    out.append(("LampHouse", *face(floor[ears(floor[:, :2])], up)))
    led = np.c_[LED[:, 0], -LED[:, 1]]
    out.append(("LampRun", *bar(led, -1.1, sheet, -2.6)))
    # projector: a barrel that looks ahead, with a bright ring and a lens
    seat = np.array([178.6, -61.6, 0])
    seat[2] = float(sheet(seat[None, :2], -4.6)[0, 2])
    rings, axis = tube(seat, (.80, -.08, .60), [(-3.2, 2.9), (1.6, 2.9), (2.0, 2.6), (1.5, 2.2), (1.9, 1.5), (2.15, .75)], 12)
    c = seat + axis
    out.append(("LampHouse", *wall(rings[0], rings[1], c, False)))
    out.append(("LampRim", *wall(rings[1], rings[2], c - axis * 3, False)))
    out.append(("LampRim", *face(np.stack([np.stack([rings[2], np.roll(rings[2], -1, 0), np.roll(rings[3], -1, 0)], 1), np.stack([rings[2], np.roll(rings[3], -1, 0), rings[3]], 1)], 1), axis)))
    tip = seat + axis * 2.25
    dome = [np.stack([np.stack([a, np.roll(a, -1, 0), np.roll(b, -1, 0)], 1), np.stack([a, np.roll(b, -1, 0), b], 1)], 1).reshape(-1, 3, 3) for a, b in zip(rings[3:], rings[4:])]
    dome.append(np.stack([rings[5], np.roll(rings[5], -1, 0), np.repeat(tip[None], 12, 0)], 1))
    p, n = face(np.vstack(dome), axis)
    r = p - (seat - axis * 2.2)
    out.append(("LampHead", p, r / np.linalg.norm(r, axis=2, keepdims=True)))
    # three dark blades behind the light guide
    for k in range(2):
        a, b = np.array([171.5 + 3.2 * k, -73.2 + 1.7 * k]), np.array([175.2 + 3.2 * k, -67.8 + 1.7 * k])
        t = (b - a) / np.linalg.norm(b - a)
        s = np.array([-t[1], t[0]]) * .35
        out.append(("LampHouse", *bar(np.array([a - s, b - s, b + s, a + s]), -2.8, sheet, -4.8)))
    return out


def taillight(p, inner):
    """A pocket in the rear face with light bars that stand in it."""
    out = []
    edge = border(p)
    fit = np.linalg.lstsq(np.c_[edge[:, 1:], np.ones(len(edge))], edge[:, 0], rcond=None)[0]

    def sheet(q, lift):
        return np.c_[q @ fit[:2] + fit[2] - lift, q]
    back = sheet(offset(edge[:, 1:], .5), -2.6)
    middle = edge.mean(0) + [1.2, 0, 0]
    out.append(("LampRim", *wall(edge, back, middle)))
    out.append(("LampDark", *face(back[ears(back[:, 1:])], (-1, 0, 0))))
    lo, hi = edge[:, 1:].min(0), edge[:, 1:].max(0)
    if inner:
        q = offset(edge[:, 1:], .55)
        out.append(("LampBrake", *bar(q, -.5, sheet, -2.6)))
        return out
    # chevrons that point outwards, cut to the height of the lamp
    from draw import inside
    wide = hi[0] - lo[0]
    for k in range(4):
        y = hi[0] - wide * (.27 + .19 * k)
        ring = offset(edge[:, 1:], .45)

        def reach(at, way):
            """Furthest point of an arm that still stands inside the lamp."""
            t = np.linspace(0, 1, 60)[:, None] * [2.6, 2.7 * way] + at
            t = t[inside(t, ring)]
            return t[-1] if len(t) else at
        column = np.c_[np.full(80, y), np.linspace(lo[1], hi[1], 80)]
        column = column[inside(column, ring)]
        tip = column.mean(0)
        w = np.array([1.35, 0])
        up, dn = reach(tip + w, 1) - w, reach(tip + w, -1) - w
        arm = np.array([tip, up, up + w, tip + w, dn + w, dn])
        out.append(("LampReverse" if k == 0 else "LampTail", *bar(arm, -.35, sheet, -2.6)))
    return out


def build(p, n, slot):
    """p, n: faces of the body on y<0. slot: their names. Returns the faces to take out and the new pieces."""
    c = p.mean(1)
    front = np.isin(slot, ["Bay27384C", "BayECF6FF"]) & (c[:, 0] > 150) & (n.sum(1)[:, 2] > 0)
    hidden = np.isin(slot, ["Bay27384C", "BayECF6FF"]) & (c[:, 0] > 150)
    pieces = headlight(p[front], n[front])
    rear = (slot == "ruby") & (c[:, 0] < -190)
    outer = abs(c[:, 1]) > 45
    pieces += taillight(p[rear & outer], False) + taillight(p[rear & ~outer], True)
    return hidden | rear, pieces
