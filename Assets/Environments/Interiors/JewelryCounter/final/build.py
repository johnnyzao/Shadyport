"""Jewellery counter, 150 x 62 x 95 cm: walnut base, brass frame, glass top with a sliding pane at the back."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/'Shared/SteelProps'))
from steel import Steel, math
K = Steel(__file__)


X, Y = 31, 75


def build(lod):
    c = .25 if lod == 0 else 0; b, g, s = K.mesh(), K.mesh(), K.mesh(); near = lod < 2; w = 2.2
    K.bx(b, (-X + .5, -Y + .5, 1), (X - .5, Y - .5, 60), {'fk': 'walnut', 'lr': ('walnut', (.1, 0, .6, 1))})
    T = ('brass', (0, 0, 1, 1), True); L = 'brass'
    for x in (-X, X - w):
        for y in (-Y, Y - w): K.bx(b, (x, y, 0), (x + w, y + w, 95), {'fklr' if near else ('f' if x > 0 else 'k') + ('l' if y > 0 else 'r'): T, 't': L}, c)
    for z in ((0, 60, 93) if lod == 0 else (60, 93)):
        h = {**({'t': L} if near else {}), **({'b': L} if z == 93 and lod == 0 else {})}
        for x in (-X, X - w): K.bx(b, (x + .05, -Y + w, z), (x + w - .05, Y - w, z + 1.95), {('fk' if near else 'f' if x > 0 else 'k'): L, **h})
        for y in (-Y, Y - w): K.bx(b, (-X + w, y + .05, z), (X - w, y + w - .05, z + 1.95), {('lr' if near else 'l' if y > 0 else 'r'): L, **h})
    K.bx(b, (-X + w, -Y + w, 61), (X - w, Y - w, 61.5), {'t': 'velvet'})
    a = 61.95
    K.bx(g, (-X + 1, -Y + 1, a), (X - 1, Y - 1, 94), {'flrt': 'glass'})
    K.bx(g, (-X + .6, -.5, a), (-X + .8, Y - w, 93), {'k': 'glass'})
    K.bx(s, (-X + 1.6, -Y + w + .1, a), (-X + 2, 1, 93), {'k': 'glass'})
    return {'Body': b, 'Glass': g, 'Slider': s}


K.done(build)
