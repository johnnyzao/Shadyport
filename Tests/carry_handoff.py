"""Check continuous KA-47 contact through N in a 60 Hz SwitchSkin dump.

Run Tests/carry_fall.py --handoff --output output/<new folder> to capture.
Use alongside skin.py, which checks penetration and the rest of the pose.
"""
import argparse
import mmap
import struct
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree
from scipy.spatial.transform import Rotation
from trimesh.triangles import closest_point


def distance(points, triangles):
    # Nearest vertex is an upper bound. Only triangles whose bounding sphere
    # reaches within that distance can improve it.
    tree = cKDTree(points)
    upper = tree.query(triangles.reshape(-1, 3))[0].min()
    centers = triangles.mean(axis=1)
    radii = np.linalg.norm(triangles - centers[:, None], axis=2).max(axis=1)
    candidates = np.flatnonzero(tree.query(centers)[0] <= upper + radii + 1e-7)
    for batch in range(0, len(candidates), 64):
        ids = candidates[batch:batch+64]
        groups = tree.query_ball_point(centers[ids], upper + radii[ids] + 1e-7)
        i = np.repeat(ids, list(map(len, groups)))
        if len(i):
            p = points[np.concatenate(groups).astype(int)]
            upper = min(upper, np.linalg.norm(closest_point(triangles[i], p) - p, axis=1).min())
    return upper


def frames(data):
    pos = 0
    while pos < len(data):
        case, design, age, _, count = struct.unpack_from('<16s4f', data, pos)
        pos += 32
        ka47 = None
        for _ in range(int(count)):
            name, *pose = struct.unpack_from('<32s10f', data, pos)
            pos += 72
            if name.rstrip(b'\0') == b'SM_KA47' and design == 4:
                ka47 = pose
        n = int(struct.unpack_from('<f', data, pos)[0])
        start = pos + 4
        pos = start + 12*n
        pos += 4 + 48*int(struct.unpack_from('<f', data, pos)[0])
        if pos > len(data):
            raise ValueError('Truncated capture')
        yield case.rstrip(b'\0').decode(), age, ka47, start, n


def check(folder, expected):
    bones, hands = [], [[], []]
    n = 0
    for line in (folder / 'skin_topology.txt').read_text().splitlines():
        key, index, *_ = line.split()
        if key == 'v':
            bone = bones[int(index)]
            if bone.startswith(('hand', 'index', 'middle', 'ring', 'pinky', 'thumb')):
                hands[int(bone.endswith('_l'))].append(n)
            n += 1
        elif key != 'bones':
            bones.append(key)
    vertices, faces = [], []
    for line in (folder / 'prop_SM_KA47.txt').read_text().splitlines():
        kind, *coords = line.split()
        if kind == 'v':
            vertices.append(list(map(float, coords)))
        else:
            faces.append(list(map(int, coords)))
    mesh = np.array(vertices)[faces]
    failed = []
    with (folder / 'skin.bin').open('rb') as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as data:
        rows = list(frames(data))
        changes = [i for i in range(1, len(rows)) if rows[i][0] != rows[i-1][0]]
        if len(changes) != expected or rows[0][0] != 'switch':
            raise ValueError(('Unexpected shoulder sequence', changes))
        for i in changes:
            if i < 4 or i+30 >= len(rows):
                raise ValueError('Insufficient coverage around N')
            for j in range(i-4, i+31):
                case, age, pose, start, size = rows[j]
                if not pose or n != size or case not in ('switch', 'switch_l'):
                    raise ValueError(('Missing KA-47 or body', j))
                if j > i-4 and abs(age - rows[j-1][1] - 1/60) > .0001:
                    raise ValueError(('Missing 60 Hz sample', j))
                if case != rows[i if j >= i else i-1][0]:
                    raise ValueError('Overlapping switches')
                points = np.ndarray((n, 3), dtype='<f4', buffer=data, offset=start)
                triangles = (mesh * pose[7:]) @ Rotation.from_quat(pose[3:7]).as_matrix().T + pose[:3]
                gaps = [distance(points[h], triangles) for h in hands]
                del points
                # Allow either hand during transfer, require correct hand at rest.
                gap = min(gaps) if 0 <= age - rows[i][1] < .18 else gaps[int(case == 'switch_l')]
                if not np.isfinite(gap) or gap > 1.2:
                    failed.append(j)
                    print(j, case, 'right/left cm', *np.round(gaps, 3))
    print('SHADYPORT_TEST', 'FAIL' if failed else 'PASS', 'handoff', changes, 'failed frames', len(failed))
    return int(bool(failed))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('--switches', type=int, choices=(1, 2), default=2)
    args = parser.parse_args()
    raise SystemExit(check(args.folder, args.switches))
