"""Shapes our own licensed base into a new body from a table of numbers, moves the skeleton with it and welds the skin into one surface.
blender -b --factory-startup <our base>.blend --python-exit-code 1 -P sculpt.py -- <recipe>.json <out>.blend
../data/hush-sculpt.json is a complete recipe, the one of Hush. Distances are millimetres on the body being shaped, Z up, face towards -Y.

skin       objects that become one welded skin, the body first. Every other mesh of the scene follows the same moves
drop       objects of the base that are not wanted
mix        shape keys of the base and how much of each
shoulders  how far arms, hands and their bones move in on each side
width      [[heights], [factors]] of the trunk
arms, legs factor of the thickness at upperarm-lowerarm-hand and thigh-calf-foot, measured round the bones, so the length stays
head       [side, depth, height] factors, about head_from, from the height head_start = [height, soft]
moves      soft pushes: at and reach are [side, height] (null = everywhere), move is [out, back, up], scale works about the middle line.
           on = trunk (no limbs) | body (no arms) | head | neck (below the head) | collar (all but the skull). front, back = [distance, soft] limits it to that side of the body
smooth     where small waves go: same fields plus out = [distance, soft] and amount. Open edges never move"""
import json
import sys
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from body import *

recipe, out = args()[:2]
R = json.loads(Path(recipe).read_text(encoding='utf8'))
arm, D = rig(), bpy.data.objects
for n in R.get('drop', []):
    D.remove(D[n], do_unlink=True)
bone = {b.name: np.array(arm.matrix_world @ b.head_local) for b in arm.data.bones}
SHIFT = R.get('shoulders', 0) / 1000


def zone(o, x, y, z):
    w, u = np.ones(len(x)), abs(x)
    for a, v in ((0, u), (1, z)):
        if o.get('at', [None, None])[a] is not None:
            w = w * bump(v, o['at'][a] / 1000, o['reach'][a] / 1000)
    for k, v in (('front', -y), ('back', y), ('out', u)):
        if k in o:
            w = w * ease((v - o[k][0] / 1000) / (o[k][1] / 1000))
    return w


def limb(P, joints, thick):
    """Thickness round a chain of joints."""
    best, C, F, n = np.full(len(P), 9.), np.zeros_like(P), np.ones(len(P)), len(joints) - 1
    for i in range(n):
        a, ab = joints[i], joints[i + 1] - joints[i]
        t = np.clip(((P - a) @ ab) / (ab @ ab), -9 if i == 0 else 0, 9 if i == n - 1 else 1)
        q = a + t[:, None] * ab
        d = np.linalg.norm(P - q, axis=1)
        m = d < best
        best[m], C[m] = d[m], q[m]
        F[m] = (thick[i] + (thick[i + 1] - thick[i]) * np.clip(t, 0, 1))[m]
    return (C - P) * (1 - F)[:, None]


def deform(P, wa, wl, wh):
    x, y, z = P.T
    s, d = np.sign(x), np.zeros_like(P)
    start, soft = R.get('head_start', [1570, 70])
    h = ease((z - start / 1000) / (soft / 1000))
    part = dict(trunk=(1 - wa) * (1 - wl), body=1 - wa, head=h, neck=1 - h, collar=1 - wh)
    if 'width' in R:
        d[:, 0] += x * (np.interp(z, np.array(R['width'][0]) / 1000, R['width'][1]) - 1) * (1 - wa) * (1 - wl * .6)
    d[:, 0] -= s * SHIFT * wa
    for sign, k in ((1, '_l'), (-1, '_r')):
        m = (x * sign > 0).astype(float)
        if 'arms' in R:
            d += limb(P, [bone[n + k] for n in ('upperarm', 'lowerarm', 'hand')], R['arms']) * (wa * m)[:, None]
        if 'legs' in R:
            d += limb(P, [bone[n + k] for n in ('thigh', 'calf', 'foot')], R['legs']) * (wl * m * ease((z - .05) / .08))[:, None]
    if 'head' in R:
        d += (P - np.array([0, bone['head'][1], R['head_from'] / 1000])) * (np.array(R['head']) - 1) * h[:, None]
    for o in R.get('moves', []):
        w = zone(o, x, y, z) * part[o['on']]
        v = np.array(o.get('move', [0, 0, 0])) / 1000
        d += w[:, None] * v * np.c_[s, s * 0 + 1, s * 0 + 1]
        d[:, 0] += w * x * o.get('scale', 0)
    return P + d


