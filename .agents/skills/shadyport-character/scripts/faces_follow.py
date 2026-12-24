"""Beards and anything else rigid on the face, once per face type, moved by the same function as the skin.
blender -b --factory-startup <game mesh>.blend --python-exit-code 1 -P faces_follow.py -- <faces>.json <eye x,y,z> <out folder> <Name0>.npz [...]
Reads V (metres) and N of the levels drawn by the hair skill and writes <Name>1<level>.npz, <Name>2<level>.npz... in the order of the file."""
import json
import sys
from pathlib import Path

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from body import *
from faces import move

table, eye, out, *files = args()
table, eye, out = json.loads(Path(table).read_text(encoding='utf8')), np.array([float(v) for v in eye.split(',')]), Path(out)
out.mkdir(parents=True, exist_ok=True)
marks = Marks(rig(), max((o for o in bpy.data.objects if o.type == 'MESH'), key=lambda o: len(o.data.vertices)), eye)
H = .0002
for f in map(Path, files):
    z = dict(np.load(f))
    V, N = z['V'].astype(float), z['N'].astype(float)
    far = 0
    for i, face in enumerate(table.values(), 1):
        J = np.stack([(move(marks, V + H * a, face) - move(marks, V - H * a, face)) / (2 * H) for a in np.eye(3)], 2)
        n = np.linalg.solve(np.transpose(J, (0, 2, 1)), N[..., None])[..., 0]
        W = move(marks, V, face)
        far = max(far, np.linalg.norm(W - V, axis=1).max())
        np.savez(out / f'{f.stem[:-1]}{i}{f.stem[-1]}.npz', **(z | dict(V=W, N=n / np.linalg.norm(n, axis=1)[:, None])))
    print(f'FOLLOW {f.stem}: {len(table)} face types, moves up to {far * 1000:.1f} mm')
