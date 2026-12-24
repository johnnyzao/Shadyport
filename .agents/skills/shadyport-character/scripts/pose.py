"""The character standing, walking and running as in a match, from three sides, plus the bends that break a mesh.
blender -b --factory-startup <game mesh>.blend --python-exit-code 1 -P pose.py -- <out folder> [start0,walk90,run245] [arms,elbow,squat]
Poses recorded in the game are in ../data/poses.npz: start0 start8 start16 walk50 walk90 walk130 run185 run245. Every body uses the same
ones, so two characters can be laid side by side. Prints widths in centimetres and how far the triangles stretch."""
import math
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix, Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from body import *

out, *rest = args()
KEYS = rest[0].split(',') if rest and rest[0] != '-' else ['start0', 'walk90', 'run245']
BENDS = rest[1].split(',') if len(rest) > 1 else ['arms', 'elbow', 'squat']
out = Path(out).resolve()
out.mkdir(parents=True, exist_ok=True)
arm = rig()
arm.data.pose_position = 'REST'
bpy.context.view_layer.update()
obs = [o for o in bpy.data.objects if o.type == 'MESH' and o.vertex_groups and not o.hide_render]
z = np.load(HERE.parent / 'data' / 'poses.npz')
N, pos, F = [str(n) for n in z['names']], z['pos'], np.array([1, -1, 1.])        # the file is in the engine's centimetres
own = {b.name: np.array(arm.matrix_world @ b.head_local) * 100 * F for b in arm.data.bones}
up = {b.name: b.parent.name if b.parent else None for b in arm.data.bones}
body = []
for o in obs:
    W, w = np.zeros((len(o.data.vertices), len(N))), weights(o)
    for g in o.vertex_groups:
        b = g.name
        while b and b not in N:
            b = up.get(b)
        if b:
            W[:, N.index(b)] += w[:, g.index]
    W /= np.maximum(W.sum(1, keepdims=True), 1e-9)
    body.append((o, points(o) * 100 * F, W, np.array([l.vertex_index for l in o.data.loops]),
                 np.array([c.vector[:] for c in o.data.corner_normals]) @ np.linalg.inv(np.array(o.matrix_world.to_3x3())) * F, triangles(o)))
cam = studio(700, 1000)
S = bpy.context.scene


def place(tag, M, J):
    """M turns each bone, J is where its joint ends up."""
    O = np.array([own.get(b, pos[i]) for i, b in enumerate(N)])
    p, line = J[N.index('pelvis')], J[N.index('upperarm_l')] - J[N.index('upperarm_r')]
    a = -math.atan2(line[1], line[0])
    T = np.array([[math.cos(a), math.sin(a), 0], [-math.sin(a), math.cos(a), 0], [0, 0, 1]])
    made = []
    for o, X, W, LV, CN, tri in body:
        Y = np.zeros_like(X)
        for b in range(len(N)):
            i = np.flatnonzero(W[:, b])
            Y[i] += W[i, b][:, None] * ((X[i] - O[b]) @ M[b] + J[b])
        Q = np.einsum('li,lij->lj', CN, np.einsum('vb,bij->vij', W, M)[LV])
        Q /= np.maximum(np.linalg.norm(Q, axis=1, keepdims=True), 1e-9)
        Y, Q = (Y - [p[0], p[1], 0]) @ T, Q @ T
        side = lambda V: np.stack([np.linalg.norm(V[tri[:, i]] - V[tri[:, j]], axis=1) for i, j in ((0, 1), (1, 2), (2, 0))], 1)
        s, small = side(Y) / np.maximum(side(X), 1e-6), side(X).max(1) > .4
        me = o.data.copy()
        if me.shape_keys:
            holder = bpy.data.objects.new('t', me)
            holder.shape_key_clear()
        me.transform(Matrix())
        me.vertices.foreach_set('co', (Y * F / 100).astype('f').ravel())
        me.normals_split_custom_set((Q * F).tolist())
        me.update()
        q = bpy.data.objects.new(f'{o.name} {tag}', me)
        S.collection.objects.link(q)
        made.append(q)
        grip = [i for i, b in enumerate(N) if b.startswith(ARM)]
        trunk = W[:, grip].sum(1) < .5
        width = lambda h, m: round(float(np.ptp(Y[m & (abs(Y[:, 2] - h) < 1.5), 0])), 1) if (m & (abs(Y[:, 2] - h) < 1.5)).any() else None
        print('POSE', tag, o.name, 'stretch p99', np.percentile(s[small], 99).round(2), 'worst', s[small].max().round(2), 'squeeze p1', np.percentile(s[small], 1).round(2),
              ' trunk/total width', {h: (width(h, trunk), width(h, trunk | True)) for h in (135, 125, 115, 105)})
    for o in obs:
        o.hide_render = True
    for n, a in (('front', 0), ('quarter', 40), ('back', 180)):
        shot(cam, (0, 0, .95), a, 2.1, out / f'{tag}-{n}.png')
    for q in made:
        bpy.data.objects.remove(q)


for k in KEYS:
    m = z['M'][[str(x) for x in z['keys']].index(k)]
    place(k, m[:, :3], np.einsum('bi,bij->bj', pos, m[:, :3]) + m[:, 3])


def bend(turns):
    """Local turns of joints at rest, each carrying the bones below."""
    M, J = {}, {}

    def go(b):
        if b in M:
            return
        p = up.get(b)
        if p:
            go(p)
        r = turns.get(b, np.eye(3))
        M[b] = r @ M[p] if p else r
        J[b] = (own[b] - own[p]) @ M[p] + J[p] if p else own[b]
    for b in own:
        go(b)
    I = np.eye(3)
    return np.array([M.get(b, I) for b in N]), np.array([J.get(b, pos[i]) for i, b in enumerate(N)])


def turn(axis, degrees):
    return np.array(Matrix.Rotation(math.radians(degrees), 3, Vector(axis))).T


def toward(s, d):
    a, d = own['lowerarm' + s] - own['upperarm' + s], np.array(d, float) * [1 if s == '_l' else -1, 1, 1]
    return np.array(Vector(a).rotation_difference(Vector(d)).to_matrix()).T


KIND = dict(arms=[('arms-level', {'upperarm' + s: toward(s, (1, .1, .08)) for s in ('_l', '_r')}), ('arms-up', {'upperarm' + s: toward(s, (.8, .1, .8)) for s in ('_l', '_r')}),
                  ('arms-forward', {'upperarm' + s: toward(s, (.3, 1, -.1)) for s in ('_l', '_r')}), ('arms-down', {'upperarm' + s: toward(s, (.15, 0, -1)) for s in ('_l', '_r')})],
            elbow=[('elbow', {'lowerarm' + s: turn(np.cross(own['lowerarm' + s] - own['upperarm' + s], [0, 1, 0]), 80) for s in ('_l', '_r')})],
            squat=[('squat', {**{'thigh' + s: turn((1, 0, 0), 75) for s in ('_l', '_r')}, **{'calf' + s: turn((1, 0, 0), -95) for s in ('_l', '_r')}})])
for b in BENDS:
    for tag, t in KIND.get(b, []):
        place(tag, *bend(t))
