"""Lamps of the Auroch with real depth. Called by game_car.py on the half y<0, in car space.

The flat lens is taken out along its own drawn border, so the skin around it does not move. The light guides keep their drawn outlines:
the lying Y in front, and behind the red bar that crosses from the tailgate to the corner and forks there. The strip in the bumper brakes.
"""
import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator


HEAD, TAIL = 3.9, 1.07  # cm from the old lens to the floor of the pocket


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


class Sheet:
    """The old lens as a height over its own plane: q in (across, up) centimetres, lift out of the car."""

    def __init__(self, p, way=None):
        n = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0]).sum(0) if way is None else np.asarray(way, float)
        if n @ (p.reshape(-1, 3).mean(0) - (0, 0, 60)) < 0:
            n = -n
        self.w = n / np.linalg.norm(n)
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
        h = np.where(np.isfinite(h), h, self.near(q)) + lift
        return q[:, :1] * self.u + q[:, 1:] * self.v + h[:, None] * self.w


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


def pocket(edge, sheet, lip, floor, lens=None):
    """Rim that starts on the real border, point by point, and a dark floor behind. lip, floor: (inwards, depth). The depth of the floor may depend on the place.
    With the faces of the old lens the floor keeps its bend: a flat one lets the eye pass under the light guide where the lamp goes round a corner."""
    q = sheet.flat(edge)
    near = sheet(offset(q, lip[0]), -lip[1])
    foot = offset(q, floor[0])
    a, b = near, sheet(foot, -(floor[1](foot) if callable(floor[1]) else floor[1]))
    middle = edge.mean(0) + sheet.w * 3
    if lens is None:
        return wall(edge, near, middle), wall(a, b, middle), face(b[ears(sheet.flat(b))], sheet.w)
    far = np.linalg.norm(lens.reshape(-1, 1, 3) - edge, axis=2)
    bed = np.where(far.min(1)[:, None] < .02, b[far.argmin(1)], lens.reshape(-1, 3) - sheet.w * floor[1]).reshape(-1, 3, 3)
    out = np.cross(lens[:, 2] - lens[:, 0], lens[:, 1] - lens[:, 0])
    out *= np.sign(out.sum(0) @ sheet.w)
    area = np.linalg.norm(np.cross(bed[:, 2] - bed[:, 0], bed[:, 1] - bed[:, 0]), axis=1)
    return wall(edge, near, middle), wall(a, b, middle), face(bed[area > .01], out[area > .01])


def projector(at, sheet, r, deep, high):
    """A barrel that looks out, with a bright ring and a lens. at in the plane of the sheet."""
    a = 2 * np.pi * (np.arange(10) + .5) / 10
    base = sheet(np.array([at]), 0)[0]
    ring = lambda k, h: base + k * (np.cos(a)[:, None] * sheet.u + np.sin(a)[:, None] * sheet.v) + h * sheet.w
    rows = [ring(r, -deep), ring(r, -high - .3), ring(r - .3, -high), ring(r - .7, -high - .5), ring(r * .5, -high - .1)]
    band = lambda x, y: np.stack([np.stack([x, np.roll(x, -1, 0), np.roll(y, -1, 0)], 1), np.stack([x, np.roll(y, -1, 0), y], 1)], 1).reshape(-1, 3, 3)
    out = [("LampHouse", *wall(rows[0], rows[1], base - sheet.w * high, False)), ("LampRim", *face(np.vstack([band(rows[1], rows[2]), band(rows[2], rows[3])]), sheet.w))]
    tip = np.repeat((base + sheet.w * (.12 - high))[None], 10, 0)
    p, _ = face(np.vstack([band(rows[3], rows[4]), np.stack([rows[4], np.roll(rows[4], -1, 0), tip], 1)]), sheet.w)
    n = p - (base - sheet.w * (high + r))
    out.append(("LampHead", p, n / np.linalg.norm(n, axis=2, keepdims=True)))
    return out


def headlight(p, n, led):
    s = Sheet(p)
    edge = border(p)
    rim, side, back = pocket(edge, s, (.5, .3), (1.1, HEAD), p)
    out = [("glass", p - s.w * .12, n), ("LampRim", *rim), ("LampHouse", *side), ("LampHouse", *back)]
    out.append(("LampRun", *bar(thin(s.flat(border(led)), 1.2), -.9, s, -2.4)))
    # two projectors in the free height over the light guide
    for x, y, z in ((217.5, -67.5, 93.2), (222.8, -59., 92.)):
        out += projector(s.flat(np.array([[x, y, z]]))[0], s, 2.55, 4.4, 1.7)
    return out


def tail(p, red, reverse=None):
    """A dark pocket with the red light guide standing in it."""
    s = Sheet(p)
    edge = border(p)
    rim, side, back = pocket(edge, s, (.3, .1), (.6, TAIL), p)
    out = [("LampHouse", *rim), ("LampDark", *side), ("LampDark", *back)]
    out.append(("LampTail", *bar(thin(s.flat(border(red)), .8), .0, s, -1.)))
    if reverse is not None:
        out.append(("LampReverse", *bar(s.flat(np.asarray(reverse, float)), -.4, s, -1.)))
    return out


