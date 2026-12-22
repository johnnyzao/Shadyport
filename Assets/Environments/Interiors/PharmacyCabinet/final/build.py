"""Pharmacy cabinet, 100 x 40 x 168 cm: two glass doors and four shelves."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/'Shared/SteelProps'))
from steel import Steel, math
K = Steel(__file__)


F, Y, Z0, Z1 = 16.5, 47.2, 5, 165


def build(lod):
    c = .5 if lod == 0 else 0; b = K.mesh(); out = {}
    K.shell(b, (-20, -50, 0), (F, 50, 168), [(-Y, Y, Z0, Z1)], c, 'white', 'pharm', lod < 2)
    for i in range(4): K.bx(b, (-18.5, -Y, 36 + 32*i), (F - 4, Y, 37.4 + 32*i), {'t': 'pharm', 'f': ('p_white', (.1, .1, .9, .14)), **({'b': 'pharm'} if lod == 0 else {})} if lod < 2 else {'f': 'pharm'})
    if lod < 2: K.hinge(b, F, -Y, (22, 148), lod, .85, 6); K.hinge(b, F, Y, (22, 148), lod, .85, 6)
    for s, n in ((-1, 'Right'), (1, 'Left')):
        d, g = K.mesh(), K.mesh(); lo, hi = sorted((s*.15, s*(Y - .3))); z0, z1 = Z0 + .3, Z1 - .3; w = 4.2; X = F - 2
        P = ('p_white', (.1, .1, .3, .9))
        for a, e in ((lo, lo + w), (hi - w, hi)): K.bx(d, (X, a, z0), (F, e, z1), {'flr' + ('k' if lod < 2 else ''): P}, .25 if lod == 0 else 0)
        for a, e in ((z0, z0 + w), (z1 - w, z1)): K.bx(d, (X + .02, lo + w, a), (F - .02, hi - w, e), {'f' + ('k' if lod < 2 else '') + ('tb' if lod == 0 else ''): ('p_white', (.1, .1, .9, .14))})
        K.bx(g, (F - 1.1, lo + w, z0 + w), (F - 1, hi - w, z1 - w), {'f': 'glass'})
        a, e = sorted((s*1.2, s*3.4)); K.bar(d, F, 20, a, e, 72, 98, 'steel', lod)
        if s < 0: K.tube(d, (-2.3, 64), 0, 1.3, F, F + .6, (10, 5, 4)[lod], 'steel', 'lock')
        out['Door' + n], out['Glass' + n] = d, g
    return {'Body': b, **out}


K.done(build)
