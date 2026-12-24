"""Face types as shapes of the finished game mesh, made with soft moves of the approved head: no new mesh, texture or triangle.
blender -b --factory-startup <game mesh>.blend --python-exit-code 1 -P faces.py -- <faces>.json <eye x,y,z> <out folder>
faces.json: {"Mediterranean": {"bridge": {"move": [side, forward, up], "scale": {"x": 0.2}}, ...}, ...}, millimetres on a head like Hush's; -Y is forward.
Shapes are called Face01, Face02... in the order of the file. Beards, lashes and hair of the same head must go through `move` as well."""
import json
import sys
from pathlib import Path

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from body import *

# centre and reach, x being the distance from the middle
REGION = dict(bridge=((0, -137, 1712), (13, 16, 15)), dorsum=((0, -147, 1692), (15, 16, 13)), tip=((0, -152, 1674), (17, 17, 10)), wing=((15, -133, 1672), (9, 14, 9)),
              upper=((0, -137, 1645), (27, 14, 7)), lower=((0, -134, 1632), (26, 14, 8)), corner=((25, -122, 1638), (10, 14, 10)), chin=((0, -128, 1609), (24, 24, 15)),
              jaw=((57, -60, 1632), (20, 38, 24)), cheek=((59, -98, 1689), (20, 26, 16)), hollow=((50, -98, 1654), (16, 24, 14)), brow=((30, -128, 1732), (30, 16, 9)),
              lidtop=((32, -117, 1722), (17, 14, 6)), lidout=((46, -108, 1714), (8, 12, 8)), lidlow=((32, -117, 1703), (16, 14, 6)), temple=((70, -70, 1735), (16, 34, 20)))
STRENGTH, LIDS = 1.75, 1.15             # the lids stay close to the eyeball


def move(marks, P, face):
    p = marks.canon(P) * 1000
    x, s = abs(p[:, 0]), np.sign(p[:, 0])
    q, D = np.c_[x, p[:, 1:]], np.zeros_like(p)
    side = np.tanh(x / 4)               # a sideways move fades to nothing in the middle
    for n, o in face.items():
        c, r = map(np.array, REGION[n])
        k = LIDS if n.startswith('lid') else STRENGTH
        w = np.exp(-(((q - c) / r) ** 2).sum(1) * 1.1)
        D += w[:, None] * np.array(o.get('move', (0, 0, 0))) * k * np.c_[side, side * 0 + 1, side * 0 + 1]
        for a, v in o.get('scale', {}).items():
            a = 'xyz'.index(a)
            D[:, a] += w * v * k * (q[:, a] - c[a])
    # nothing moves at the neck, under the hair or at the ears
    f = np.clip((p[:, 2] - 1586) / 16, 0, 1) * np.clip((1768 - p[:, 2]) / 22, 0, 1) * np.clip((-p[:, 1] - 12) / 30, 0, 1)
    D *= (f * f * (3 - 2 * f))[:, None]
    D[:, 0] *= s
    return P + D / 1000 / marks.wide


if __name__ == '__main__':
    table, eye, out = args()[:3]
    table, eye, out = json.loads(Path(table).read_text(encoding='utf8')), np.array([float(v) for v in eye.split(',')]), Path(out).resolve()
    out.mkdir(parents=True, exist_ok=True)
    arm = rig()
    ob = max((o for o in bpy.data.objects if o.type == 'MESH'), key=lambda o: len(o.data.vertices))
    me, P, T = ob.data, points(ob), triangles(ob)
    marks = Marks(arm, ob, eye)
    detail = np.zeros(len(P), bool)
    for t in me.loop_triangles:
        if me.materials[t.material_index].name.endswith('Detail'):
            detail[list(t.vertices)] = True
    ball = detail & (np.linalg.norm(np.c_[abs(P[:, 0]), P[:, 1:]] - eye, axis=1) < .0165)      # eyeballs keep their shape
    if not ball.any():
        raise SystemExit('no eyeball found at that place')
    if not me.shape_keys:
        ob.shape_key_add(name='Basis')
    M = np.array(ob.matrix_world)
    inv = np.linalg.inv(M[:3, :3])
    big = np.linalg.norm(np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]), axis=1) > 1e-7
    normal = lambda V: (lambda a: a / np.maximum(np.linalg.norm(a, axis=1), 1e-15)[:, None])(np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]))
    keys = []
    for i, (n, face) in enumerate(table.items(), 1):
        Q = move(marks, P, face)
        Q[ball] = P[ball]
        k = me.shape_keys.key_blocks.get(f'Face{i:02}') or ob.shape_key_add(name=f'Face{i:02}', from_mix=False)
        k.data.foreach_set('co', ((Q - M[:3, 3]) @ inv.T).astype('f').ravel())
        k.value = 0
        keys.append((n, k))
        d = np.linalg.norm(Q - P, axis=1) * 1000
        print(f'FACE {k.name} {n}: moves up to {d.max():.1f} mm, triangles turned over {int(((normal(P) * normal(Q)).sum(1)[big] < .2).sum())}')
    bpy.ops.wm.save_as_mainfile(filepath=str(out / f'{ob.name}.blend'), copy=True)
    export(ob, arm, out / f'{ob.name}.fbx')
    cam = studio(420, 480)
    arm.data.pose_position = 'REST'
    for m in ob.modifiers:
        m.show_render = True
    for n, k in [('As approved', None)] + keys:
        for _, j in keys:
            j.value = float(j == k)
        for v, a in (('front', 0), ('quarter', 40), ('side', 90)):
            shot(cam, (0, eye[1] + .02, eye[2] - .02), a, .28, out / f'{n}-{v}.png')
