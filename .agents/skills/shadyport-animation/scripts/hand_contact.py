"""Closes real fingers on real objects, outside Unreal, and measures what goes through what.

Import it from the script that prepares the gesture. Everything is in centimetres and in Unreal's axes.
  Body(data)   skeleton posed bone by bone: names, parents, idle (component transforms), world (of the actor), grip (HandGrip_R)
  Skin(...)    skinned mesh from reference vertices, weights and the reference pose of the bones; .error proves it against Unreal's own skin
  Solid(v, f)  signed distance to an object, negative inside
  Hand(...)    close() bends every joint until it touches; refine() lets the fingers settle on the surface without going in
Rows of transforms are [x, y, z, qx, qy, qz, qw, sx, sy, sz]. Run it alone for a self-check.
"""
import json, math
import numpy as np
from scipy import ndimage
from scipy.optimize import minimize
from scipy.spatial import cKDTree


# ---------- Unreal's maths ----------
class V:
    __slots__ = ('x', 'y', 'z')

    def __init__(s, x=0, y=0, z=0): s.x, s.y, s.z = x, y, z
    def __add__(s, o): return V(s.x + o.x, s.y + o.y, s.z + o.z)
    def __sub__(s, o): return V(s.x - o.x, s.y - o.y, s.z - o.z)
    def __mul__(s, k): return V(s.x * k.x, s.y * k.y, s.z * k.z) if isinstance(k, V) else V(s.x * k, s.y * k, s.z * k)
    def length(s): return math.sqrt(s.x * s.x + s.y * s.y + s.z * s.z)
    def distance(s, o): return (s - o).length()
    def t(s): return (s.x, s.y, s.z)


class R:
    """A turn. Kept as a quaternion; pitch, yaw and roll follow Unreal's FRotator."""
    __slots__ = ('x', 'y', 'z', 'w')

    def __init__(s, x=0, y=0, z=0, w=1): s.x, s.y, s.z, s.w = x, y, z, w

    def __mul__(a, b):  # a after b
        return R(a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                 a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z)

    def inv(s): return R(-s.x, -s.y, -s.z, s.w)

    def turn(s, v):
        tx, ty, tz = 2 * (s.y * v.z - s.z * v.y), 2 * (s.z * v.x - s.x * v.z), 2 * (s.x * v.y - s.y * v.x)
        return V(v.x + s.w * tx + s.y * tz - s.z * ty, v.y + s.w * ty + s.z * tx - s.x * tz, v.z + s.w * tz + s.x * ty - s.y * tx)

    def unit(s):
        n = math.sqrt(s.x ** 2 + s.y ** 2 + s.z ** 2 + s.w ** 2)
        return R(s.x / n, s.y / n, s.z / n, s.w / n)

    def rotator(s): return s
    def quaternion(s): return s
    def t(s): return (s.x, s.y, s.z, s.w)

    @property
    def pitch(s): return math.degrees(math.asin(max(-1, min(1, 2 * (s.z * s.x - s.w * s.y)))))
    @property
    def yaw(s): return math.degrees(math.atan2(2 * (s.w * s.z + s.x * s.y), 1 - 2 * (s.y ** 2 + s.z ** 2)))
    @property
    def roll(s): return math.degrees(math.atan2(-2 * (s.w * s.x + s.y * s.z), 1 - 2 * (s.x ** 2 + s.y ** 2)))


def rot(pitch=0, yaw=0, roll=0):
    p, y, r = (math.radians(a) / 2 for a in (pitch, yaw, roll))
    sp, sy, sr, cp, cy, cr = math.sin(p), math.sin(y), math.sin(r), math.cos(p), math.cos(y), math.cos(r)
    return R(cr * sp * sy - sr * cp * cy, -cr * sp * cy - sr * cp * sy, cr * cp * sy - sr * sp * cy, cr * cp * cy + sr * sp * sy)


class T:
    """translation, rotation. Every body and object here has one uniform size, kept apart."""
    __slots__ = ('translation', 'rotation')

    def __init__(s, where=None, r=None, *_): s.translation, s.rotation = where or V(), r or R()
    def make_relative(s, o):
        q = o.rotation.inv()
        return T(q.turn(s.translation - o.translation), q * s.rotation)


