"""Packs the solved menu scenes into one motion file per body.

    python Tools/Menu/pack_menu_motion.py <folder with poses/ and estudio/> <who> <Body>

Writes Assets/Interface/Menu/Basement/Menu<Body>.bin and the copy the game reads in Content/Shadyport/Motion.
Format, little endian: 'MENU', version, bone count, scene count, body transform (location, rotation, scale), bone names,
then for each scene: name, frames, hertz, object count, moving bone count, moving bone indices, rest pose of every bone,
pelvis location per frame, rotations per frame (int16), objects per frame and the solved right hand per frame.
"""
import json
import struct
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
SCENES = {'Pistol': 'pistola', 'Grenade': 'granada', 'Rifle': 'fuzil', 'Cash': 'dinheiro', 'Shoulder': 'ombro'}


def text(value):
    raw = value.encode('ascii')
    return struct.pack('<H', len(raw)) + raw


def main(folder, who, body):
    folder = Path(folder)
    study = json.loads((folder / f'estudio/{who}.json').read_text())
    names = study['names']
    out = [b'MENU', struct.pack('<3I', 1, len(names), len(SCENES)), struct.pack('<8f', *study['world'][:8]), *map(text, names)]
    for name, source in SCENES.items():
        d = json.loads((folder / f'poses/{who}-{source}.json').read_text())
        count, rest = d['count'], np.zeros((len(names), 7), '<f4')
        rest[:, 6] = 1
        moving = [i for i, n in enumerate(names) if n in d['bones']]
        for i, n in enumerate(names):
            if n in d['fixed'] or n in d['bones']:
                rest[i] = d['fixed'][n] if n in d['fixed'] else d['bones'][n][0]
        turns = np.array([d['bones'][names[i]] for i in moving])
        for k, i in enumerate(moving):  # only the pelvis travels
            assert names[i] == 'pelvis' or np.ptp(turns[k, :, :3], axis=0).max() < 1e-4, names[i]
        pelvis = np.array(d['bones']['pelvis'])[:, :3].astype('<f4')
        turns = np.round(turns[:, :, 3:].transpose(1, 0, 2) * 32767).astype('<i2')
        things = [k for k in ('gun', 'mag', 'prop') if k in d['things'][0]]
        objects = np.array([[t[k] for k in things] for t in d['things']], '<f4')
        out += [text(name), struct.pack('<IfII', count, count / d['T'], len(things), len(moving)), np.array(moving, '<u2').tobytes(),
                rest.tobytes(), pelvis.tobytes(), turns.tobytes(), objects.tobytes(), np.array(d['hand_r'], '<f4')[:, :3].tobytes()]
    data = b''.join(out)
    for path in (ROOT / 'Assets/Interface/Menu/Basement', ROOT / 'Content/Shadyport/Motion'):
        path.mkdir(parents=True, exist_ok=True)
        (path / f'Menu{body}.bin').write_bytes(data)
    print(body, round(len(data) / 1e6, 2), 'MB', len(names), 'bones')


main(*sys.argv[1:])