def clear(m, slots, parts):
    """Channels, folds and lining ran close behind the flat lenses and would stand in the new pockets: they move back behind the floors.
    Only what the old lens covered moves. Returns the number of corners."""
    from draw import inside
    from light import spread
    c, slot, part = m["p"].mean(1), np.array(slots)[m["slot"]], np.array(parts)[m["part"]]
    lens = [((np.isin(slot, ["Bay27384C", "BayECF6FF"])) & (c[:, 0] > 150), HEAD), (np.isin(slot, ["Bay151A22", "ruby"]) & (part == "Body") & (c[:, 2] > 90), TAIL),
            (np.isin(slot, ["Bay151A22", "ruby"]) & (part == "Boot"), TAIL)]
    here = ~np.any([k for k, _ in lens], 0) & (abs(c[:, 0]) > 150) & (slot != "ruby")
    q = m["p"][here].reshape(-1, 3).copy()
    curtain = np.repeat(np.char.startswith(part[here], "Bay."), 3)
    lining = np.repeat(slot[here] == "Bay242932", 3)
    moved = np.zeros(len(q), bool)
    for own, floor in lens:
        for side in (1, -1):
            old = m["p"][own & (c[:, 1] * side < 0)] * [1, side, 1]
            s, r = Sheet(old), q * [1, side, 1]
            f, line = s.flat(r), s.flat(border(old))
            lift = r @ s.w - s(f) @ s.w
            near = (lift > -floor - 1.2) & (lift < (.1 if floor == HEAD else -.05)) & (r[:, 1] < 0)
            # a fold of the paint that peeps in at the edge goes back to the edge, so the shut line keeps its light side
            e = np.roll(line, -1, 0) - line
            t = (((f[:, None] - line) * e).sum(2) / (e ** 2).sum(1)).clip(0, 1)
            feet = line + t[..., None] * e
            far = np.linalg.norm(f[:, None] - feet, axis=2)
            foot, far = feet[np.arange(len(f)), far.argmin(1)], far.min(1)
            within = inside(f, line)
            fold = near & within & (far < 2.5) & ~curtain & ~lining
            r[fold] += ((foot - f)[fold] @ np.array([s.u, s.v]))
            back = near & within & ~fold & (far > .02) & ~(lining & (floor == TAIL)) | (lift > -floor - 1.2) & (lift < 4.) & (r[:, 1] < 0) & (curtain & (within | (far < 1.5)) | lining & (far < .3) & (floor == HEAD))
            r[back] -= s.w * (lift[back] + floor + .8)[:, None]
            q[fold | back] = r[fold | back] * [1, side, 1]
            moved |= fold | back
    # what still cuts across the corner of a pocket shrinks to a point, and the loader drops it
    t = q.reshape(-1, 3, 3)
    at, whose = spread(t)
    for own, floor in lens:
        for side in (1, -1):
            old = m["p"][own & (c[:, 1] * side < 0)] * [1, side, 1]
            s, r = Sheet(old), at * [1, side, 1]
            f = s.flat(r)
            lift = r @ s.w - s(f) @ s.w
            cut = np.bincount(whose, inside(f, offset(s.flat(border(old)), .35)) & (lift < -.05) & (lift > -floor) & (r[:, 1] < 0), len(t))
            deep = (lift.min() if not len(t) else np.minimum.reduceat(lift[np.argsort(whose, kind="stable")], np.r_[0, np.cumsum(np.bincount(whose, minlength=len(t)))[:-1]]))
            if floor == TAIL:  # the lining behind a tail lamp goes: moved back it would come out under the ledge of the bumper
                own_lining = np.bincount(whose, inside(f, s.flat(border(old))) & (abs(lift) < floor + .3) & (r[:, 1] < 0), len(t))
                t[(slot[here] == "Bay242932") & ~np.char.startswith(part[here], "Bay.") & (own_lining > 0)] = t[0, 0]
            t[(cut > 0) & (deep < -.2) & (cut >= .1 * np.bincount(whose, minlength=len(t)))] = t[0, 0]
    m["p"][here] = t
    return int(moved.sum())


def build(p, n, slot, part):
    """p, n: faces of the body and the tailgate on y<0. slot, part: their names. Returns the faces to take out and the new pieces."""
    c = p.mean(1)
    lid, red, dark = part == "Boot", slot == "ruby", np.isin(slot, ["Bay151A22", "ruby"])
    front = np.isin(slot, ["Bay27384C", "BayECF6FF"]) & (c[:, 0] > 150)
    rear, strip = dark & ~lid & (c[:, 2] > 90), red & (c[:, 2] < 90)
    pieces = headlight(p[front], n[front], p[slot == "BayECF6FF"]) + tail(p[rear], p[rear & red])
    s = Sheet(p[strip])
    edge = border(p[strip])
    rim, side, back = pocket(edge, s, (.25, .3), (.4, .9))
    pieces += [("LampHouse", *rim), ("LampDark", *side), ("LampDark", *back), ("LampBrake", *bar(offset(thin(s.flat(edge), 1.), .4), -.2, s, -.9))]
    lid &= dark
    white = [(-242.3, -47, 105.6), (-240.2, -59, 105.5), (-240., -59, 106.9), (-242.6, -46, 107.)]
    pieces += [(*q, "Boot") for q in tail(p[lid], p[lid & red], white)]
    return front | rear | strip | lid, pieces