class M:
    normal = staticmethod(lambda v: v * (1 / v.length()) if v.length() > 1e-9 else V())
    dot_vector_vector = staticmethod(lambda a, b: a.x * b.x + a.y * b.y + a.z * b.z)
    cross_vector_vector = staticmethod(lambda a, b: V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x))
    deg_acos = staticmethod(lambda x: math.degrees(math.acos(x)))
    compose_rotators = staticmethod(lambda a, b: b * a)
    negate_rotator = staticmethod(lambda a: a.inv())
    greater_greater_vector_rotator = staticmethod(lambda v, r: r.turn(v))
    less_less_vector_rotator = staticmethod(lambda v, r: r.inv().turn(v))
    invert_transform = staticmethod(lambda t: T(t.rotation.inv().turn(t.translation * -1), t.rotation.inv()))
    compose_transforms = staticmethod(lambda a, b: T(b.rotation.turn(a.translation) + b.translation, b.rotation * a.rotation))
    transform_location = staticmethod(lambda t, v: t.rotation.turn(v) + t.translation)
    transform_direction = staticmethod(lambda t, v: t.rotation.turn(v))

    @staticmethod
    def rotator_from_axis_and_angle(axis, degrees):
        a = M.normal(axis); h = math.radians(degrees) / 2
        return R(a.x * math.sin(h), a.y * math.sin(h), a.z * math.sin(h), math.cos(h))

    @staticmethod
    def rotate_angle_axis(v, degrees, axis): return M.rotator_from_axis_and_angle(axis, degrees).turn(v)

    @staticmethod
    def axes(x, y, z):
        m = ((x.x, y.x, z.x), (x.y, y.y, z.y), (x.z, y.z, z.z)); tr = m[0][0] + m[1][1] + m[2][2]
        if tr > 0:
            s = 2 * math.sqrt(tr + 1); q = ((m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s, s / 4)
        else:
            i = max(range(3), key=lambda k: m[k][k]); j, k = (i + 1) % 3, (i + 2) % 3
            s = 2 * math.sqrt(1 + m[i][i] - m[j][j] - m[k][k]); q = [0, 0, 0, (m[k][j] - m[j][k]) / s]
            q[i], q[j], q[k] = s / 4, (m[j][i] + m[i][j]) / s, (m[k][i] + m[i][k]) / s
        return R(*q).unit()

    @staticmethod
    def make_rot_from_xz(x, z):
        x = M.normal(x); y = M.normal(M.cross_vector_vector(M.normal(z), x))
        return M.axes(x, y, M.cross_vector_vector(x, y))

    @staticmethod
    def make_rot_from_zx(z, x):
        z = M.normal(z); y = M.normal(M.cross_vector_vector(z, M.normal(x)))
        return M.axes(M.cross_vector_vector(y, z), y, z)

    @staticmethod
    def r_lerp(a, b, x, _=True):
        d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w
        if d < 0: b, d = R(-b.x, -b.y, -b.z, -b.w), -d
        if d > .9999: p, q = 1 - x, x
        else:
            h = math.acos(d); p, q = math.sin((1 - x) * h) / math.sin(h), math.sin(x * h) / math.sin(h)
        return R(a.x * p + b.x * q, a.y * p + b.y * q, a.z * p + b.z * q, a.w * p + b.w * q).unit()


def read(row): return T(V(*row[:3]), R(*row[3:7]).unit())


class Body:
    """The exported skeleton standing where the scene is, posed bone by bone in world space."""

    def __init__(s, data):
        s.data = data
        s.names, s.up = s.data['names'], dict(zip(s.data['names'], s.data['parents']))
        s.size = s.data['world'][7]
        world = read(s.data['world']); s.home = world
        comp = {n: read(p) for n, p in zip(s.names, s.data['idle'])}
        s.rest = {n: comp[n].make_relative(comp[s.up[n]]) if s.up[n] in comp else comp[n] for n in s.names}
        s.kids = {n: [] for n in s.names}
        for n in s.names:
            if s.up[n] in s.kids: s.kids[s.up[n]].append(n)
        s.socket = read(s.data['grip']); s.reset()

    def reset(s, local=None):
        s.local = dict(local or s.rest); s.world = {}
        for n in s.names: s._place(n)

    def _place(s, n):
        l, up = s.local[n], s.world.get(s.up[n], s.home)
        s.world[n] = T(up.rotation.turn(l.translation * s.size) + up.translation, up.rotation * l.rotation)

    def _below(s, n):
        for k in s.kids[n]: s._place(k); s._below(k)

    def at(s, n): return s.world[n].translation
    def turn_of(s, n): return s.world[n].rotation

    def set_turn(s, n, r):
        up = s.world.get(s.up[n], s.home)
        s.local[n] = T(s.local[n].translation, (up.rotation.inv() * r).unit()); s._place(n); s._below(n)

    def set_place(s, n, where):
        up = s.world.get(s.up[n], s.home)
        s.local[n] = T(up.rotation.inv().turn(where - up.translation) * (1 / s.size), s.local[n].rotation); s._place(n); s._below(n)


# ---------- skin and surfaces ----------
FINGERS = ('index', 'middle', 'ring', 'pinky', 'thumb')


def mats(ts, size=1.0):
    """(n,3,4) matrices of a list of transforms."""
    q = np.array([t.rotation.t() for t in ts]); p = np.array([t.translation.t() for t in ts])
    x, y, z, w = q.T
    m = np.stack([1-2*(y*y+z*z), 2*(x*y-w*z), 2*(x*z+w*y), 2*(x*y+w*z), 1-2*(x*x+z*z), 2*(y*z-w*x), 2*(x*z-w*y), 2*(y*z+w*x), 1-2*(x*x+y*y)], 1).reshape(-1, 3, 3)
    return np.concatenate([m * size, p[:, :, None]], 2)


def back(m):
    """Inverse of rotation+translation matrices without size."""
    r = m[:, :, :3].transpose(0, 2, 1)
    return np.concatenate([r, -np.einsum('nij,nj->ni', r, m[:, :, 3])[:, :, None]], 2)


class Skin:
    """One skinned mesh in its reference pose, already with the shape of its wearer (build, face)."""

    def __init__(s, part, extra, names, idle, size):
        s.names, s.size = names, size
        s.v = np.array(part['rest']).reshape(-1, 3); s.f = np.array(part['rest_faces']).reshape(-1, 3)
        col = {n: i for i, n in enumerate(names)}
        k = max(len(r) // 2 for r in part['weights'])
        s.wi, s.w = np.zeros((len(part['weights']), k), int), np.zeros((len(part['weights']), k))
        for i, r in enumerate(part['weights']):
            for j in range(len(r) // 2):
                s.wi[i, j], s.w[i, j] = col[part['weight_bones'][int(r[2 * j])]], r[2 * j + 1]
        s.w /= s.w.sum(1, keepdims=True)
        s.main = s.wi[np.arange(len(s.w)), s.w.argmax(1)]
        s.bind = back(mats([read(extra['bones'][n]) for n in names]))
        s.h = np.concatenate([s.v, np.ones((len(s.v), 1))], 1)
        # the export knows the plain idle body: use it to prove the skinning
        now = {n: read(p) for n, p in zip(names, idle)}
        A = s._blend(now)
        plain = np.array(part['posed']).reshape(-1, 3)
        s.error = np.percentile(cKDTree(plain).query(np.einsum('nij,nj->ni', A, s.h))[0], [50, 99, 100]).round(3).tolist()

    def wear(s, source, picked):
        """Adds the shapes of the source model, as the game does. picked: names worth 1."""
        near = None
        for name, parts in source['shapes'].items():
            if name not in picked: continue
            for mesh, i, d in parts:
                base = source['base'][mesh] * [100, -100, 100]
                gap, near = cKDTree(base).query(s.v0 if hasattr(s, 'v0') else s.v)
                assert gap.max() < .02, gap.max()
                move = np.zeros_like(base); move[i] = d * [100, -100, 100]
                if not hasattr(s, 'v0'): s.v0 = s.v.copy()
                s.v = s.v + move[near]
        s.h[:, :3] = s.v
        return s

    def _blend(s, world):
        size, s.size = s.size, 1.0
        full = np.concatenate([mats([world[n] for n in s.names], 1.0), np.tile([[[0, 0, 0, 1.]]], (len(s.names), 1, 1))], 1)
        bind = np.concatenate([s.bind, np.tile([[[0, 0, 0, 1.]]], (len(s.names), 1, 1))], 1)
        s.size = size
        return np.einsum('nk,nkij->nij', s.w, (full @ bind)[:, :3][s.wi])

    def pose(s, world, pick=None):
        """Vertices for a {bone: transform} in world space."""
        P = mats([world[n] for n in s.names], s.size)
        full = np.concatenate([P, np.tile([[[0, 0, 0, 1.]]], (len(P), 1, 1))], 1)
        bind = np.concatenate([s.bind, np.tile([[[0, 0, 0, 1.]]], (len(P), 1, 1))], 1)
        A = (full @ bind)[:, :3]
        h, wi, w = (s.h, s.wi, s.w) if pick is None else (s.h[pick], s.wi[pick], s.w[pick])
        return np.einsum('nk,nkij,nj->ni', w, A[wi], h)

    def of(s, test): return np.array([i for i, b in enumerate(s.main) if test(s.names[b])])


class Solid:
    """Signed distance to an object, in cm, from a voxel copy: negative inside. Closed at `gap` so open meshes still have an inside."""

    def __init__(s, v, f, cell=.15, margin=3.0, seal=1):
        v, f = np.array(v).reshape(-1, 3), np.array(f).reshape(-1, 3)
        s.v, s.f, s.cell = v, f, cell
        s.low = v.min(0) - margin; n = np.ceil((v.max(0) + margin - s.low) / cell).astype(int) + 1
        a, b, c = v[f[:, 0]], v[f[:, 1]], v[f[:, 2]]
        side = np.maximum(np.linalg.norm(b - a, axis=1), np.maximum(np.linalg.norm(c - a, axis=1), np.linalg.norm(c - b, axis=1)))
        shell = np.zeros(n, bool)
        steps = np.ceil(side / (cell * .7)).astype(int).clip(1, 400)
        for k in np.unique(steps):
            pick = steps == k
            i, j = np.meshgrid(np.arange(k + 1), np.arange(k + 1), indexing='ij'); ok = i + j <= k
            i, j = i[ok] / k, j[ok] / k
            for part in np.array_split(np.flatnonzero(pick), max(1, pick.sum() * len(i) // 2000000)):
                p = a[part, None] + (b - a)[part, None] * i[None, :, None] + (c - a)[part, None] * j[None, :, None]
                q = np.round((p.reshape(-1, 3) - s.low) / cell).astype(int); shell[q[:, 0], q[:, 1], q[:, 2]] = True
        thick = ndimage.binary_dilation(shell, iterations=seal) if seal else shell
        free, _ = ndimage.label(~thick)
        outside = free == free[0, 0, 0]
        if seal: outside = ndimage.binary_dilation(outside, iterations=seal) & ~shell
        s.d = (ndimage.distance_transform_edt(outside) - ndimage.distance_transform_edt(~outside)) * cell
        s.d += np.where(s.d > 0, 0, cell)

    def at(s, p):
        g = (np.asarray(p) - s.low) / s.cell
        far = np.linalg.norm(np.maximum(0, np.maximum(-g, g - (np.array(s.d.shape) - 1))), axis=1) * s.cell
        return ndimage.map_coordinates(s.d, g.T, order=1, mode='nearest') + far

    def slope(s, p, e=.2):
        return np.stack([s.at(p + d) - s.at(p - d) for d in np.eye(3) * e], 1) / (2 * e)


def inside(t, p, size=1.0):
    """World points seen from an object's own space."""
    m = back(mats([t]))[0]
    return (p @ m[:, :3].T + m[:, 3]) / size


class Hand:
    """One hand of one body: its skin, and fingers that can be closed on an object fixed to the palm."""

    def __init__(s, body, skin, k):
        s.body, s.skin, s.k, s.hand = body, skin, k, f'hand_{k}'
        s.joints = {f: [f'{f}_0{i}_{k}' for i in (1, 2, 3)] for f in FINGERS}
        under = {s.hand} | {n for n in body.names if n.endswith('_' + k) and any(n.startswith(f) for f in FINGERS)}
        s.all = skin.of(lambda n: n in under)
        s.palm = skin.of(lambda n: n == s.hand or (n in under and 'metacarpal' in n))
        s.pads = {j: skin.of(lambda n, j=j: n == j) for f in FINGERS for j in s.joints[f]}

    def world(s, shape):
        """{bone: transform} of the hand alone, wrist at the origin. shape: {bone without side: local turn}."""
        out = {s.hand: T()}
        def go(n):
            for c in s.body.kids[n]:
                l, up = s.body.rest[c], out[n]
                turn = shape.get(c[:-2], l.rotation)
                out[c] = T(up.rotation.turn(l.translation * s.body.size) + up.translation, up.rotation * turn); go(c)
        go(s.hand)
        for n in s.body.names: out.setdefault(n, T())
        return out

    def points(s, shape, pick): return s.skin.pose(s.world(shape), pick)

    def close(s, open_, shut, solid, where, skinny=.05, steps=24, only=FINGERS):
        """Bend every finger from `open_` towards `shut`. Each joint stops when its own skin or the skin beyond it touches."""
        out, how = dict(open_), {}
        for f in only:
            x = [0.0, 0.0, 0.0]; live = [True] * 3
            def shape_at(x):
                q = dict(out)
                for i in range(3):
                    b = f'{f}_0{i + 1}'; q[b] = M.r_lerp(open_[b], shut[b], x[i], True)
                return q
            def deep(x):
                q = s.world(shape_at(x))
                return [solid.at(inside(where, s.skin.pose(q, s.pads[j]))).min() for j in s.joints[f]]
            base = deep(x)
            for _ in range(steps):
                for i in range(3):
                    if not live[i]: continue
                    y = list(x); y[i] = min(1, y[i] + 1 / steps); d = deep(y)
                    if min(d[i:]) < -skinny and min(d[i:]) < min(base[i:]) - 1e-3: live[i] = False
                    else: x = y; base = d
                    if x[i] >= 1: live[i] = False
                if not any(live): break
            out = shape_at(x); how[f] = ([round(v, 2) for v in x], [round(float(v), 2) for v in deep(x)])
        return out, how


def square(ts):
    """4x4 matrices of rigid transforms."""
    m = mats(ts, 1.0); return np.concatenate([m, np.tile([[[0, 0, 0, 1.]]], (len(m), 1, 1))], 1)


def _refine(s, shape, solid, where, aims={}, touch=.0):
    """Lets every finger move a little in all its real directions: skin on the object, never inside, close to the natural closing."""
    out, how = dict(shape), {}
    for f in FINGERS:
        names = [f'{f}_0{i}' for i in (1, 2, 3)]; pads = [s.pads[j] for j in s.joints[f]]; thumb = f == 'thumb'
        start = {b: out[b] for b in names}
        def turns(x):
            return (start[names[0]] * rot(yaw=x[0], pitch=x[1], roll=x[4] if thumb else 0), start[names[1]] * rot(yaw=x[2]), start[names[2]] * rot(yaw=x[3]))
        def shape_at(x): return dict(out, **dict(zip(names, turns(x))))
        # only this finger moves: everything else of the hand is taken once
        still = s.world(out); sk = s.skin; joints = s.joints[f]; up = square([still[s.body.up[joints[0]]]])[0]
        steps = [s.body.rest[j].translation * s.body.size for j in joints]; size = np.diag([s.body.size] * 3 + [1.])
        pads = [p[::max(1, len(p) // 220)] for p in pads]; flesh = np.concatenate(pads); cuts = np.cumsum([len(p) for p in pads])[:-1]; used = np.unique(sk.wi[flesh][sk.w[flesh] > 0])
        slot = np.zeros(len(sk.names), int); slot[used] = np.arange(len(used)); wi, w, h = slot[sk.wi[flesh]], sk.w[flesh], sk.h[flesh]
        full = lambda m: np.concatenate([m, np.tile([[[0, 0, 0, 1.]]], (len(m), 1, 1))], 1)
        blend = square([still[sk.names[i]] for i in used]) @ size @ full(sk.bind[used])
        mine = [(int(np.flatnonzero(used == sk.names.index(j))[0]) if sk.names.index(j) in used else -1) for j in joints]
        binds = [size @ full(sk.bind[sk.names.index(j)][None])[0] for j in joints]; away = np.linalg.inv(square([where])[0])
        seen = [None]
        def gaps(x):
            m = up; B = blend.copy()
            for i, r in enumerate(turns(x)):
                m = m @ square([T(steps[i], r)])[0]
                if mine[i] >= 0: B[mine[i]] = m @ binds[i]
            p = np.einsum('nk,nkij,nj->ni', w, B[wi], h, optimize=True)
            p = p[:, :3] @ away[:3, :3].T + away[:3, 3]; seen[0] = p[cuts[1]:].mean(0)
            return np.split(solid.at(p), cuts)
        def cost(x):
            d = gaps(x); every = np.concatenate(d)
            c = 60 * (np.minimum(0, every + .06) ** 2).sum() ** .5
            if f in aims: c += 4 * ((seen[0] - aims[f]) ** 2).sum() + 1.5 * max(0, d[2].min() - touch) ** 2
            else: c += 3 * max(0, d[2].min() - touch) ** 2 + 1.5 * max(0, d[1].min() - touch) ** 2 + .6 * max(0, d[0].min() - touch) ** 2
            lim = np.array([26, 6, 22, 18, 26]) * (np.array([1.5, 3.5, 1.5, 1.5, 1.5]) if thumb else 1)
            return c + (np.abs(x / lim) ** 2).sum() * .5 + 20 * (np.maximum(0, np.abs(x / lim) - 1.5) ** 2).sum()
        n = 5 if thumb else 4; best = None
        for first in ([0] * 5, [-25, -8, -15, 0, 0] if f in aims else [30, 0, 10, 0, 0], [0, 18, 0, 0, 0], [0, -18, 0, 0, 0], [15, 18, 10, 0, 15], [15, -18, 10, 0, -15])[:4 if thumb else 2 if f in aims else 1]:
            x0 = np.array(first[:n], float); r = minimize(lambda x: cost(np.append(x, [0] * (5 - n))), x0, method='Nelder-Mead', options=dict(maxfev=220, initial_simplex=np.vstack([x0, x0 + np.eye(n) * 9])))
            if best is None or r.fun < best.fun: best = r
        x = np.append(best.x, [0] * (5 - n)); out = shape_at(x); how[f] = (x.round(0).tolist(), [round(float(v.min()), 2) for v in gaps(x)])
    return out, how


Hand.refine = _refine


if __name__ == '__main__':  # a ball of 3.5 cm: the distance must be right inside, on and outside the surface
    a, b = np.meshgrid(np.linspace(0, np.pi, 41), np.linspace(0, 2 * np.pi, 81), indexing='ij')
    v = np.stack([np.sin(a) * np.cos(b), np.sin(a) * np.sin(b), np.cos(a)], -1).reshape(-1, 3) * 3.5
    i = np.arange(40 * 80).reshape(40, 80); i = (np.arange(40)[:, None] * 81 + np.arange(80)).ravel()
    ball = Solid(v, np.concatenate([np.stack([i, i + 1, i + 81], 1), np.stack([i + 1, i + 82, i + 81], 1)]))
    got = ball.at(np.array([[0, 0, 0], [0, 0, 2.5], [3.5, 0, 0], [0, 5, 0], [0, 0, 9]])); want = np.array([-3.5, -1, 0, 1.5, 5.5])
    q = rot(10, 40, -25); there = q.inv().turn(q.turn(V(1, 2, 3)))
    ok = np.abs(got - want).max() < .25 and there.distance(V(1, 2, 3)) < 1e-6
    print('distances', got.round(2).tolist(), 'expected', want.tolist(), 'OK' if ok else 'WRONG'); raise SystemExit(not ok)
