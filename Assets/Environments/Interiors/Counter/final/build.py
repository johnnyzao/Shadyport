"""blender -b --factory-startup --python-exit-code 1 -P build.py. Shop counter, 180 x 68 x 105 cm."""
import os, sys
sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from shop_kit import Shop
K = Shop(__file__)


def build(lod):
    m, c, near = K.mesh(), (.3, 0, 0)[lod], lod < 2
    # Worktop, grain along the counter
    w = {'t': 'wood', 'f': 'woodedge', 'k': ('woodedge', dict(flip=True)), 'l': ('woodedge', dict(ppc=3.4, ou=60)), 'r': ('woodedge', dict(ppc=3.4, ou=300)), 'b': ('wood', dict(ppc=3.4))}
    if not near: w.pop('b')
    K.bx(m, (-34, -90, 101), (34, 90, 105), w, c, 'woodbevel')
    # Shell: front sheet with its worn lower border, two sides, back open to the staff
    K.bx(m, (26, -87, 17 if near else 8), (29, 87, 101), {'f': 'steel'}, 0)
    if near: K.bx(m, (26, -87, 8), (29, 87, 17), {'f': 'band'}, 0)
    for s in (1, -1):
        lo, hi = (-31, min(s*84, s*87), 8), (29, max(s*84, s*87), 101)
        out, inn = ('l', 'r') if s > 0 else ('r', 'l')
        f = {out: ('steel', dict(ppc=3.4, ou=30, ov=20)), 'k': ('gauge', dict(turn=True))}
        K.bx(m, lo, hi, f, c)
        K.bx(m, (-31, lo[1], 11), (26, hi[1], 101), {inn: 'deep'}, 0)
    if lod == 0:      # vertical edges of the front: thin worn line instead of a full bevel
        for s in (1, -1): K.quad(m, [(29.05, s*87, 8), (29.05, s*86.6, 8), (29.05, s*86.6, 101), (29.05, s*87, 101)], (1, 0, 0), 'bevel', ((0, 0), (0, 1), (1, 1), (1, 0)))
    # Raised panel, staff interior, shelf, plinth
    K.bx(m, (29, -64.8, 32.5), (30.6, 64.8, 83), {'f': ('spare', {}), **({k: 'frame' for k in 'lrtb'} if near else {})}, c and .25)
    K.bx(m, (23, -84, 11), (26, 84, 101), {'k': 'deep'}, 0)
    K.bx(m, (-31, -84, 8), (26, 84, 11), {'t': ('steel', dict(ppc=2)), 'k': 'gauge'} if near else {'t': ('steel', dict(ppc=2))}, 0)
    f = {'t': ('wood', dict(ppc=3.8, ov=80)), 'k': ('woodedge', dict(ppc=3.6))}
    if near: f['b'] = 'deep'
    K.bx(m, (-28.5, -84, 51), (26, 84, 55), f, c, 'woodbevel')
    K.bx(m, (-27, -83, 0), (25, 83, 8), {k: 'plinth' for k in 'flrk'}, 0)
    return {'Body': (m, (0, 0, 0))}


K.finish(build)
