"""Check support contact in a single-pistol PoseCatalog with PoseDrawn and PoseFullSkin.

Vertex gaps are upper bounds on surface separation. Run skin.py separately for penetration.
"""
import struct
import sys
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree
from scipy.spatial.transform import Rotation


def check(folder):
    bones, labels = [], []
    for line in (folder / 'skin_topology.txt').read_text().splitlines()[1:]:
        name, index, *_ = line.split()
        if name == 'v':
            labels.append(bones[int(index)])
        else:
            bones.append(name)
    labels = np.asarray(labels)
    masks = {}
    opposite = {side: [i for i, bone in enumerate(labels) if bone.endswith("_" + side)
                       and bone.startswith(("hand", "thumb", "index", "middle", "ring", "pinky"))] for side in "lr"}
    for side in 'lr':
        masks[side] = [np.flatnonzero(labels == part + '_' + side) for part in
                       ('hand', 'thumb_03', 'index_03', 'middle_03', 'ring_03', 'pinky_03')]
    samples = {}
    model = None
    with (folder / 'skin.bin').open('rb') as stream:
        while header := stream.read(32):
            name, design, age, _, count = struct.unpack('<16s4f', header)
            case = name.rstrip(b'\0').decode()
            props = {}
            for _ in range(int(count)):
                key, *pose = struct.unpack('<32s10f', stream.read(72))
                props[key.rstrip(b'\0').decode()] = pose
            size, = struct.unpack('<f', stream.read(4))
            skin = np.fromfile(stream, '<f4', int(size)*3).reshape(-1, 3)
            count, = struct.unpack('<f', stream.read(4))
            if len(stream.read(int(count)*48)) != int(count)*48:
                raise ValueError('Truncated bone sample')
            if not case.startswith('aim') or age < 1.22:
                continue
            weapon = {1: 'SM_PX9S', 8: 'SM_DesertHawk'}[design]
            if model is None:
                model = weapon
                vertices = [line.split()[1:] for line in (folder / f'prop_{model}.txt').read_text().splitlines()
                            if line.startswith('v ')]
                gun = cKDTree(np.asarray(vertices, float))
            if weapon != model or len(skin) != len(labels):
                raise ValueError('Expected one pistol and the complete visible skin')
            pose = props[model]
            support, trigger = ('r', 'l') if case.endswith('_l') else ('l', 'r')
            other = cKDTree(skin[opposite[trigger]])
            gaps = []
            for group in masks[support]:
                points = skin[group]
                local = (points - pose[:3]) @ Rotation.from_quat(pose[3:7]).as_matrix()
                gaps.append(min(other.query(points)[0].min(), gun.query(local)[0].min()))
            samples.setdefault(case, []).append(gaps)
    if not {'aim', 'aim_l', 'aim_fwd', 'aim_fwd_l'} <= samples.keys():
        raise ValueError('Missing stationary or moving aim on either shoulder')
    passed = True
    for case, values in samples.items():
        worst = np.max(values, axis=0)
        print(model, case, len(values), 'max cm palm/thumb/index/middle/ring/pinky', worst.round(2))
        passed &= bool(np.all(worst < 1.2))
    return passed


if __name__ == '__main__':
    sys.exit(0 if check(Path(sys.argv[1])) else 1)
