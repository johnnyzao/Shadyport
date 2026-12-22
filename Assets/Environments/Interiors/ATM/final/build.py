"""Cash machine, 72 x 68 x 158 cm: screen under a hood, keypad, slots, four cassettes inside."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/'Shared/SteelProps'))
from steel import Steel, math
K = Steel(__file__)


F, Y, Z0, Z1 = 29, 33, 3, 155


def build(lod):
    c = .5 if lod == 0 else 0; b, d = K.mesh(), K.mesh()
    K.shell(b, (-34, -36, 0), (F, 36, 158), [(-Y, Y, Z0, Z1)], c, 'navy', 'dark', lod < 2, inner=lod < 2)
    if lod < 2:
        K.hinge(b, F, -Y, (25, 133), lod, .85, 9)
        for i in range(4):
            z = 14 + 23*i; K.bx(b, (-32.5, -22, z), (F - 10, 22, z + 21), {'f': ('p_char', (.1, .1, .9, .5)), 't': 'dark', 'lr': 'dark'}, .4 if lod == 0 else 0, 'char' if lod == 0 else None)
            if lod == 0: K.bar(b, F - 10, F - 7.4, -8, 8, z + 9, z + 11, 'steel', 0, tall=False)
    K.leaf(d, F, 3.5, -Y + .3, Y - .3, Z0 + .3, Z1 - .3, .3 if c else 0, 'grey', 'dark', lod)
    y, z0, z1 = 18, 104, 131                        # hood round the screen
    K.bx(d, (F + .1, -y + 1, z0 + 1), (F + .3, y - 1, z1 - 1), {'f': 'screen'})
    K.bx(d, (F, -y, z1 - 1.4), (34, y, z1), {'ftb' if lod < 2 else 'ft': 'black', **({'lr': 'black'} if lod == 0 else {})}, .3 if lod == 0 else 0)
    K.bx(d, (F, -y, z0), (F + 1.6, y, z0 + 1.4), {'ft': 'black', **({'lrb': 'black'} if lod == 0 else {})})
    if lod < 2:
        for s in (1, -1):
            for q, n in ((s*y, s), (s*(y - 1), -s)): K.face(d, [(F, q, z0 + 1.4), (F + 1.6, q, z0 + 1.4), (34, q, z1 - 1.4), (F, q, z1 - 1.4)], (0, n, 0), 'black', [(0, 1), (.1, 1), (.2, 0), (0, 0)])
            a, e = sorted((s*y, s*(y - 1))); K.face(d, [(F + 1.6, e, z0 + 1.4), (F + 1.6, a, z0 + 1.4), (34, a, z1 - 1.4), (34, e, z1 - 1.4)], (.99, 0, -.14), 'black', [(0, 0), (0, 1), (.5, 1), (.5, 0)])
    side = {'lrtb': 'black'} if lod == 0 else {}
    K.bx(d, (F, 1, 84), (F + 1.4, 15, 98), {'f': 'keypad', **side}); K.bx(d, (F, -16, 87), (F + 1.4, -3, 95), {'f': 'cardslot', **side}); K.bx(d, (F, -13, 70), (F + 2, 13, 79), {'f': 'cashslot', **side})
    K.bar(d, F, F + 3.4, Y - 8, Y - 5, 42, 66, 'black', lod)
    return {'Body': b, 'Door': d}


K.done(build)
