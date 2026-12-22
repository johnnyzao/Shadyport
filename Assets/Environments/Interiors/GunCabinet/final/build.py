"""blender -b --factory-startup --python-exit-code 1 -P build.py. Weapons cabinet, 120 x 55 x 205 cm, two leaves of 98 degrees."""
import math, os, sys
sys.path.append(os.path.normpath(os.path.dirname(os.path.abspath(__file__)) + "/../../Counter/final"))
from shop_kit import Shop
K = Shop(__file__)


F, IN, D0 = 24.5, 57, 21.5      # front of the case, inner half width, back of the doors


def body(lod):
    m, c, near = K.mesh(), (.3, 0, 0)[lod], lod < 2
    for s in (1, -1):
        y0, y1 = sorted((s*IN, s*60)); out, inn = ('l', 'r') if s > 0 else ('r', 'l')
        K.bx(m, (-27.5, y0, 0), (F, y1, 205), {out: 'steel', 'f': ('gauge', dict(turn=True))}, c)
        K.bx(m, (-24.5, y0, 3), (F, y1, 202), {inn: 'deep'})
    K.bx(m, (-27.5, -IN, 202), (F, IN, 205), {'t': ('steel', dict(turn=True)), 'f': 'gauge'}, c)
    if c:       # ends of the top, flush with the sides
        for s in (1, -1): K.quad(m, [(-27.5, s*IN, 205), (F - c, s*IN, 205), (F - c, s*(60 - c), 205), (-27.5, s*(60 - c), 205)], (0, 0, 1), 'spare')
    else:
        for s in (1, -1): K.quad(m, [(-27.5, s*IN, 205), (F, s*IN, 205), (F, s*60, 205), (-27.5, s*60, 205)], (0, 0, 1), 'spare')
        # the side stays one flat sheet up to the top
    K.bx(m, (-24.5, -IN, 0), (F, IN, 3), {'f': 'gauge'})
    K.bx(m, (-24.5, -IN, 0), (F, IN, 3), {'t': 'deep'})
    K.bx(m, (-24.5, -IN, 202), (F, IN, 205), {'b': 'deep'} if near else {'b': 'deep'})
    K.bx(m, (-27.5, -60, 0), (-24.5, 60, 205), {'k': 'sheet'})
    K.bx(m, (-27.5, -IN, 3), (-24.5, IN, 202), {'f': 'deep'})
    # Inside: steel shelf, notched wooden rack, wooden step
    K.bx(m, (-24.5, -IN, 165), (15, IN, 168), {'t': ('deep', {}), 'f': 'gauge', **({'b': 'deep'} if near else {})}, 0)
    step = {'t': ('wood', dict(ppc=5.4, ov=150)), 'f': ('woodedge', dict(ppc=5.4))}
    K.bx(m, (-24.5, -IN, 3), (4, IN, 13), step, c, 'woodbevel')
    x0, x1, z0, z1 = -24.5, -5, 112, 117
    if lod: K.bx(m, (x0, -IN, z0), (x1, IN, z1), {'t': ('wood', dict(ppc=5.4)), 'f': ('woodedge', dict(ppc=5.4))})
    else:
        n, w, d, r = 7, 8.4, 7.2, 2.6; pitch = 2*IN/n; top = lambda x, y: ((IN - y)*5.4/654, (x1 - x)*5.4/366); up = (0, 0, 1)
        P = lambda pts: K.quad(m, [(x, y, z1) for x, y in pts], up, 'wood', [top(x, y) for x, y in pts])
        P([(x0, -IN), (x0, IN), (x1 - d, IN), (x1 - d, -IN)])
        for i in range(n + 1):
            mid = -IN + i*pitch; a, b = max(-IN, mid - (pitch - w)/2), min(IN, mid + (pitch - w)/2)
            P([(x1 - d, a), (x1 - d, b), (x1, b), (x1, a)])
            K.quad(m, [(x1, a, z0), (x1, b, z0), (x1, b, z1), (x1, a, z1)], (1, 0, 0), 'woodedge', [((IN - y)*5.4/620, v) for y, v in ((a, 1), (b, 1), (b, 0), (a, 0))])
            if i == n: break
            q = [(x1, b), (x1 - d + r, b), (x1 - d, b + r), (x1 - d, b + w - r), (x1 - d + r, b + w), (x1, b + w)]
            P([q[1], q[2], (x1 - d, b)]); P([q[4], (x1 - d, b + w), q[3]])
            t = 0
            for (ax, ay), (bx, by) in zip(q, q[1:]):
                L = ((bx - ax)**2 + (by - ay)**2)**.5; nx, ny = (by - ay)/L, -(bx - ax)/L
                K.quad(m, [(ax, ay, z0), (bx, by, z0), (bx, by, z1), (ax, ay, z1)], (nx, ny, 0), 'woodedge', [(t/115, 1), ((t + L)/115, 1), ((t + L)/115, 0), (t/115, 0)]); t += L
    if lod == 0:
        for s in (1, -1):
            K.bx(m, (24.5, s*56.85 - .26, 3), (25.5, s*56.85 + .26, 202), {k: ('gauge', dict(turn=True)) for k in 'flr'})      # hinge strip, closes the gap
            for z in (22, 100, 178): K.bx(m, (24.52, s*56.85 - .3, z), (25.53, s*56.85 + .3, z + 9), {k: 'metal' for k in 'flrt'})
    return m


