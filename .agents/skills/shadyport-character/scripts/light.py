"""The approved sculpt becomes the light skin of the game: hidden inside removed, triangles spent by region, sculpt normals kept.
blender -b --factory-startup <sculpt>.blend --python-exit-code 1 -P light.py -- "<skin>" "<eyes>" <out>.blend [triangles] [head share]
Default 9000 triangles for the bare skin with 3300 of them on the head; clothes, eyes, lashes and hair need the rest of the 12 388.
The skin becomes `Light skin`. Every other object stays, so the next script can still read the sculpt."""
import json
import sys
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils import Vector
from mathutils.interpolate import poly_3d_calc

sys.path.insert(0, str(Path(__file__).resolve().parent))
from body import *

skin, eyes, out, *rest = args()
TOTAL = int(rest[0]) if rest else 9000
HEAD = int(rest[1]) if len(rest) > 1 else 3300
D, S = bpy.data.objects, bpy.context.scene
hi, ey, arm = D[skin], D[eyes], rig()
arm.data.pose_position = 'REST'
bpy.context.view_layer.update()
marks = Marks(arm, hi, ey)
HP, HT, EP, ET = points(hi), triangles(hi), points(ey), triangles(ey)
both = tree(np.r_[HP, EP], np.r_[HT, ET + len(HP)])

low = hi.copy()
low.data = hi.data.copy()
low.name = low.data.name = 'Light skin'
S.collection.objects.link(low)
low.modifiers.clear()
bm = bmesh.new()
bm.from_mesh(low.data)
M = low.matrix_world
# inside of the mouth, the nose and the lids: faces that see no open air. One hidden row stays, so the edges still turn inwards
rng = np.random.default_rng(2)
R = rng.normal(size=(90, 3))
R /= np.linalg.norm(R, axis=1)[:, None]
bm.faces.ensure_lookup_table()
C = np.array([M @ f.calc_center_median() for f in bm.faces])
Q = marks.canon(C)
N3 = M.to_3x3()
dead = set()
for i in np.flatnonzero((Q[:, 1] < -.02) & (abs(Q[:, 0]) < .062) & (Q[:, 2] < 1.74) & (Q[:, 2] > 1.58)):
    f = bm.faces[i]
    n = (N3 @ f.normal).normalized()
    o = Vector(C[i]) + n * 2e-4
    if both.ray_cast(o, n, .6)[0] is not None and not any(both.ray_cast(o, Vector(r), .6)[0] is None for r in R[R @ np.array(n) > .03]):
        dead.add(f)
front, keep = set(bm.faces) - dead, set()
for _ in range(2):
    keep |= {f for f in dead - keep if any(g in front or g in keep for v in f.verts for g in v.link_faces)}
bmesh.ops.delete(bm, geom=list(dead - keep), context='FACES')
bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
seed = max(bm.verts, key=lambda v: v.co.z)
seen, todo = {seed}, [seed]
while todo:
    for e in todo.pop().link_edges:
        for q in e.verts:
            if q not in seen:
                seen.add(q)
                todo.append(q)
bmesh.ops.delete(bm, geom=[v for v in bm.verts if v not in seen], context='VERTS')
bmesh.ops.triangulate(bm, faces=bm.faces[:])
bm.to_mesh(low.data)
bm.free()
print('LIGHT hidden faces removed', len(dead - keep), 'left', len(low.data.polygons), flush=True)

NAMES = ['lids', 'nose', 'mouth', 'ears', 'rest of the head', 'hands', 'joints', 'body', 'feet']
SHARE = [.24, .10, .15, .18, .33]                       # of the head
BODY = dict(hands=.42, joints=.26, body=.29, feet=.03)  # of the rest


def region(ob):
    P = marks.canon(points(ob))
    x, y, z = P.T
    u = abs(x)
    r = np.full(len(P), 7)
    for c, w in ((1.44, .07), (1.22, .05), (.93, .07), (.50, .06)):     # shoulder, elbow, hip, knee keep their loops
        r[abs(z - c) < w] = 6
    r[shares(ob, FINGERS) > .5] = 5
    r[z < .10] = 8                                      # feet live inside shoes. For a barefoot character raise their share
    h = z > 1.578
    r[h] = 4
    r[h & (u > .0665) & (z > 1.63) & (z < 1.745) & (y > -.045) & (y < .03)] = 3
    r[h & (z < 1.655) & (z > 1.612) & (u < .036) & (y < -.085)] = 2
    r[h & (z < 1.70) & (z >= 1.655) & (u < .026) & (y < -.105)] = 1
    r[h & (((u - .0335) / .026) ** 2 + ((z - 1.7150) / .0155) ** 2 < 1) & (y < -.07)] = 0
    return r


