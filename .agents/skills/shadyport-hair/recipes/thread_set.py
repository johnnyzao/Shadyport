"""Highlight density for a cut in two tones, in a third UV set called Thread. Shape and the first two sets stay as they are.
blender -b --factory-startup --python-exit-code 1 -P thread_set.py -- <near level .npz> <folder with the FBX> <SM_Name> <out folder> [low,high]
low,high is the range of density: .45,.74 for the Boxer, .22,.58 for the Mullet. Run it last: exporting the cut again loses the set."""
import sys
from pathlib import Path
import bpy
import numpy as np
from mathutils.kdtree import KDTree

near, src, name, out, *span = sys.argv[sys.argv.index('--') + 1:]
low, high = map(float, (span[0] if span else '.45,.74').split(','))
Path(out).mkdir(parents=True, exist_ok=True)


def pieces(n, F):
    c = np.arange(n)
    while True:
        m, old = c[F].min(1), c.copy()
        for j in range(3):
            np.minimum.at(c, F[:, j], m)
        c = c[c]
        if (old == c).all():
            return np.unique(c, return_inverse=True)[1].ravel()


z = np.load(near)
V = z['V']
c = pieces(len(V), z['F'])
k = c.max() + 1
y = np.array([V[c == i, 1].mean() for i in range(k)]) * 100 + 1.5
d = np.random.default_rng(4).uniform(low, high, k)
D = np.clip(np.where(y < -1, d + .14, d), 0, .98)[c]        # a little more round the face
tree = KDTree(len(V))
for i, p in enumerate(V):
    tree.insert(p, i)
tree.balance()
for lv in range(4):
    s = f'_{lv}' if lv else ''
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    bpy.ops.import_scene.fbx(filepath=str((Path(src) / f'{name}{s}.fbx').resolve()))
    ob = [o for o in bpy.data.objects if o.type == 'MESH'][0]
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    me = ob.data
    P = np.array([v.co for v in me.vertices])
    F = np.array([p.vertices[:] for p in me.polygons])
    slot = [m.name.split('.')[0] for m in me.materials].index('Hair_Cards')
    hair = np.array([p.material_index == slot for p in me.polygons])
    w = np.unique(np.round(P, 6), axis=0, return_inverse=True)[1].ravel()       # files split a lock at its seams
    q = pieces(w.max() + 1, w[F])[w]
    e = np.zeros((len(F) * 3, 2), 'f')
    m = np.zeros(len(P))
    for i in np.unique(q[F[hair]]):
        v = np.flatnonzero(q == i)
        u, n = np.unique(D[[tree.find(P[j])[1] for j in v]], return_counts=True)
        m[v] = u[n.argmax()]
    h = np.repeat(hair, 3)
    e[h, 0] = m[F.ravel()][h]
    me.uv_layers.new(name='Thread').data.foreach_set('uv', e.ravel())
    print('THREADS', name, lv, 'triangles', len(F), 'locks', len(np.unique(q[F[hair]])), 'density', e[h, 0].min().round(2), e[h, 0].max().round(2), [u.name for u in me.uv_layers])
    bpy.ops.export_scene.fbx(filepath=str((Path(out) / f'{name}{s}.fbx').resolve()), use_selection=True, axis_forward='-Z', axis_up='Y', mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False)
