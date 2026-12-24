"""Armholes that hold when the arm goes up: under the arm the cloth and the hidden skin follow the chest, and the visible skin of the
armpit bends evenly. Only weights change. For sleeveless clothes only:
it refuses sleeves, which must follow the arm. Run it on the finished game mesh, before the import.
blender -b --factory-startup <game mesh>.blend --python-exit-code 1 -P armpits.py -- <out folder> [covered.npz]
Hidden skin comes from the attribute `covered` that cover.py leaves. Judge with pose.py, arms level, up, forward and down."""
import heapq
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector
from mathutils.kdtree import KDTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
from body import *

out, *rest = args()
LOW, KEEP, SMOOTH, DEEP, REACH = .14, .6, .02, .018, .05       # share of the arm left in the cloth; how the solver bends
out = Path(out).resolve()
out.mkdir(parents=True, exist_ok=True)
arm_ob = rig()
ob = max((o for o in bpy.data.objects if o.type == 'MESH'), key=lambda o: len(o.data.vertices))
me, names, X, W = ob.data, [g.name for g in ob.vertex_groups], points(ob), weights(ob)
n = len(X)
B = {b.name: np.array(arm_ob.matrix_world @ b.head_local) for b in arm_ob.data.bones}
keys = [k for k in ('floor', 'foot_l', 'calf_l', 'thigh_l', 'spine_05', 'upperarm_l', 'neck_01')]
Z = np.interp(X[:, 2], [0. if k == 'floor' else B[k][2] for k in keys], [RAVEN[k] for k in keys])      # heights on Raven, where this was tuned
step = lambda x, a, b: ease((x - a) / (b - a))
cloth, skin, hid = np.zeros(n, bool), np.zeros(n, bool), np.zeros(n, bool)
for p in me.polygons:
    m = me.materials[p.material_index].name
    if m.endswith('Outfit'):
        cloth[list(p.vertices)] = True
    elif m.endswith('Skin'):
        skin[list(p.vertices)] = True
skin &= ~cloth
if rest:
    hid[np.load(rest[0])['index']] = True
elif 'covered' in me.attributes:
    me.attributes['covered'].data.foreach_get('value', hid)
if not (hid & skin).any():
    raise SystemExit('no hidden skin marked: run cover.py first')
for s in ('_l', '_r'):
    d = B['lowerarm' + s] - B['upperarm' + s]
    along_arm = (X - B['upperarm' + s]) @ d / (d @ d)
    grip = W[:, [i for i, b in enumerate(names) if b.endswith(s) and b.startswith(('upperarm', 'lowerarm'))]].sum(1)
    if (cloth & (along_arm > .3) & (grip > .6)).sum() > 20:
        raise SystemExit('these clothes have sleeves: leave their weights as they are')
N = W.copy()


def kd(ix):
    t = KDTree(len(ix))
    for i in ix:
        t.insert(X[i], int(i))
    t.balance()
    return t


def soft(t, x, V):
    q = t.find_n(x, 24)
    w = np.array([np.exp(-((e[2] - q[0][2]) / .009) ** 2 / 2) for e in q])
    return w @ V[[e[1] for e in q]] / w.sum()


# distances along the skin, because the arm rests against the chest and a straight line would jump across
key = {}
gid = np.array([key.setdefault(tuple(np.round(x * 20000).astype(int)), len(key)) for x in X])
nb = [{} for _ in key]
for p in me.polygons:
    v = list(p.vertices)
    if skin[v].all():
        for a, b in zip(v, v[1:] + v[:1]):
            nb[gid[a]][gid[b]] = nb[gid[b]][gid[a]] = float(np.linalg.norm(X[a] - X[b]))


def along(start, limit):
    d = np.full(len(key), 9.)
    d[gid[start]] = 0
    Q = [(0., int(k)) for k in gid[start]]
    heapq.heapify(Q)
    while Q:
        a, i = heapq.heappop(Q)
        if a > d[i] or a > limit:
            continue
        for j, l in nb[i].items():
            if a + l < d[j]:
                d[j] = a + l
                heapq.heappush(Q, (a + l, j))
    return d