quota = [int(HEAD * s) for s in SHARE] + [int((TOTAL - HEAD) * BODY[k]) for k in ('hands', 'joints', 'body', 'feet')]
bpy.context.view_layer.objects.active = low
graph = bpy.context.evaluated_depsgraph_get
for k in (7, 8, 6, 5, 4, 3, 1, 2, 0):
    for _ in range(12):
        r, T = region(low), triangles(low)
        n = int((np.sort(r[T], 1)[:, 1] == k).sum())
        if n <= quota[k] * 1.01:
            break
        g = low.vertex_groups.new(name='_thin')
        for i in np.flatnonzero(r == k):
            g.add([int(i)], 1., 'REPLACE')
        m = low.modifiers.new('thin', 'DECIMATE')
        m.vertex_group, m.vertex_group_factor = '_thin', 1.
        m.ratio = (len(T) - (n - max(quota[k], int(n * .45)))) / len(T)     # in halves: the surface is followed better
        me = bpy.data.meshes.new_from_object(low.evaluated_get(graph()), preserve_all_data_layers=True, depsgraph=graph())
        low.modifiers.clear()
        low.data = me
        low.vertex_groups.remove(low.vertex_groups['_thin'])
    print('LIGHT', NAMES[k], n, 'of', quota[k], flush=True)

# four bones at most, adding up to one
bones = {b.name for b in arm.data.bones}
names = [g.name for g in low.vertex_groups]
for v in low.data.vertices:
    q = sorted(((g.weight, g.group) for g in v.groups if names[g.group] in bones), reverse=True)[:4]
    for i in [g.group for g in v.groups]:
        low.vertex_groups[i].remove([v.index])
    t = sum(w for w, _ in q)
    assert t > 0, 'a point without a bone'
    for w, i in q:
        low.vertex_groups[i].add([v.index], w / t, 'REPLACE')
# the light mesh is shaded with the normals of the sculpt
hN = np.array([v.normal[:] for v in hi.data.vertices])
ht, P, nr = tree(HP, HT), points(low), []
for p in low.data.polygons:
    p.use_smooth = True
low.data.update()
for p, v in zip(P, low.data.vertices):
    c, _, i, _ = ht.find_nearest(Vector(p))
    w = poly_3d_calc([Vector(HP[j]) for j in HT[i]], c)
    q = sum(a * hN[j] for a, j in zip(w, HT[i]))
    n = np.array(v.normal)
    f = ease((q @ n / (np.linalg.norm(q) + 1e-9) - .15) / .3)       # where the sculpt folds the other way, its own normal
    q = n * (1 - f) + q * f
    nr.append(tuple(q / np.linalg.norm(q)))
low.data.normals_split_custom_set_from_vertices(nr)
m = low.modifiers.new('Armature', 'ARMATURE')
m.object = arm

T = triangles(low)
lt = tree(P, T)
step = max(1, len(HP) // 12000)
air = np.array([ht.ray_cast(Vector(p + n * 5e-4), Vector(n), .02)[0] is None for p, n in zip(HP[::step], hN[::step])])
d = np.array([lt.find_nearest(Vector(p))[3] for p in HP[::step]]) * 1000
z = marks.canon(HP[::step])
face = air & (z[:, 2] > 1.6) & (z[:, 1] < -.05)
print('LIGHT', json.dumps(dict(triangles=len(T), points=len(P), head=int((marks.canon(P)[:, 2][T].mean(1) > 1.578).sum()),
      mm_off_all=np.percentile(d[air], [50, 95]).round(2).tolist(), mm_off_face=np.percentile(d[face], [50, 95]).round(2).tolist())))
bpy.ops.wm.save_as_mainfile(filepath=str(Path(out).resolve()), copy=True)
cam = studio()
for o in D:
    if o.type == 'MESH':
        o.hide_render = o not in (low, ey)
e = Vector((0, marks.eye[1] + .02, marks.eye[2] - .02))
prefix = str(Path(out).resolve().with_suffix(''))
views = [('front', (0, 0, marks.crown / 2), 0, marks.crown * 1.08), ('face', e, 0, .30), ('three-quarter', e, 40, .30), ('side', e, 90, .30)]
for tag, obs in (('light', (low, ey)), ('sculpt', (hi, ey))):
    for o in D:
        if o.type == 'MESH':
            o.hide_render = o not in obs
    for n, c, a, s in views:
        shot(cam, c, a, s, f'{prefix}-{n}-{tag}.png')
