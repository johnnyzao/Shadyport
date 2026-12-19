"""Check Patio carry A/B isolation from two rendered -PoseLayerAB -PoseEveryFrame runs.
Use the Patio ?Admin?Parque?Profile=1?Kit options. A starts with -CarryLayers,
B without. Both press Insert once. Keep the UE log as run.log next to skin.bin.
This checks activation and isolation only. Run pele.py and amplitudes.py separately.
"""
import argparse
import struct
from pathlib import Path
from itertools import zip_longest

import numpy as np


def frames(folder, enabled):
    log = (folder / 'run.log').read_text(errors='replace')
    if f'CarryLayers switch {int(enabled)}' not in log or 'SHADYPORT_TEST PASS pose_motion' not in log:
        raise ValueError(f'{folder}: missing switch or incomplete pose run')
    if ('CarryLayers applied GASP' in log) != enabled:
        raise ValueError(f'{folder}: unexpected layer state')
    with (folder / 'skin_topology.txt').open() as topology:
        size = int(next(topology).split()[1])
        bones = [next(topology).split()[0] for _ in range(size)]
    with (folder / 'skin.bin').open('rb') as source:
        while header := source.read(32):
            name, design, age, _, count = struct.unpack('<16s4f', header)
            case = name.rstrip(b'\0').decode()
            props = [source.read(72)[:32].rstrip(b'\0') for _ in range(int(count))]
            if not any(b'Breaker' in p or b'Ember' in p for p in props):
                raise ValueError(f'{case}: expected a weapon')
            source.seek(int(struct.unpack('<f', source.read(4))[0]) * 12, 1)
            n = int(struct.unpack('<f', source.read(4))[0])
            matrices = np.frombuffer(source.read(n * 48), '<f4').reshape(n, 12)
            yield (case, int(design), round(age * 60)), dict(zip(bones, matrices, strict=True))


def compare(a, b):
    groups = {}
    # B corrects the limbs and neck even when the gait overlay fades out.
    # The character trajectory and the non-running spine must still match A.
    anchors = ['root', 'pelvis']
    for pair in zip_longest(frames(a, False), frames(b, True)):
        if None in pair:
            raise ValueError('Different numbers of captured frames')
        (key, first), (other, second) = pair
        if key != other:
            raise ValueError(f'Unmatched frames {key} {other}')
        case, design, tick = key
        active = case.startswith(('run', 'sprint'))
        for bone in anchors if active else anchors + [b for b in first if b.startswith('spine_')]:
            if not np.allclose(first[bone], second[bone], atol=1e-3, rtol=0):
                raise ValueError(f'Unexpected change {key} {bone}')
        delta = np.max(np.abs(first['spine_05'][:9] - second['spine_05'][:9]))
        groups.setdefault((case, design), {})[tick] = delta
    if len(groups) != 20:
        raise ValueError(f'Expected 20 cases, found {len(groups)}')
    for (case, design), samples in groups.items():
        if set(samples) != set(range(60, 133)):
            raise ValueError(f'Missing frames {case} {design}')
        if case.startswith(('run', 'sprint')) and max(samples.values()) < .001:
            raise ValueError(f'No upper-body change {case} {design}')
    print('PASS carry isolation', sum(map(len, groups.values())), 'paired frames')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('a', type=Path)
    parser.add_argument('b', type=Path)
    args = parser.parse_args()
    compare(args.a, args.b)