vis = along(np.flatnonzero(skin & ~hid), .06)
geo = along(np.flatnonzero(hid & skin), .12)[gid]
spine = [i for i, b in enumerate(names) if b.startswith('spine')]
for s, sign in (('_l', 1), ('_r', -1)):
    arm = [i for i, b in enumerate(names) if b.endswith(s) and b.startswith(('upperarm', 'lowerarm'))]
    cl = names.index('clavicle' + s)
    side = X[:, 0] * sign > 0
    top = np.flatnonzero(cloth & side & (Z > 1.05))
    A = W[:, arm].sum(1)
    torso = kd([i for i in top if A[i] < .03 and W[i, spine].sum() > .5])
    rise = step(Z, 1.325, 1.405)
    for i in top:
        low = LOW * step(Z[i], 1.17, 1.30)
        N[i, arm] = W[i, arm] * min(1, (low + (.45 - low) * rise[i]) / max(A[i], 1e-9))
        N[i, cl] = W[i, cl] * min(1, (.10 * step(Z[i], 1.15, 1.30) + .02 + .40 * rise[i]) / max(W[i, cl], 1e-9))
        free = 1 - N[i].sum()
        if free > 1e-5:
            a = sum(W[j][spine] / (d + .005) for _, j, d in torso.find_n(X[i], 8))
            N[i, spine] += free * a / a.sum()
    # hem, lining and cloth that lie together move together
    near = kd(top)
    close = {int(i): [(j, np.exp(-(d / .009) ** 2 / 2)) for _, j, d in near.find_range(X[i], .025)] for i in top}
    for _ in range(3):
        V = N.copy()
        for i in top:
            r = step(Z[i], 1.36, 1.40)
            if r < 1:
                j, w = [q[0] for q in close[int(i)]], np.array([q[1] for q in close[int(i)]])
                V[i] = r * N[i] + (1 - r) * (w @ N[j]) / w.sum()
        N = V
    # the skin takes the change of the cloth over it and lets go of it down the arm
    D = N - W
    for i in np.flatnonzero(skin & side & (Z > 1.05)):
        q = near.find_n(X[i], 4)
        w = np.array([1 / (x[2] + .002) for x in q])
        w /= w.sum()
        change = sum(a * D[x[1]] for a, x in zip(w, q))
        if hid[i] and Z[i] < 1.40:
            N[i] = rise[i] * np.maximum(W[i] + change, 0) + (1 - rise[i]) * soft(near, X[i], N)
        else:
            N[i] = np.maximum(W[i] + (1 - step(geo[i], .004, REACH)) * change, 0)

