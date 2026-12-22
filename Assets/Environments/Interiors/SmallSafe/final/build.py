"""Small steel safe, 48 x 38 x 38 cm: dial, lever, two bolts and a hinged door."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/'Shared/SteelProps'))
from steel import Steel, math
K = Steel(__file__)


F, Y, Z0, Z1 = 16, 20.8, 3.2, 34.8      # front, half opening, opening


def build(lod):
    c = .4 if lod == 0 else 0; b, d, w, h, n = [K.mesh() for _ in range(5)]
    K.shell(b, (-19, -24, 0), (F, 24, 38), [(-Y, Y, Z0, Z1)], c, 'char', 'dark', lod < 2, inner=lod < 2)
    if lod < 2: K.hinge(b, F, -Y, (9, 29), lod); K.bx(b, (-15, -Y, 12), (F - 5, Y, 13), {'t': 'dark', 'f': ('steel', (0, 0, 1, .3))} if lod == 0 else {'t': 'dark'})
    if lod == 0:
        for z in (9, 29): K.bx(b, (F, -Y - 2.6, z - 2.6), (F + .5, -Y - .9, z + 2.6), {'flrtb': ('steel', (0, 0, .3, 1), True)})
    K.leaf(d, F, 3, -Y + .3, Y - .3, Z0 + .3, Z1 - .3, .25 if c else 0, 'char', 'dark', lod)
    s = (20, 8, 6)[lod]
    if lod == 0: K.tube(w, (-1, 19), 0, 5.2, F, F + .7, s, 'steel', 'steel')
    K.tube(w, (-1, 19), 0, 4.5, F + (.7 if lod == 0 else 0), F + 2.6, s, 'steel', 'dial', r2=4.2)
    if lod == 0: K.tube(h, (11.5, 19), 0, 1.3, F, F + 1.6, 8, 'black'); K.bx(h, (F + 1.6, 9.9, 17.7), (19, 18, 20.3), {'fklrtb': 'black'}, .3)
    else: K.bx(h, (F + 1.6, 9.9, 17.7), (19, 18, 20.3), {'ftlb' if lod == 1 else 'f': 'black'})
    for z in (10, 28): K.tube(n, (F - 1.5, z), 1, 1.1, Y - .3, Y + 1.9, (10, 5, 3)[lod], 'steel', 'steel' if lod == 0 else None)
    return {'Body': b, 'Door': d, 'Dial': w, 'Lever': h, 'Bolts': n}


K.done(build)
