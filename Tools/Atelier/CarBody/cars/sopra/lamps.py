"""Lamps of the Sopra with real depth. Called by game_car.py on the half y<0, in car space.

Three round units stand in a well behind the clear cover of the headlamp, and four round lenses in the dark oval of the tail. Outlines, centres and
radii are those of the full car. Slots that light up: LampRun and LampHead (headlight), LampTail, LampBrake and LampReverse.
The indicators (LampAmber) and the side reflectors (LampRed) are only drawn: the game has no indicators.
"""
import numpy as np
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator

from car import LAMP
from draw import inside
from soup import blob

# x, y, radius of the unit and of its lens, and what the lens is
FRONT = [(208.6, -43.2, 5.1, 2.4, "LampRun"), (203.4, -56.4, 5.7, 3.9, "LampHead"), (195.4, -68.0, 4.0, 2.3, "LampHead")]
# y and radius of the round tail lamps, all at one height
REAR = [(-26.6, 4.6, "LampReverse"), (-38.4, 5.0, "LampTail"), (-50.6, 5.0, "LampTail"), (-62.2, 4.7, "LampAmber")]
HEIGHT = 79.4
WELL = np.array([-.3, -.4, -6.5])  # from the cover to the floor of the headlamp: straight down, clear of the channel round the bonnet
POCKET = np.array([1.5, 0, -1.7])  # the floor of the tail lamp: it slopes down to pass under the ledge of the boot opening


def unit(v):
    return np.asarray(v, float) / np.linalg.norm(v)


def face(p, out):
    """Flat faces that look towards out."""
    p = np.asarray(p, float).reshape(-1, 3, 3).copy()
    n = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    out = np.broadcast_to(np.asarray(out, float), n.shape)
    turn = (n * out).sum(1) < 0
    p[turn] = p[turn][:, [0, 2, 1]]
    n[turn] *= -1
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    return p, np.repeat(n[:, None], 3, 1)


def border(p):
    """Directed edges round a patch of triangles, as pairs of points."""
    key, ids = np.unique(p.reshape(-1, 3).round(2), axis=0, return_inverse=True)
    f = ids.reshape(-1, 3)
    e = f[:, [0, 1, 1, 2, 2, 0]].reshape(-1, 2)
    _, first, count = np.unique(np.sort(e, 1), axis=0, return_index=True, return_counts=True)
    return key[e[first[count == 1]]]


def well(p, move, middle):
    """Walls from the border of a patch to the same border moved in, and the patch itself as the floor."""
    e = border(p)
    a, b = e[:, 0], e[:, 1]
    walls = np.stack([np.stack([a, b, b + move], 1), np.stack([a, b + move, a + move], 1)], 1).reshape(-1, 3, 3)
    return face(walls, middle - walls.mean(1)), face(p + move, -np.asarray(move))


def turned(centre, axis, profile, sides, way):
    """Skin turned round an axis: profile of (along, radius). way: 1 looks away from the axis or forwards, -1 looks into the bowl. Soft round the axis, one slope per band."""
    axis = unit(axis)
    u = unit(np.cross(axis, (0, 1., 0)))
    v = np.cross(axis, u)
    a = 2 * np.pi * (np.arange(sides) + .5) / sides
    round_ = np.cos(a)[:, None] * u + np.sin(a)[:, None] * v
    P, N = [], []
    for (x0, r0), (x1, r1) in zip(profile, profile[1:]):
        slope = np.array([r0 - r1, x1 - x0], float)  # along the axis, away from it
        slope /= np.linalg.norm(slope)
        slope *= np.sign(slope[1] if way > 0 and abs(slope[1]) > .8 else slope[0]) or 1
        n = axis * slope[0] + round_ * slope[1]
        p, q = centre + axis * x0 + round_ * r0, centre + axis * x1 + round_ * r1
        p2, q2, n2 = np.roll(p, -1, 0), np.roll(q, -1, 0), np.roll(n, -1, 0)
        P += [np.stack([p, p2, q2], 1), np.stack([p, q2, q], 1)]
        N += [np.stack([n, n2, n2], 1), np.stack([n, n2, n], 1)]
    P, N = np.concatenate(P), np.concatenate(N)
    g = np.cross(P[:, 2] - P[:, 0], P[:, 1] - P[:, 0])
    P, N, g = (k[np.linalg.norm(g, axis=1) > 1e-6] for k in (P, N, g))
    back = (g * N.sum(1)).sum(1) < 0
    P[back], N[back] = P[back][:, [0, 2, 1]], N[back][:, [0, 2, 1]]
    return P, N


def dome(centre, axis, profile, sides):
    """Lens whose normals run together at its top."""
    p, _ = turned(centre, axis, profile, sides, -1)
    axis = unit(axis)
    r = p - centre
    along = r @ axis
    flat = r - along[..., None] * axis
    n = axis + flat * .75 / max(profile[0][1], 1e-6)
    return p, n / np.linalg.norm(n, axis=2, keepdims=True)


