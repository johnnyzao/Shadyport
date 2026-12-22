"""blender -b --factory-startup --python-exit-code 1 -P build.py. Glass display case, 110 x 55 x 140 cm, empty. The pane is its own part and material."""
import math, os, sys
sys.path.append(os.path.normpath(os.path.dirname(os.path.abspath(__file__)) + "/../../Counter/final"))
from shop_kit import Shop
K = Shop(__file__)


X, Y, IN = 26.5, 54, 51      # half depth and half width of the case, inner half width


def body(lod):
    m, c, near = K.mesh(), (.3, 0, 0)[lod], lod < 2
    w = {'t': ('wood', dict(ppc=5.9, ov=20)), 'f': ('woodedge', dict(ppc=5.6)), 'l': ('woodedge', dict(ppc=5.6, ou=90)), 'r': ('woodedge', dict(ppc=5.6, ou=300)), 'k': ('woodedge', dict(ppc=5.6, flip=True))}
    K.bx(m, (-27.5, -55, 136.5), (27.5, 55, 140), w, c, 'woodbevel')
    for s in (1, -1):
        y0, y1 = sorted((s*IN, s*Y)); out, inn = ('l', 'r') if s > 0 else ('r', 'l')
        K.bx(m, (-X, y0, 8), (X, y1, 136.5), {out: 'steel', 'f': ('post', dict(turn=True, flip=True)), **({'k': ('gauge', dict(turn=True))} if near else {})}, c)
        if near and s < 0: K.quad(m, [(X - c, -54.05, 8), (X - 8, -54.05, 8), (X - 8, -54.05, 15), (X - c, -54.05, 15)], (0, -1, 0), 'sidechip', ((0, 1), (.2, 1), (.2, 0), (0, 0)))
        if near: K.bx(m, (-24, y0, 14), (24.8, y1, 132), {inn: 'lining'})
        else: K.bx(m, (-24, y0, 8), (X, y1, 136.5), {inn: 'lining'})
        if near: K.bx(m, (24.8, y0, 8), (X, y1, 136.5), {inn: ('gauge', dict(turn=True))})
    K.bx(m, (-X, -IN, 8), (-24, IN, 136.5), {'k': 'sheet'})
    K.bx(m, (-X, -IN, 14), (-24, IN, 132), {'f': 'lining'})
    f = {'f': 'gauge', **({'t': 'frame'} if lod == 0 else {})}
    K.bx(m, (24.8, -IN, 8), (X - .4, IN, 14), f, c and .25)
    K.bx(m, (24.8, -IN, 132), (X - .4, IN, 136.5), {'f': 'gauge', **({'b': 'frame'} if lod == 0 else {})}, c and .25)
    K.bx(m, (-24, -IN, 11), (24.8, IN, 14), {'t': ('lining', dict(vflip=True))})
    if near: K.bx(m, (-24, -IN, 132), (24.8, IN, 135), {'b': 'deep'})
    s = {'t': ('wood', dict(ppc=6, ov=80)), 'f': ('woodedge', dict(ppc=5.6))}
    if near: s['b'] = 'deep'
    K.bx(m, (-24, -IN, 67), (21, IN, 70), s, c, 'woodbevel')
    K.bx(m, (-22.5, -50, 0), (22.5, 50, 8), {k: 'plinth' for k in ('flrk' if near else 'flr')})
    if near:
        n = 10 if lod == 0 else 6; cz, r, x = 11, 1.7, X - .4; p = [(r*math.cos(2*math.pi*i/n), cz + r*math.sin(2*math.pi*i/n)) for i in range(n)]
        K.quad(m, [(x + .4, y, z) for y, z in p], (1, 0, 0), 'lock', [(.5 - y/r*.395, .5 - (z - cz)/r*.395) for y, z in p])
        if lod == 0:
            for (ya, za), (yb, zb) in zip(p, p[1:] + p[:1]):
                K.quad(m, [(x, ya, za), (x, yb, zb), (x + .4, yb, zb), (x + .4, ya, za)], [(0, y/r, (z - cz)/r) for y, z in ((ya, za), (yb, zb), (yb, zb), (ya, za))], 'rail', ((0, 0), (.1, 0), (.1, 1), (0, 1)))
    return m


def pane():
    m = K.mesh(); K.bx(m, (25, -IN, 14), (25.6, IN, 132), {'f': 'steel'}); return m


def build(lod): return {'Body': (body(lod), (0, 0, 0)), 'Glass': (pane(), (-.256, 0, .73))}


K.finish(build)
