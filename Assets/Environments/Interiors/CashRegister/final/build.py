"""blender -b --factory-startup --python-exit-code 1 -P build.py. Cash register, 42 x 40 x 25 cm, the drawer slides 27.2 cm."""
import math, os, sys
sys.path.append(os.path.normpath(os.path.dirname(os.path.abspath(__file__)) + "/../../Counter/final"))
from shop_kit import Shop
K = Shop(__file__)


A, B = (17.2, 12.9), (-5.6, 22.4)       # slope of the keypad: front and back, x and z


def body(lod):
    m, c, near = K.mesh(), (.3, 0, 0)[lod], lod < 2
    w = {'t': ('wood', dict(ppc=11, ov=60)), 'f': ('woodedge', dict(ppc=10.8)), 'l': ('woodedge', dict(ppc=10.8, ou=90)), 'r': ('woodedge', dict(ppc=10.8, ou=300)), 'k': ('woodedge', dict(ppc=10.8, flip=True))}
    K.bx(m, (-20, -21, 22.4), (-4.4, 21, 25), w, c and .4, 'woodbevel')
    # Housing: side profile, slope with keypad and display, lip, back
    prof = [(-20, 11.6), (A[0], 11.6), A, B, (-20, 22.4)]
    for s in (1, -1): K.quad(m, [(x, s*21, z) for x, z in prof], (0, s, 0), 'steel', [((x + 20)/40, (25 - z)/40) for x, z in prof])
    dx, dz = B[0] - A[0], B[1] - A[1]; L = (dx*dx + dz*dz)**.5; n = (dz/L, 0, -dx/L); e = .35 if lod == 0 else 0
    at = lambda t, y: (A[0] + dx*t, y, A[1] + dz*t); k = 19.6/L
    for t0, t1, reg in ((0, k, 'keypad'), (k, 1, 'screen')):
        K.quad(m, [at(t1, 21 - e), at(t1, -21 + e), at(t0, -21 + e), at(t0, 21 - e)], n, reg)
    if e:       # worn edge between slope and sides
        for s in (1, -1): K.quad(m, [at(0, s*21), at(1, s*21), at(1, s*(21 - e)), at(0, s*(21 - e))], [(0, s, 0)]*2 + [n]*2, 'bevel', ((0, .8), (.4, .8), (.4, .2), (0, .2)))
    K.quad(m, [(A[0], 21, A[1]), (A[0], -21, A[1]), (A[0], -21, 11.6), (A[0], 21, 11.6)], (1, 0, 0), 'frame', ((0, .2), (1, .2), (1, .7), (0, .7)))
    if near: K.quad(m, [(A[0], 21, 11.6), (A[0], -21, 11.6), (-20, -21, 11.6), (-20, 21, 11.6)], (0, 0, -1), 'deep')
    K.bx(m, (-20, -21, 11.6), (0, 21, 22.4), {'k': 'gauge'})
    # Base, a hair narrower so the joint reads
    for s in (1, -1):
        y0, y1 = sorted((s*19.6, s*20.8)); out, inn = ('l', 'r') if s > 0 else ('r', 'l')
        K.bx(m, (-19.9, y0, 0), (17, y1, 11.6), {out: ('spare', {}), 'f': ('gauge', dict(turn=True))}, 0)
        if near:
            K.bx(m, (-18.7, y0, 1), (17, y1, 11.6), {inn: 'deep'})
        if lod == 0: K.bx(m, (-12, *sorted((s*19.6, s*19.25))[:1], 4.1), (16.5, max(s*19.6, s*19.25), 6), {inn: 'runner'})
    K.bx(m, (-19.9, -20.8, 0), (-18.7, 20.8, 11.6), {'k': 'gauge'})
    if near:
        K.bx(m, (-19.9, -19.6, 1), (-18.7, 19.6, 11.6), {'f': 'deep'})
        K.bx(m, (-18.7, -19.6, 0), (17, 19.6, 1), {'t': 'deep', 'f': 'gauge'})
    return m


def drawer(lod):
    m, c, near = K.mesh(), (.3, 0, 0)[lod], lod < 2
    f = {'f': 'drawer', 'l': 'post', 'r': 'post', 't': 'gauge'}
    if near: f['k'] = 'deep'
    if lod == 0: f['b'] = 'gauge'
    K.bx(m, (17.1, -21, .4), (18.9, 21, 11.3), f, c)
    pull = {'f': 'metal', 't': ('metal', dict(ppc=10)), 'l': ('metal', dict(ppc=10)), 'r': ('metal', dict(ppc=10)), 'b': ('metal', dict(ppc=10))}
    if not near: pull = {k: pull[k] for k in 'ft'}
    K.bx(m, (18.9, -7.2, 5.9), (20, 7.2, 7.7), pull)
    if near:
        n = 12 if lod == 0 else 6; cy, cz, r = -14.2, 6.4, 1.5; p = [(cy + r*math.cos(2*math.pi*i/n), cz + r*math.sin(2*math.pi*i/n)) for i in range(n)]
        K.quad(m, [(19.35, y, z) for y, z in p], (1, 0, 0), 'lock', [(.5 - (y - cy)/r*.395, .5 - (z - cz)/r*.395) for y, z in p])
        if lod == 0:
            for (ya, za), (yb, zb) in zip(p, p[1:] + p[:1]):
                K.quad(m, [(18.9, ya, za), (18.9, yb, zb), (19.35, yb, zb), (19.35, ya, za)], [(0, (y - cy)/r, (z - cz)/r) for y, z in ((ya, za), (yb, zb), (yb, zb), (ya, za))], 'rail', ((0, 0), (.1, 0), (.1, 1), (0, 1)))
    # Tray: four long compartments and one cross divider
    x0, x1, ty, zb, zt, t = -16, 17.1, 18.6, 1.4, 9.4, .6
    if near:
        K.bx(m, (x0, -ty, zb), (x1, ty, zb + .6), {'t': 'tray'})
        for s in (1, -1):
            y0, y1 = sorted((s*ty, s*(ty - t))); out, inn = ('l', 'r') if s > 0 else ('r', 'l')
            K.bx(m, (x0, y0, zb), (x1, y1, zt), {out: 'gauge', inn: 'tray', 't': 'frame'})
            if lod == 0:
                a, b = sorted((s*ty, s*(ty + .45))); K.bx(m, (x0, a, 4.2), (x1, b, 5.9), {out: 'runner', 't': 'rail'})
        K.bx(m, (x0, -ty + t, zb), (x0 + t, ty - t, zt), {'f': 'tray', 't': 'frame', 'k': 'gauge'})
        for y in (-9, 0, 9): K.bx(m, (x0 + t, y - .25, zb + .6), (x1, y + .25, 8), {'l': 'tray', 'r': 'tray', 't': 'frame'})
        K.bx(m, (4.6, -ty + t, zb + .6), (5.1, ty - t, 7.7), {'f': 'tray', 'k': 'tray', 't': 'frame'} if lod == 0 else {'f': 'tray', 't': 'frame'})
    else: K.bx(m, (x0, -ty, zb), (x1, ty, zt), {'t': 'tray', 'l': 'gauge', 'r': 'gauge'})
    return m


def build(lod): return {'Body': (body(lod), (0, 0, 0)), 'Drawer': (drawer(lod), (-.171, 0, .058))}


K.finish(build)
