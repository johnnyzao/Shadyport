"""Nursing cart, 80 x 54 x 95 cm: three drawers, steel tray on top, side handle and four castors."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/'Shared/SteelProps'))
from steel import Steel, math
K = Steel(__file__)


F, Y0, Y1 = 22.4, -32, 38
OP = [(Y0, Y1, 13 + 25.6*i, 38 + 25.6*i) for i in range(3)]


def build(lod):
    c = .4 if lod == 0 else 0; b = K.mesh(); out = {}; near = lod < 2
    K.shell(b, (-26, -34, 11), (F, 40, 90), OP, c, 'white', 'dark', near, inner=near)
    if near: K.bx(b, (-26, -34, 11), (F, 40, 11.1), {'b': 'dark'})
    # steel tray: rim and sunken deck
    lo, hi = (-27, -34.6, 90), (24.6, 40.6, 95) if lod == 9 else (24.6, 40, 95); lo = (-27, -34, 90)
    n0 = len(b.faces); K.bx(b, lo, hi, {'flrt' + ('kb' if near else ''): 'steel'}, .3 if lod == 0 else 0)
    if near:
        b.faces = b.faces[:n0] + [q for q in b.faces[n0:] if not all(abs(p[2] - .95) < 1e-6 for p in q[0])]
        e = .3 if lod == 0 else 0; o, i_, z = (lo[0] + e, lo[1] + e, hi[0] - e, hi[1] - e), (-25.4, -32.4, 23, 38.4), 95
        O = [(o[0], o[1]), (o[2], o[1]), (o[2], o[3]), (o[0], o[3])]; I = [(i_[0], i_[1]), (i_[2], i_[1]), (i_[2], i_[3]), (i_[0], i_[3])]; N = [(0, 1, 0), (-1, 0, 0), (0, -1, 0), (1, 0, 0)]
        for k in range(4):
            j = (k + 1) % 4; K.face(b, [(*O[k], z), (*O[j], z), (*I[j], z), (*I[k], z)], (0, 0, 1), 'steel', [(0, 0), (1, 0), (.97, .5), (.03, .5)])
            K.face(b, [(*I[k], z), (*I[j], z), (*I[j], z - 2.4), (*I[k], z - 2.4)], N[k], 'steel', [(0, .5), (1, .5), (1, 1), (0, 1)])
        K.bx(b, (i_[0], i_[1], z - 2.5), (i_[2], i_[3], z - 2.4), {'t': 'steel'})
    # castors
    for x in (-20, 17):
        for y in (-28, 34):
            K.tube(b, (x, 4.4), 1, 4.4, y - 1.4, y + 1.4, (12, 8, 4)[lod], 'black', 'dark', 'dark')
            if near: K.bx(b, (x - 1.8, y - 2.4, 5), (x + 1.8, y - 1.6, 11), {'fkr': 'steel'}); K.bx(b, (x - 1.8, y + 1.6, 5), (x + 1.8, y + 2.4, 11), {'fkl': 'steel'})
    # push handle on the right side
    K.bx(b, (-17, -40, 76), (15, -37.8, 78.4), {'rtb' + ('lfk' if lod == 0 else ''): 'steel'} if near else {'r': 'steel'}, .5 if lod == 0 else 0)
    if near:
        for x in (-17, 12.6): K.bx(b, (x + .1, -37.8, 76.1), (x + 2.3, -34, 78.3), {'fktb': ('steel', (0, 0, .1, 1))})
    for i, (y0, y1, z0, z1) in enumerate(OP):
        d = out[f'Drawer{i}'] = K.mesh(); K.leaf(d, 24.4, 1.9, -33.6, 39.6, z0 - .1, z1 + .1, .3 if c else 0, 'mint', 'dark', lod)
        K.bar(d, 24.4, 27, -9, 15, z0 + 13, z0 + 16, 'steel', lod, tall=False)
        K.tray(d, -18, 22.5, y0 + 1.2, y1 - 1.2, z0 + 1.5, z0 + 19, 'p_white', 'light', lod)
    return {'Body': b, **out}


K.done(build)
