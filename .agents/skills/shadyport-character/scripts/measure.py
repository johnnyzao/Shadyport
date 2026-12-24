"""Widths, depths and lengths of a body in centimetres, cut across each limb. Numbers to compare two bodies or two versions.
blender -b --factory-startup <file>.blend --python-exit-code 1 -P measure.py -- "<skin or whole body>" [more objects]"""
import sys
from pathlib import Path

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from body import *

obs, arm = [bpy.data.objects[n] for n in args()], rig()
B = {b.name: np.array(arm.matrix_world @ b.head_local) for b in arm.data.bones}
tri = np.concatenate([points(o)[triangles(o)] for o in obs])


def cut(p, n, r):
    s = (tri - p) @ n
    m = (s.min(1) < 0) & (s.max(1) >= 0)
    a, s, out = tri[m], s[m], []
    for i, j in ((0, 1), (1, 2), (2, 0)):
        k = (s[:, i] < 0) != (s[:, j] < 0)
        f = s[k, i] / (s[k, i] - s[k, j])
        out.append(a[k, i] + f[:, None] * (a[k, j] - a[k, i]))
    out = np.concatenate(out)
    return out[np.linalg.norm(out - p, axis=1) < r]


def limb(name, a, b, r):
    p, q = B[a], B[b]
    n = (q - p) / np.linalg.norm(q - p)
    e = np.cross(n, [0, 1, 0])
    e /= np.linalg.norm(e)
    f, row = np.cross(n, e), []
    for t in (.15, .35, .55, .75, .92):
        c = p + (q - p) * t
        for _ in range(4):
            P = cut(c, n, r)
            if len(P) < 6:
                break
            u, v = (P - c) @ e, (P - c) @ f
            c = c + e * (u.min() + u.max()) / 2 + f * (v.min() + v.max()) / 2
        row.append(f'{np.ptp((P - c) @ e) * 100:.1f}x{np.ptp((P - c) @ f) * 100:.1f}' if len(P) > 5 else '-')
    print(f'SIZE {name:10} length {np.linalg.norm(q - p) * 100:5.1f}   thickness ' + '  '.join(row))


H = tri[:, :, 2].max()
print(f'SIZE height {H * 100:.1f}   head {(H - B["head"][2]) * 100:.1f}   shoulders {abs(B["upperarm_l"][0] - B["upperarm_r"][0]) * 100:.1f}   triangles {len(tri)}')
for name, z in dict(neck=B['neck_01'][2] + .03, chest=B['spine_05'][2], waist=B['spine_03'][2], hips=B['thigh_l'][2]).items():
    P = cut(np.array([0, 0, z]), np.array([0, 0, 1.]), 9)
    P = P[abs(P[:, 0]) < .24]
    print(f'SIZE {name:10} width {np.ptp(P[:, 0]) * 100:5.1f}   depth {np.ptp(P[:, 1]) * 100:5.1f}')
limb('upper arm', 'upperarm_l', 'lowerarm_l', .11)
limb('forearm', 'lowerarm_l', 'hand_l', .09)
limb('thigh', 'thigh_l', 'calf_l', .13)
limb('calf', 'calf_l', 'foot_l', .12)
