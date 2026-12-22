"""Desk, 140 x 70 x 76 cm: wooden top, black steel legs and one drawer on the left."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/'Shared/SteelProps'))
from steel import Steel, math
K = Steel(__file__)


def build(lod):
    c = .4 if lod == 0 else 0; b, d = K.mesh(), K.mesh(); e = ('wood', (0, 0, 1, .12))
    K.bx(b, (-35, -70, 73), (35, 70, 76), {'t': 'wood', 'fklr': e, **({'b': 'ply'} if lod < 2 else {})}, c, 'wood' if c else None)
    for x in (-34.4, 29.2):
        for y in (-69.4, 64.2): K.bx(b, (x, y, 0), (x + 5.2, y + 5.2, 73), {'fklr' if lod < 2 else 'f' + ('l' if y > 0 else 'r'): ('black', (0, 0, 1, 1), True)}, .3 if lod == 0 else 0)
    if lod < 2:
        for x in (-34.4, 32.4): K.bx(b, (x, -64.2, 69), (x + 2, 64.2, 73), {'fk' + ('b' if lod == 0 else ''): 'black'}) if x < 0 else None
        for y in (-1.2, 47.4): K.bx(b, (-28, y, 68), (29, y + 1.6, 73), {'flrb' if lod == 0 else 'lr': 'black'})
    K.bx(d, (31, -1, 58.5), (33, 47.6, 72.6), {'f': ('wood', (.2, .3, .7, .6)), 'k': 'ply', 'lrtb' if lod < 2 else 'lr': ('wood', (.2, .3, .6, .36))}, c and .3, 'wood' if c else None)
    K.bar(d, 33, 34.9, 14, 32.6, 64.5, 66.7, 'black', lod, tall=False)
    K.tray(d, -24, 31, .8, 45.8, 60, 70, 'ply', 'ply', lod, 1)
    return {'Body': b, 'Drawer0': d}


K.done(build)