def headlight(lens_p, lens_n):
    up = unit(lens_n.reshape(-1, 3).mean(0))
    pts = lens_p.reshape(-1, 3)
    lin, near = LinearNDInterpolator(pts[:, :2], pts[:, 2]), NearestNDInterpolator(pts[:, :2], pts[:, 2])
    out = [("glass", lens_p - up * .06, lens_n)]
    walls, floor = well(lens_p, WELL, pts.mean(0) - up * 1.5)
    out += [("LampHouse", *walls), ("LampHouse", *floor)]
    ahead = unit(unit((.84, -.16, .52)) + .8 * up)  # half way between the road and the slope of the glass
    for x, y, r, lens, slot in FRONT:
        z = lin(x, y)
        z = float(z if np.isfinite(z) else near(x, y))
        c = np.array([x, y, z]) - up * (.45 + .30 * r)
        deep = -.45 * (r - lens) - .4
        out.append(("LampHouse", *turned(c, ahead, [(-3.4, r), (0, r)], 16, 1)))
        out.append(("LampRim", *turned(c, ahead, [(0, r), (.3, r - .22), (0, r - .55)], 16, -1)))
        # the inner one is an open reflector, the other two are dark bowls with a lens
        out.append(("LampRim" if slot == "LampRun" else "LampDark", *turned(c, ahead, [(0, r - .55), (deep, lens)], 16, -1)))
        out.append((slot, *dome(c, ahead, [(deep, lens), (deep + .5 * lens * .6, lens * .72), (deep + .5 * lens, 0)], 16)))
    return out


def taillight(p, n):
    pts = p.reshape(-1, 3)
    out = []
    walls, floor = well(p, POCKET, pts.mean(0) + POCKET / 2)
    out += [("LampHouse", *walls), ("LampHouse", *floor)]
    lin, near = LinearNDInterpolator(pts[:, 1:], pts[:, 0]), NearestNDInterpolator(pts[:, 1:], pts[:, 0])
    for y, r, slot in REAR:
        # the calm plane under the lens
        t = np.linspace(0, 2 * np.pi, 13)[:-1]
        q = np.vstack([np.c_[y + r * k * np.cos(t), HEIGHT + r * k * np.sin(t)] for k in (.4, .7, 1)])
        x = lin(q[:, 0], q[:, 1])
        x = np.where(np.isfinite(x), x, near(q[:, 0], q[:, 1]))
        a, b, d = np.linalg.lstsq(np.c_[q - [y, HEIGHT], np.ones(len(q))], x, rcond=None)[0]
        c, axis = np.array([d, y, HEIGHT]), (-1, a, b)
        rim = r + .5
        out.append(("LampHouse", *turned(c, axis, [(-2.3, rim), (.1, rim)], 20, 1)))
        out.append(("LampRing", *turned(c, axis, [(.1, rim), (.35, r + .22), (.05, r - .05)], 20, -1)))
        rings = [(.05, r - .05), (.42, r * .80), (.66, r * .52)]
        if slot == "LampTail":  # the ring is the tail light, the middle the brake light
            # the middle stands a hair in front with an edge of its own, or it melts into the ring in LOD3
            out += [("LampTail", *dome(c, axis, rings, 20)), ("LampBrake", *dome(c, axis, [(.72, r * .53), (.92, 0)], 20))]
        else:
            out.append((slot, *dome(c, axis, [*rings, (.85, 0)], 20)))
    return out


def marker(p, x, z, w, h, slot):
    """The flat lens on the corner of the bumper: same outline and height, without the half that is buried."""
    q = p.reshape(-1, 3)
    lean, y = np.polyfit(q[:, 0] - x, q[:, 1], 1)
    t = blob((0, 0, 0), (w, 1.5, h), (3.4, 2.6), 14, 6)
    p, n = t[..., :3].copy(), t[..., 3:6].copy()
    keep = p[..., 1].mean(1) < 0
    p, n = p[keep], n[keep]
    p[..., 1] += p[..., 0] * lean
    n[..., 0] -= n[..., 1] * lean
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    return slot, p + [x, y, z], n


def build(p, n, slot):
    """p, n: faces of the body on y<0. slot: their names. Returns the faces to take out and the new pieces."""
    x, y, z = p.mean(1).T
    lens = slot == "Bay343B43"
    old = lens | np.isin(slot, ["Bay8B98A6", "Bay14181D", "BayB9C4CC", "BayECF6FF"]) & (x > 180) | np.isin(slot, ["Bay2A2E35", "BayB9BEC4", "ruby", "amber"]) & (x < -200)
    oval = (slot == "Bay121820") & (x < -195) & (n.sum(1)[:, 0] < -1.5) & inside(np.c_[abs(y), z], LAMP)
    side, back = (slot == "amber") & (x > 160) & (x < 181), (slot == "ruby") & (x > -200) & (x < -170)
    # the lamp over the duct keeps its shape: amber inside, clear outside
    amber, clear = (slot == "amber") & (x > 185) & (z < 48) & ~side, (slot == "BayD8DFE4") & (x > 185)
    pieces = headlight(p[lens], n[lens]) + taillight(p[oval], n[oval])
    pieces += [marker(p[side], 173.0, 45.8, 6.8, 2.1, "LampAmber"), marker(p[back], -187.2, 53.0, 7.4, 2.2, "LampRed")]
    pieces += [("LampAmber", p[amber], n[amber]), ("LampRun", p[clear], n[clear])]
    return old | oval | side | back | amber | clear, pieces
