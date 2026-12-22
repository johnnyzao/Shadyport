"""File cabinet, 48 x 62 x 130 cm: three drawers with label frames and recessed pulls."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/'Shared/SteelProps'))
from steel import Steel, math
K = Steel(__file__)


F, Y = 30, 22.2
OP = [(-Y, Y, 3 + 42*i, 44.2 + 42*i) for i in range(3)]


def build(lod):
    c = .4 if lod == 0 else 0; b = K.mesh(); out = {}
    K.shell(b, (-31, -24, 0), (F, 24, 130), OP, c, 'sage', 'dark', lod < 2, inner=lod < 2)
    for i, (y0, y1, z0, z1) in enumerate(OP):
        d = out[f'Drawer{i}'] = K.mesh(); s = {'lrtb': ('steel', (0, 0, .2, 1))} if lod == 0 else {}
        K.leaf(d, F, 1.6, y0 + .25, y1 - .25, z0 + .25, z1 - .25, .25 if c else 0, 'sage', 'dark', lod)
        K.bx(d, (F, -5.5, z0 + 25), (F + .5, 5.5, z0 + 32), {'f': 'label', **s}); K.bx(d, (F, -6.5, z0 + 13), (31, 6.5, z0 + 20.5), {'f': 'pull', **s})
        if i == 2: K.tube(d, (-17, z0 + 35), 0, 1.4, F, F + .6, (10, 5, 4)[lod], 'steel', 'lock')
        K.tray(d, -22, F - 1.6, y0 + 1.6, y1 - 1.6, z0 + 2, z0 + 30, 'p_sage', ('p_sage', (.1, .1, .9, .9)), lod)
    return {'Body': b, **out}


K.done(build)