# the armpit: how much each point follows the arm is solved so that the surface bends without corners in six arm positions
G, first = len(key), np.zeros(len(key), int)
first[gid[::-1]] = np.arange(n)[::-1]
P0, Z0 = X[first], Z[first]
rot = lambda d, q: np.array(Vector(d).rotation_difference(Vector(q)).to_matrix())
for s, sign in (('_l', 1), ('_r', -1)):
    arm = [i for i, b in enumerate(names) if b.endswith(s) and b.startswith(('upperarm', 'lowerarm'))]
    other = [i for i in range(len(names)) if i not in arm]
    h = B['upperarm' + s]
    d = (B['lowerarm' + s] - h) / np.linalg.norm(B['lowerarm' + s] - h)
    turns = [rot(d, np.array(q, float) * [sign, 1, 1] / np.linalg.norm(q)) for q in ((1, .12, -.08), (1, .1, .6), (.3, -1, -.1), (.8, -.6, -.1), (.8, .1, -.6), (.15, 0, -1))]
    on = np.array([bool(nb[k]) for k in range(G)]) & (P0[:, 0] * sign > .04) & (Z0 > 1.1) & (Z0 < 1.47)
    t0, w0 = N[first][:, arm].sum(1), W[first][:, arm].sum(1)
    rz = step(Z0, 1.345, 1.385)
    free = on & (geo[first] < .085) & (vis < DEEP) & (rz < 1)
    F = np.flatnonzero(free)
    if not len(F):
        print('ARMPIT', s, 'nothing visible to solve')
        continue
    at = {k: q for q, k in enumerate(F)}
    t = np.where(free, w0, t0)
    rows, rhs = [], []
    for k in np.flatnonzero(on):
        q = [j for j in nb[k] if on[j]]
        if len(q) < 3 or not (free[k] or any(free[j] for j in q)):
            continue
        w = np.array([1 / max(nb[k][j], .003) for j in q])
        w /= w.sum()
        size = np.mean([nb[k][j] for j in q])
        l0 = (w[:, None] * (P0[q] - P0[k])).sum(0)
        for R in turns:
            M = R - np.eye(3)
            r, c = np.zeros((3, len(F))), np.zeros(3)
            for j, x in zip(q, w):
                u = x * (M @ (P0[j] - h))
                if j in at:
                    r[:, at[j]] += u
                else:
                    c += u * t[j]
            v = -(M @ (P0[k] - h)) - KEEP * (M @ l0)
            if k in at:
                r[:, at[k]] += v
            else:
                c += v * t[k]
            rows.append(r / size)
            rhs.append(-c / size)
        r, c = np.zeros((1, len(F))), 0
        for j, x in zip(q + [k], list(w) + [-1]):
            if j in at:
                r[0, at[j]] += x
            else:
                c += x * t[j]
        rows.append(r * SMOOTH)
        rhs.append(np.array([-c * SMOOTH]))
    for k in F:                                     # the top of the shoulder keeps what it had
        r = np.zeros((1, len(F)))
        r[0, at[k]] = .02 + 3 * rz[k]
        rows.append(r)
        rhs.append(r[0, at[k]] * np.array([w0[k]]))
    A, b = np.concatenate(rows), np.concatenate(rhs)
    H, g = A.T @ A, A.T @ b
    x = np.clip(np.linalg.solve(H + 1e-9 * np.eye(len(F)), g), 0, 1)
    pace = 1 / np.linalg.eigvalsh(H)[-1]
    for _ in range(4000):
        x = np.clip(x - pace * (H @ x - g), 0, 1)
    print('ARMPIT', s, 'points solved', len(F), 'share of the arm', x.min().round(2), 'to', x.max().round(2))
    share = N[first].copy()
    a, o = share[:, arm], share[:, other]
    part = lambda v: np.where((v.sum(1) > .05)[:, None], v / np.maximum(v.sum(1, keepdims=True), 1e-9), 0)
    a, o = part(a), part(o)
    for _ in range(40):
        a2, o2 = a.copy(), o.copy()
        for k in F:
            q = list(nb[k])
            for old, new in ((a, a2), (o, o2)):
                v = old[q].sum(0)
                if v.sum() > 0:
                    new[k] = v / v.sum()
        a, o = a2, o2
    for i in np.flatnonzero(skin & free[gid]):
        k = gid[i]
        N[i, arm] = x[at[k]] * a[k]
        N[i, other] = (1 - x[at[k]]) * o[k]
# near the chest the twist bones repeat the upper arm and would push the spine out of the four
for s in ('_l', '_r'):
    u = names.index('upperarm' + s)
    twist = [i for i, b in enumerate(names) if b.startswith('upperarm_twist') and b.endswith(s)]
    T = N[:, [u] + twist].sum(1)
    for i in np.flatnonzero((abs(N - W).max(1) > 1e-3) & (T > 0)):
        v = N[i, twist] * (1 - (0 if cloth[i] else step(T[i], .55, .9)))
        N[i, twist] -= v
        N[i, u] += v.sum()
changed = np.flatnonzero(abs(N - W).max(1) > 1e-3)
set_weights(ob, N, changed)
print('ARMPIT points changed', len(changed), 'cloth', int(cloth[changed].sum()), 'skin', int(skin[changed].sum()))
bpy.ops.wm.save_as_mainfile(filepath=str(out / f'{ob.name}.blend'), copy=True)
export(ob, arm_ob, out / f'{ob.name}.fbx')
