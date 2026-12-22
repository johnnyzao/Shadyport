"""Evidence box, 58 x 42 x 32 cm: front door with two latches, side handles."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/'Shared/SteelProps'))
from steel import Steel, math
K = Steel(__file__)


F, Y, Z0, Z1 = 19, 23.9, 2.6, 29.4


def build(lod):
    c = .4 if lod == 0 else 0; b, d = K.mesh(), K.mesh()
    K.shell(b, (-21, -26.5, 0), (F, 26.5, 32), [(-Y, Y, Z0, Z1)], c, 'evid', 'light', lod < 2, inner=lod < 2)
    if lod < 2: K.hinge(b, F, -Y, (8, 24), lod, .85, 6)
    for s in (1, -1):
        y0, y1 = sorted((s*28, s*29)); o = 'l' if s > 0 else 'r'
        K.bx(b, (-9, y0, 14), (7, y1, 16.4), {o: 'steel', **({'tb': 'steel', 'r' if s > 0 else 'l': 'steel'} if lod == 0 else {})}, 0)
        if lod < 2:
            a, e = sorted((s*26.5, s*29))
            for x in (-9, 5): K.bx(b, (x, a, 16.4), (x + 2, e, 22), {'fk' + o + ('tb' if lod == 0 else ''): ('steel', (0, 0, .2, 1), True)})
    K.leaf(d, F, 2.4, -Y + .3, Y - .3, Z0 + .3, Z1 - .3, .3 if c else 0, 'evid', 'light', lod)
    if lod < 2: K.bx(d, (F, -5, 12), (F + .5, 5, 18.5), {'f': 'label', **({'lrtb': 'steel'} if lod == 0 else {})})
    for z in (8, 24):
        K.bx(d, (F + .05, Y - 7, z - 1.5), (F + 1.3, Y + 2, z + 1.5), {'f' + ('lrtb' if lod == 0 else 't' if lod == 1 else ''): 'steel', **({'k': 'steel'} if lod == 0 else {})}, .3 if lod == 0 else 0)
        if lod == 0: K.bx(d, (F + 1.3, Y - 6, z - .8), (21, Y - .5, z + .8), {'flrtb': 'steel'}, .2)
        else: K.bx(d, (F + 1.3, Y - 6, z - .8), (21, Y - .5, z + .8), {'f': 'steel'})
    return {'Body': b, 'Door': d}


K.done(build)
