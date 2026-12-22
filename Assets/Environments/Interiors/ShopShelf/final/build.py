"""blender -b --factory-startup --python-exit-code 1 -P build.py. Shop shelf, 110 x 48 x 182 cm, empty."""
import os, sys
sys.path.append(os.path.normpath(os.path.dirname(os.path.abspath(__file__)) + "/../../Counter/final"))
from shop_kit import Shop
K = Shop(__file__)


TOPS = (11, 38, 74.3, 110.7, 147.1)     # walking surface of each shelf


def build(lod):
    m, c, near = K.mesh(), (.3, 0, 0)[lod], lod < 2
    w = {'t': ('wood', dict(ppc=5.9, ov=40)), 'f': ('woodedge', dict(ppc=5.6)), 'l': ('woodedge', dict(ppc=5.6, ou=90)), 'r': ('woodedge', dict(ppc=5.6, ou=300)), 'k': ('woodedge', dict(ppc=5.6, flip=True))}
    if not near: w.pop('k')
    K.bx(m, (-24, -55, 179), (24, 55, 182), w, c, 'woodbevel')
    for s in (1, -1):
        y0, y1 = sorted((s*52, s*54.9)); out, inn = ('l', 'r') if s > 0 else ('r', 'l'); front = ('post', dict(turn=True, flip=True)) if s < 0 else ('gauge', dict(turn=True))
        K.bx(m, (-23.7, y0, 0), (23.7, y1, 179), {out: 'steel', 'f': front, **({'k': ('gauge', dict(turn=True))} if near else {})}, c)
        if near and s < 0:      # worn lower corner, 1 mm proud of the sheet
            K.quad(m, [(23.7 - c, -54.95, 0), (13, -54.95, 0), (13, -54.95, 11), (23.7 - c, -54.95, 11)], (0, -1, 0), 'sidechip', ((0, 1), (.24, 1), (.24, 0), (0, 0)))
        levels = [(a, b) for a, b in zip(TOPS, [t - 3 for t in TOPS[1:]] + [179])] if lod == 0 else [(8, 179)]
        for a, b in levels: K.bx(m, (-20.7, y0, a), (23.7, y1, b), {inn: 'deep'})
        if lod == 0: K.quad(m, [(23.75, s*52.4, 8), (23.75, s*52, 8), (23.75, s*52, 179), (23.75, s*52.4, 179)], (1, 0, 0), 'bevel', ((0, .9), (0, .1), (1, .1), (1, .9)))      # worn inner edge
    K.bx(m, (-20.7, -52, 179), (23.7, 52, 182), {'b': 'deep'})       # ceiling: the player looks up at it
    for a, b in levels: K.bx(m, (-23.7, -52, a), (-20.7, 52, b), {'f': 'deep'})
    K.bx(m, (-23.7, -52, 0), (-20.7, 52, 179), {'k': 'sheet'})
    K.bx(m, (-20.7, -52, 0), (23.6, 52, 8), {'f': 'gauge'})
    for i, z in enumerate(TOPS):
        f = {'t': ('wood', dict(ppc=6, ov=(0, 96, 40, 110, 66)[i], flip=i % 2 == 1)), 'f': 'rail'}
        if near and i: f['b'] = 'deep'
        K.bx(m, (-20.7, -52, z - 3), (23, 52, z), f, c and .25, 'f')
    return {'Body': (m, (0, 0, 0))}


K.finish(build)
