"""Ten small goods for the shelves, each its own mesh standing at z 0."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/'Shared/SteelProps'))
from steel import Steel, math
K = Steel(__file__)


def lathe(m, y, prof, n, parts, square=1.):
    """prof: (radius, height) from the bottom. parts: region of each step. square < 1 flattens the depth."""
    A = [2*math.pi*i/n for i in range(n + 1)]
    for (r0, z0), (r1, z1), reg in zip(prof, prof[1:], parts):
        if reg is None: continue
        s = math.hypot(z1 - z0, r1 - r0); nz, nr = (r0 - r1)/s, (z1 - z0)/s; lab = reg.startswith('l_')
        for i in range(n):
            p, q = A[i], A[i + 1]; pt = lambda k, r, z: (r*math.cos(k)*square, y + r*math.sin(k), z); no = lambda k: (math.cos(k)*nr, math.sin(k)*nr, nz)
            # the label is centred on the front, +X
            u = lambda k: ((.5 - (k if k <= math.pi else k - 2*math.pi)/math.pi*1.1) if lab else (k/(2*math.pi)) % 1.0001)
            a, b = u(p), u(q)
            if lab and abs(a - b) > .9: a, b = 0, .02
            a, b = (min(max(v, 0), 1) for v in (a, b))
            if lab and abs(a - b) < .01: a, b = (0, .03) if a < .5 else (.97, 1)
            P, N, T = [pt(p, r0, z0), pt(q, r0, z0), pt(q, r1, z1), pt(p, r1, z1)], [no(p), no(q), no(q), no(p)], [(a, 1), (b, 1), (b, 0), (a, 0)]
            if r1 < .01: P, N, T = P[:3], N[:3], T[:3]
            K.face(m, P, N, reg, T)


def cube(m, y, w, d, z0, z1, f, side, c, top=None):
    K.bx(m, (-d/2, y - w/2, z0), (d/2, y + w/2, z1), {'fk': f, 'lr': side, 't': top or side}, c)


def build(lod):
    n = (12, 8, 4)[lod]; o = {}; q = (4, 4, 4)[lod]; c = (.5, 0, 0)[lod]
    def new(name): o[name] = K.mesh(); return o[name]
    # square bottle, amber
    m = new('Whisky'); y = 39
    cube(m, y, 9, 9, 0, 14.5, 'amber', 'amber', c); K.bx(m, (-4.6, y - 4.6, 3.5), (4.6, y + 4.6, 10.5), {'fk': 'l_red', 'lr': ('l_red', (0, 0, .2, 1))})
    lathe(m, y, [(1.8, 14.5), (1.6, 18), (2.2, 18), (2.2, 21), (0, 21)], n if lod == 0 else 4, ['frost', 'cork', 'cork', 'cork'])
    m = new('Wine'); y = 30
    lathe(m, y, [(3.7, 0), (3.7, 5), (3.7, 13), (3.7, 18), (1.5, 23), (1.5, 32), (0, 32)], n, ['gbottle', 'l_tri', 'gbottle', 'gbottle', 'gbottle', 'gbottle'])
    m = new('Rum'); y = 21
    lathe(m, y, [(4.6, 0), (4.6, 3.5), (4.6, 11), (4.6, 13), (1.6, 17), (1.6, 20), (1.9, 20), (1.9, 23), (0, 23)], n, ['bbottle', 'l_brown', 'bbottle', 'bbottle', 'bbottle', 'black', 'black', 'black'])
    m = new('Gin'); y = 11.5
    lathe(m, y, [(4, 0), (4, 5), (4, 13), (4, 17), (1.7, 21), (1.7, 25), (2, 25), (2, 28), (0, 28)], n, ['frost', 'l_blue', 'frost', 'frost', 'frost', 'tin', 'tin', 'tin'])
    m = new('Flask'); y = 1.5
    cube(m, y, 10, 4.5, 0, 14, 'amber', 'amber', c); K.bx(m, (-2.35, y - 5.1, 4), (2.35, y + 5.1, 10), {'fk': 'l_green', 'lr': ('l_green', (0, 0, .12, 1))})
    lathe(m, y, [(1.5, 14), (1.5, 15), (1.8, 15), (1.8, 17), (0, 17)], n if lod == 0 else 4, ['amber', 'tin', 'tin', 'tin'])
    m = new('Tin'); y = -10.5
    lathe(m, y, [(6.4, 0), (6.4, 5), (6.5, 5), (6.5, 7), (0, 7)], n + (4 if lod == 0 else 0), ['l_dot', 'tin', 'tin', 'tin'])
    m = new('Carton'); cube(m, -21, 6, 6, 0, 11, 'cardgreen', 'cardgreen', c*.4, 'card')
    m = new('Bag'); y = -30
    for s in (1, -1): K.face(m, [(s*2.6, y + 4.8, 0), (s*2.6, y - 4.8, 0), (s*.5, y - 5, 12), (s*.5, y + 5, 12)], (s*.985, 0, .17), 'bag', [(0, 1), (1, 1), (1, 0), (0, 0)] if s > 0 else [(1, 1), (0, 1), (0, 0), (1, 0)])
    for s in (1, -1): K.face(m, [(2.6, y + s*4.8, 0), (-2.6, y + s*4.8, 0), (-.5, y + s*5, 12), (.5, y + s*5, 12)], (0, s, 0), 'bag', [(0, 1), (.1, 1), (.1, 0), (0, 0)])
    K.bx(m, (-.5, y - 5, 11.9), (.5, y + 5, 12), {'t': ('bag', (0, 0, 1, .1))})
    m = new('Perfume'); y = -47 + 10; y = -38.8
    cube(m, y, 5.6, 3.2, 0, 6.5, 'perfume', 'perfume', c*.6); K.bx(m, (-1.7, y - 2.4, 1.5), (1.7, y + 2.4, 4.5), {'fk': 'l_brown'})
    K.bx(m, (-1, y - 1, 6.5), (1, y + 1, 7.6), {'fklr': 'tin'}); K.bx(m, (-1.3, y - 1.9, 7.6), (1.3, y + 1.9, 10), {'fklrt': 'frost', **({'b': 'frost'} if lod == 0 else {})}, c*.6)
    m = new('Can'); y = -44.9
    lathe(m, y, [(2.6, 0), (3.1, 1), (3.1, 3.5), (3.1, 9), (3.1, 10.6), (2.6, 11.6), (2.3, 11.4), (0, 11.4)], n, ['tin', 'tin', 'l_blue', 'tin', 'tin', 'tin', 'tin'])
    return o


K.done(build)