for ob in [o for o in D if o.type == 'MESH']:
    me = ob.data
    M = np.array(ob.matrix_world)
    keys = me.shape_keys.key_blocks if me.shape_keys else None
    if keys:
        read = lambda k: np.array([v.co for v in keys[k].data])
        missing = [k for k in R.get('mix', {}) if k not in keys]
        if missing and ob.name in R['skin']:
            raise SystemExit(f'{ob.name} has no shape {missing}')
        b = read('Basis')
        L = b + sum((w * (read(k) - b) for k, w in R.get('mix', {}).items() if k in keys), np.zeros_like(b))
        ob.shape_key_clear()
    else:
        L = np.array([v.co for v in me.vertices])
    Q = deform(L @ M[:3, :3].T + M[:3, 3], shares(ob, ARM), shares(ob, LEG), shares(ob, ('head',)))
    me.vertices.foreach_set('co', ((Q - M[:3, 3]) @ np.linalg.inv(M[:3, :3]).T).astype('f').ravel())
    if me.has_custom_normals:
        with bpy.context.temp_override(object=ob, active_object=ob, selected_objects=[ob]):
            bpy.ops.mesh.customdata_custom_splitnormals_clear()
    me.update()

# the bones of the arms go with the shoulders
only(arm)
bpy.ops.object.mode_set(mode='EDIT')
back = arm.matrix_world.inverted().to_3x3()
for b in arm.data.edit_bones:
    b.use_connect = False
for b in arm.data.edit_bones:
    side = 1 if b.name.endswith('_l') else -1 if b.name.endswith('_r') else 0
    if side and b.name.startswith(ARM + ('ik_hand',)):
        v = back @ Vector((-side * SHIFT, 0, 0))
        b.head += v
        b.tail += v
bpy.ops.object.mode_set(mode='OBJECT')

# one continuous skin
skin = [D[n] for n in R['skin']]
if len(skin) > 1:
    for q in skin:
        q.hide_set(False)
    only(skin[0])
    for q in skin[1:]:
        q.select_set(True)
    bpy.ops.object.join()
ob = skin[0]
ob.name = R['name']
bm = bmesh.new()
bm.from_mesh(ob.data)
before = len(bm.verts)
bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=4e-6)
bm.verts.index_update()
C, M = np.array([v.co for v in bm.verts]), np.array(ob.matrix_world)
W = C @ M[:3, :3].T + M[:3, 3]
E = np.array([[v.index for v in e.verts] for e in bm.edges])
near = np.maximum(np.bincount(E.ravel(), minlength=len(C)), 1)[:, None]
mask = sum((o['amount'] * zone(o, *W.T) for o in R.get('smooth', [])), np.zeros(len(C)))
for e in bm.edges:
    if e.is_boundary:
        mask[[v.index for v in e.verts]] = 0
for _ in range(40):
    a = np.zeros_like(C)
    np.add.at(a, E[:, 0], C[E[:, 1]])
    np.add.at(a, E[:, 1], C[E[:, 0]])
    C += (a / near - C) * mask[:, None] * .6
for v, c in zip(bm.verts, C):
    v.co = c
bmesh.ops.join_triangles(bm, faces=bm.faces[:], cmp_uvs=True, cmp_materials=True, angle_face_threshold=.6, angle_shape_threshold=.8)
for f in bm.faces:
    f.smooth = True
for e in bm.edges:
    e.smooth = True
deform_layer = bm.verts.layers.deform.active
print(f"SCULPT {ob.name}: {before} points welded to {len(bm.verts)}, {len(bm.faces)} faces, crown {W[:, 2].max() * 100:.1f} cm, "
      f"edges shared by more than two faces {sum(len(e.link_faces) > 2 for e in bm.edges)}, points without a bone {sum(not v[deform_layer] for v in bm.verts)}")
bm.to_mesh(ob.data)
bm.free()
bpy.ops.wm.save_as_mainfile(filepath=str(Path(out).resolve()), copy=True)
