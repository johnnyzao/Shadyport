"""Looks for pose jumps between consecutive frames.

Reads the POSE_JUMP lines that `-ShadyportPoseMotionTest -PoseJumps` (and `-PoseDraw`) writes to the log, with
`-benchmark -fps=30` for a fixed step. For each case and bone it measures the second difference of the position
(relative to the pelvis, in the body frame): continuous motion has small, regular second differences,
a pose jump shows up as an isolated spike. It flags the spikes above --limit cm that
are also far above what is usual for that bone in that case.

Uso: python Tests/pose_jumps.py <run.log> [--limit 3]
"""
import argparse
import re
import sys
from collections import defaultdict

import numpy as np

ap = argparse.ArgumentParser()
ap.add_argument('log')
ap.add_argument('--limit', type=float, default=3.0, help='minimum second difference, in cm')
ap.add_argument('--factor', type=float, default=4.0, help='times above the 90th percentile of the bone in the case')
a = ap.parse_args()

cases = defaultdict(list)
for line in open(a.log, encoding='utf-8', errors='replace'):
    if 'POSE_JUMP ' not in line:
        continue
    body = line.split('POSE_JUMP ', 1)[1]
    head = body.split()
    key = head[0] + ' ' + head[1]
    t = float(head[2][2:])
    bones = {k: np.array(list(map(float, v.split(',')))) for k, v in re.findall(r'(\w+)=([-\d.]+,[-\d.]+,[-\d.]+)', body)}
    state = ' '.join(h for h in head[3:5])
    cases[key].append((t, bones, state))

found = 0
for key, rows in cases.items():
    rows.sort(key=lambda r: r[0])
    names = list(rows[0][1])
    times = np.array([r[0] for r in rows])
    worst = (0, '', 0)
    for name in names:
        P = np.array([r[1][name] for r in rows])
        if len(P) < 3:
            continue
        # Only consecutive frames: a larger gap means the case restarted.
        ok = (np.diff(times[:-1]) < .05) & (np.diff(times[1:]) < .05)
        d2 = np.linalg.norm(P[2:] - 2 * P[1:-1] + P[:-2], axis=1)
        d2 = np.where(ok, d2, 0)
        usual = np.percentile(d2[ok], 90) if ok.any() else 0
        for i in np.nonzero((d2 > a.limit) & (d2 > a.factor * usual))[0]:
            found += 1
            print(f'SALTO {key} t={times[i + 1]:.3f} {name}: {d2[i]:.1f} cm (habitual {usual:.1f}) {rows[i + 1][2]}')
        if d2.max() > worst[0]:
            worst = (d2.max(), name, times[np.argmax(d2) + 1])
    print(f'  {key}: {len(rows)} frames, largest acceleration {worst[0]:.1f} cm em {worst[1]} (t={worst[2]:.2f})')

print(f'{len(cases)} casos, {found} saltos')
sys.exit(1 if found else 0)