def leaf(s, lod):
    m, c, near = K.mesh(), (.3, 0, 0)[lod], lod < 2
    y0, y1 = sorted((s*.15, s*56.5)); flip = s < 0; z0, z1 = 3.3, 201.7
    f = {'f': ('door', dict(flip=flip)), 'k': ('door', dict(flip=not flip))}
    if near: f.update(l=('gauge', dict(turn=True)), r=('gauge', dict(turn=True)), t='gauge')
    elif s > 0: f['r'] = ('gauge', dict(turn=True))
    else: f['l'] = ('gauge', dict(turn=True))
    K.bx(m, (D0, y0, z0), (F, y1, z1), f, c)
    h0, h1 = sorted((s*4.2, s*6.8)); a, b = 87.5, 117.5
    bar = {'f': ('handle', dict(turn=True)), 'l': ('metal', dict(turn=True)), 'r': ('metal', dict(turn=True))}
    if near: bar.update(t='metal', b='metal')
    K.bx(m, (26.2, h0, a), (27.5, h1, b), bar)
    if near:
        for z in (a, b - 2.6): K.bx(m, (F, h0, z), (26.2, h1, z + 2.6), {k: 'metal' for k in ('lrtb' if lod == 0 else 'lr')})
    if s < 0 and near:      # key lock on the viewer's right leaf
        n = 10 if lod == 0 else 6; cy, cz, r = -12.5, 103, 1.9; p = [(cy + r*math.cos(2*math.pi*i/n), cz + r*math.sin(2*math.pi*i/n)) for i in range(n)]
        K.quad(m, [(F + .5, y, z) for y, z in p], (1, 0, 0), 'lock', [(.5 - (y - cy)/r*.395, .5 - (z - cz)/r*.395) for y, z in p])
        if lod == 0:
            for (ya, za), (yb, zb) in zip(p, p[1:] + p[:1]):
                K.quad(m, [(F, ya, za), (F, yb, zb), (F + .5, yb, zb), (F + .5, ya, za)], [(0, (y - cy)/r, (z - cz)/r) for y, z in ((ya, za), (yb, zb), (yb, zb), (ya, za))], 'rail', ((0, 0), (.1, 0), (.1, 1), (0, 1)))
    return m


def build(lod):
    return {'Body': (body(lod), (0, 0, 0)), 'Right': (leaf(1, lod), (-.25, .5685, 0)), 'Left': (leaf(-1, lod), (-.25, -.5685, 0))}


K.finish(build)
