"""Clothes replace the skin they hide. Skin deep under the cloth is deleted; the strip left at each opening takes the weights of the
cloth over it and sinks a little, so nothing shows through when the body moves.
blender -b --factory-startup <file>.blend --python-exit-code 1 -P cover.py -- "<skin>" "<cloth>[,<cloth>...]" <out>.blend [keep cm] [sink mm]
Marks the hidden points in the attribute `covered`, which armpits.py reads. Always look at the result bent, not only at rest."""
import sys
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from body import *

skin, cloth, out, *rest = args()
KEEP = float(rest[0]) / 100 if rest else .03
SINK = float(rest[1]) / 1000 if len(rest) > 1 else .0015
D = bpy.data.objects
sk, clothes = D[skin], [D[n] for n in cloth.split(',')]
me = sk.data
P, T = [], []
names = [g.name for g in sk.vertex_groups]
for c in clothes:
    for g in c.vertex_groups:
        if g.name not in names:
            sk.vertex_groups.new(name=g.name)
            names.append(g.name)
CW, n0 = [], 0
for c in clothes:
    p, t, w = points(c), triangles(c), weights(c)
    f = np.zeros((len(p), len(names)))
    f[:, [names.index(g.name) for g in c.vertex_groups]] = w
    P.append(p)
    T.append(t + n0)
    CW.append(f)
    n0 += len(p)
P, T, CW = np.concatenate(P), np.concatenate(T), np.concatenate(CW)
FN = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
near = tree(P, T)
X = points(sk)
N = np.empty(len(X) * 3)
me.vertices.foreach_get('normal', N)
N = N.reshape(-1, 3) @ np.array(sk.matrix_world.to_3x3()).T


def over(p, n, reach=.04, back=.003):
    """The outward side of the cloth over this point, past any lining."""
    q, left, gone = Vector(p - n * back), reach + back, 0.
    for _ in range(6):
        h = near.ray_cast(q, Vector(n), left)
        if h[0] is None or left <= 0:
            return None
        gone += h[3]
        if FN[h[2]] @ n > 0 and gone > back / 2:
            return h[2], np.array(h[0])
        q, left, gone = h[0] + Vector(n) * 2e-5, left - h[3] - 2e-5, gone + 2e-5
    return None


hit = [over(p, n) for p, n in zip(X, N)]
hid = np.array([h is not None for h in hit])
seen = np.flatnonzero(~hid)
if not len(seen) or not hid.any():
    raise SystemExit(f'{int(hid.sum())} of {len(hid)} points under the cloth: check which objects were given')
from mathutils.kdtree import KDTree
kd = KDTree(len(seen))
for i in seen:
    kd.insert(X[i], int(i))
kd.balance()
far = np.array([kd.find(p)[2] if h else 0. for p, h in zip(X, hid)])
W = weights(sk)
moved = X.copy()
for i in np.flatnonzero(hid):
    t, p = hit[i]
    A = P[T[t]]
    u = np.linalg.lstsq(np.stack([A[1] - A[0], A[2] - A[0]], 1), p - A[0], rcond=None)[0]
    b = np.clip([1 - u.sum(), *u], 0, 1)
    k = ease(far[i] / .02)
    W[i] = (1 - k) * W[i] + k * (b / b.sum() @ CW[T[t]])
    moved[i] -= N[i] * SINK * k
normals = np.array([c.vector[:] for c in me.corner_normals])
set_weights(sk, W, np.flatnonzero(hid))
inv = np.array(sk.matrix_world.inverted())
step = (moved - X) @ inv[:3, :3].T
for k in (me.shape_keys.key_blocks if me.shape_keys else []):
    for i in np.flatnonzero(hid):
        k.data[i].co = Vector(np.array(k.data[i].co) + step[i])
co = np.empty(len(X) * 3)
me.vertices.foreach_get('co', co)
me.vertices.foreach_set('co', (co.reshape(-1, 3) + step).ravel())
a = me.attributes.get('covered') or me.attributes.new('covered', 'BOOLEAN', 'POINT')
a.data.foreach_set('value', hid)
keep = me.attributes.new('keep_normal', 'FLOAT_VECTOR', 'CORNER')
keep.data.foreach_set('vector', normals.astype('f').ravel())
bm = bmesh.new()
bm.from_mesh(me)
bm.verts.ensure_lookup_table()
deep = [f for f in bm.faces if all(hid[v.index] and far[v.index] > KEEP for v in f.verts)]
bmesh.ops.delete(bm, geom=deep, context='FACES')
bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
bm.to_mesh(me)
bm.free()
me.normals_split_custom_set([tuple(d.vector) for d in me.attributes['keep_normal'].data])
me.attributes.remove(me.attributes['keep_normal'])
total = sum(len(triangles(o)) for o in [sk] + clothes)
print('COVER points under the cloth', int(hid.sum()), 'of', len(hid), 'triangles removed', len(deep), 'skin and cloth now', total, 'of', BUDGET)
bpy.ops.wm.save_as_mainfile(filepath=str(Path(out).resolve()), copy=True)
