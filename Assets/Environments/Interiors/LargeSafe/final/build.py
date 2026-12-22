"""Large steel safe, 95 x 82 x 148 cm: dial, five-spoke wheel, five bolts, two shelves."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/'Shared/SteelProps'))
from steel import Steel, math
K = Steel(__file__)


F, Y, Z0, Z1 = 36.5, 43.5, 12, 144


def spoke(m, a, lod):
    """Round bar from the hub outwards, thicker at the grip."""
    d, s = (0, math.sin(a), math.cos(a)), (0, math.cos(a), -math.sin(a)); n = (6, 4, 0)[lod]; x = F + 3.2
    at = lambda r, k, q: tuple(v + r*d[i] + q*(math.cos(k)*(i == 0) + math.sin(k)*s[i]) for i, v in enumerate((x, 0, 78)))
    if not n: K.face(m, [at(2, math.pi/2, 1.1), at(14, math.pi/2, 1.3), at(14, -math.pi/2, 1.3), at(2, -math.pi/2, 1.1)], (1, 0, 0), 'steel', [(0, 0), (.4, 0), (.4, 1), (0, 1)]); return
    A = [2*math.pi*i/n for i in range(n + 1)]; no = lambda k: tuple(math.cos(k)*(i == 0) + math.sin(k)*s[i] for i in range(3))
    for i, (p, q) in enumerate(zip(A, A[1:])): K.face(m, [at(2, p, .95), at(2, q, .95), at(14, q, 1.3), at(14, p, 1.3)], [no(p), no(q), no(q), no(p)], 'steel', [(0, i/n), (0, (i + 1)/n), (.4, (i + 1)/n), (.4, i/n)])
    K.face(m, [at(14, k, 1.3) for k in A[:-1]], d, 'steel', [(.5 + .02*math.cos(k), .5 + .4*math.sin(k)) for k in A[:-1]])


def build(lod):
    c = .7 if lod == 0 else 0; b, d, w, h, n = [K.mesh() for _ in range(5)]
    K.shell(b, (-41, -47.5, 8), (F, 47.5, 148), [(-Y, Y, Z0, Z1)], c, 'green', 'dark', lod < 2, inner=lod < 2)
    K.bx(b, (-40, -46, 0), (F - 1.5, 46, 8), {'flr' + ('k' if lod < 2 else ''): ('p_green', (.05, .8, .95, .95))})
    if lod < 2:
        K.hinge(b, F, -Y, (34, 122), lod, 1.2, 15)
        for z in (56, 100): K.bx(b, (-39.5, -Y, z), (F - 8, Y, z + 1.6), {'t': 'light', 'f': 'steel', **({'b': 'dark'} if lod == 0 else {})})
    if lod == 0:
        for z in (34, 122): K.bx(b, (F, -Y - 3.7, z - 6), (F + .6, -Y - 1.25, z + 6), {'flrtb': ('steel', (0, 0, .4, 1), True)})
    K.leaf(d, F, 5, -Y + .3, Y - .3, Z0 + .3, Z1 - .3, .4 if c else 0, 'green', 'dark', lod)
    s = (20, 8, 6)[lod]
    if lod == 0: K.tube(w, (0, 104), 0, 6.8, F, F + .8, s, 'steel', 'steel')
    K.tube(w, (0, 104), 0, 5.8, F + (.8 if lod == 0 else 0), F + 3, s, 'steel', 'dial', r2=5.4)
    if lod == 0: K.tube(h, (0, 78), 0, 4.4, F, F + 1, 16, 'steel', 'steel')
    K.tube(h, (0, 78), 0, 3, F + (1 if lod == 0 else 0), F + 4.5, (12, 6, 5)[lod], 'steel', 'steel', r2=2.6)
    for i in range(5): spoke(h, 2*math.pi*i/5, lod)
    for i in range(5): K.tube(n, (F - 2.5, 24 + 27*i), 1, 1.7, Y - .3, Y + 2.9, (10, 5, 3)[lod], 'steel', 'steel' if lod == 0 else None)
    return {'Body': b, 'Door': d, 'Dial': w, 'Wheel': h, 'Bolts': n}


K.done(build)
