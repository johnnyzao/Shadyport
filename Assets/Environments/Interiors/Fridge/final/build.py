"""Fridge, 74 x 74 x 185 cm: one door with a steel bar, glass shelves, a drawer and door trays."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/'Shared/SteelProps'))
from steel import Steel, math
K = Steel(__file__)


F, Y, Z0, Z1 = 32.5, 34.4, 13, 182


def build(lod):
    c = .8 if lod == 0 else 0; b, d, g = K.mesh(), K.mesh(), K.mesh()
    K.shell(b, (-37, -37, 0), (F, 37, 185), [(-Y, Y, Z0, Z1)], c, 'cream', 'light', lod < 2, back=4, inner=lod < 2)
    K.bx(b, (F, -32, 2.5), (F + .4, 32, 10.5), {'f': 'grille', **({'tlr': 'black'} if lod == 0 else {})})
    if lod < 2: K.hinge(b, F, -Y, (18, 177), lod, .85, 6)
    if lod < 2: K.bx(b, (-33, -Y + 2, 14), (F - 11, Y - 2, 38), {'ft': 'light'}, .5 if lod == 0 else 0); K.bx(b, (F - 11, -9, 33), (F - 10, 9, 35), {'ftb' if lod == 0 else 'f': 'steel'})
    K.leaf(d, F, 4, -Y + .3, Y - .3, Z0 + .3, Z1 - .3, .6 if c else 0, 'cream', 'light', lod)
    K.bar(d, F, 37, Y - 6.4, Y - 3.8, 78, 138, 'steel', lod)
    if lod == 0:
        for z in (30, 78, 126): K.bx(d, (F - 10, -Y + 5, z), (F - 4, Y - 5, z + 8), {'klrtb': 'light'})
    if lod < 2:
        for z in (44, 78, 112, 146): K.bx(g, (-33, -Y, z), (F - 11, Y, z + .8), {'tf' if lod == 0 else 't': 'glass'})
    else: K.bx(g, (-33, -Y, 78), (F - 11, Y, 78.8), {'t': 'glass'})
    return {'Body': b, 'Door': d, 'Glass': g}


K.done(build)
