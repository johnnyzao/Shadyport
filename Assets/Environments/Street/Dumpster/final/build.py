"""Street container: tapered body with a real inside, folded rim, arched lid that tips back 100 degrees."""
import math
import os
import random
import sys
from mathutils import Matrix, Vector
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../StreetLamp/final'))
from street_kit import Street  # noqa: E402
random.seed(5)
kit = Street(__file__)
AXIS = (-51.25, 121.25)
SQ = [((1, -1), (1, 1), (1, 0, 0)), ((1, 1), (-1, 1), (0, 1, 0)), ((-1, 1), (-1, -1), (-1, 0, 0)), ((-1, -1), (1, -1), (0, -1, 0))]
along = lambda x, y, z: Matrix.Translation((x, y, z)) @ Matrix.Rotation(-math.pi/2, 4, 'X')     # turned parts lie along Y


def body(lod):
    m, c = kit.mesh(), 1.6 if lod == 0 else 0
    B, T, zb, zt = (38, 73), (46, 82), 15, 113
    for i, (a, b, n) in enumerate(SQ):
        k = (0, 1) if n[0] else (1, 0)
        P = lambda q, h, z, s: Vector((q[0]*h[0] - s*k[0]*0 - (0 if n[0] else q[0]*c), q[1]*h[1] - (q[1]*c if n[0] else 0), z))
        at = (.5, 1) if n[0] else (1, 1)
        kit.quad(m, P(a, T, zt, 0), P(b, T, zt, 0), P(b, B, zb, 0), P(a, B, zb, 0), 'panel', 284, at)
        if c:       # soft upright corner between this side and the next
            nn = SQ[(i + 1) % 4][2]
            Q = lambda h, z, w: Vector((b[0]*h[0] - (0 if w[0] else b[0]*c), b[1]*h[1] - (b[1]*c if w[0] else 0), z))
            f = kit.patch('wpanel', zt - zb, 2.2, 562, (i/3, .5))
            kit.add(m, (Q(T, zt, n), Q(B, zb, n), Q(B, zb, nn), Q(T, zt, nn)), [f(0, 0), f(zt - zb, 0), f(zt - zb, 2.2), f(0, 2.2)], (n, n, nn, nn))
    kit.quad(m, (B[0], -B[1], zb), (B[0], B[1], zb), (-B[0], B[1], zb), (-B[0], -B[1], zb), 'iron')
    kit.ring(m, 50, 86.5, 5.5, 5.5, 112, 120, 'iron', 'rim', under='iron' if lod < 2 else None, edge='wpanel', chamfer=.8 if lod == 0 else 0)
    U, F, zf = (44.5, 81), (36.5, 71.5), 19
    for a, b, _ in SQ:
        kit.quad(m, *[(q[0]*h[0], q[1]*h[1], z) for q, h, z in ((b, U, 120), (a, U, 120), (a, F, zf), (b, F, zf))], 'dark')
    kit.quad(m, (-F[0], -F[1], zf), (-F[0], F[1], zf), (F[0], F[1], zf), (F[0], -F[1], zf), 'dark')
    if lod == 0:
        slope = (T[0] - B[0])/(zt - zb)
        X = lambda z: B[0] + (z - zb)*slope
        for y in (-42, 0, 42):
            z0, z1, w, h = 27, 100, 2.6, 1.3
            lo, hi = [Vector((X(z), y, z)) for z in (z0, z1)]
            f = kit.patch('iron', z1 - z0, 2*w, 562, (random.random(), random.random()))
            up, o, s = Vector((0, 0, 2.2)), Vector((h, 0, 0)), Vector((0, w, 0))
            a0, a1, b0, b1, r0, r1 = lo - s, hi - s, lo + s, hi + s, lo + o + up, hi + o - up
            L = z1 - z0
            nl, nr, nf = (.6, -.8, 0), (.6, .8, 0), (1, 0, 0)
            kit.add(m, (a0, r0, r1, a1), [f(0, 0), f(2, w), f(L - 2, w), f(L, 0)], (nl, nf, nf, nl))
            kit.add(m, (r0, b0, b1, r1), [f(2, w), f(0, 2*w), f(L, 2*w), f(L - 2, w)], (nf, nr, nr, nf))
            kit.add(m, (a0, b0, r0), [f(0, 0), f(0, 2*w), f(2, w)], [(.7, 0, -.7)]*3)
            kit.add(m, (r1, b1, a1), [f(L - 2, w), f(L, 2*w), f(L, 0)], [(.7, 0, .7)]*3)
    for x in (30, -30):
        for y in (62, -62):
            if lod == 2: kit.bar(m, (x, y, 0), (x, y, 15.5), (4.5, 11), 'rubber', up=(1, 0, 0), caps=(0, 0)); continue
            n = (10, 6)[lod]
            kit.lathe(m, (0, 0), [(0, -2.3), (7, -2.3), (7, 2.3), (0, 2.3)], n, 'rubber', along(x, y, 7), phase=.5, soft=10)
            if lod == 0: kit.bar(m, (x, y, 9), (x, y, 15.4), (5.4, 6), 'iron', size_b=(5.4, 9), up=(1, 0, 0), caps=(1, 0))
    for s in (1, -1):
        turn = along(0, 0, 95) if s > 0 else Matrix.Translation((0, 0, 95)) @ Matrix.Rotation(math.pi/2, 4, 'X')
        rings = [(4.6, 79), (4.6, 82.6), (3, 82.6), (3, 90), (0, 90)] if lod == 0 else [(3.2, 79), (3.2, 90), (0, 90)]
        kit.lathe(m, (0, 0), rings, (8, 6, 4)[lod], (['iron', 'iron'] if lod == 0 else []) + ['steel', 'steel'], turn)
    for y in (-55, 55):
        if lod == 0: kit.lathe(m, (0, 0), [(0, -7), (1.25, -7), (1.25, 7), (0, 7)], 6, 'iron', along(AXIS[0], y, AXIS[1]))
        else: kit.bar(m, (AXIS[0], y - 7, AXIS[1]), (AXIS[0], y + 7, AXIS[1]), (2.5, 2.5), 'iron', caps=(0, 0), sides='tbfk' if lod == 1 else 'tk')
    return m


def lid(lod):
    m = kit.mesh()
    top = [[(-50, 125), (-44, 129.8), (-28, 133.8), (-8, 135), (14, 134), (34, 130), (50, 124.5)],
           [(-50, 125), (-36, 132), (-8, 135), (28, 131.6), (50, 124.5)], [(-50, 126), (-22, 135), (12, 135), (50, 124.5)]][lod]
    z0, w, t = 120.6, 86, 2
    outer = [(-50, z0)] + top + [(50, z0)]
    inner = [(x*(1 - t/50), z if z == z0 else z - t) for x, z in outer]
    flat = [Vector((-(b[1] - a[1]), 0, b[0] - a[0])).normalized() for a, b in zip(outer, outer[1:])]
    n = len(outer) - 1
    total = sum(math.dist(a, b) for a, b in zip(top, top[1:]))
    f = kit.patch('iron', 2*w, total, 562)
    done = 0
    for i in range(n):
        a, b, A, B = outer[i], outer[i + 1], inner[i], inner[i + 1]
        curved = 0 < i < n - 1
        na = (flat[i - 1] + flat[i]).normalized() if curved and i > 1 else flat[i]
        nb = (flat[i + 1] + flat[i]).normalized() if curved and i < n - 2 else flat[i]
        q = ((a[0], -w, a[1]), (a[0], w, a[1]), (b[0], w, b[1]), (b[0], -w, b[1]))
        if curved:
            d = math.dist(a, b)
            kit.add(m, q, [f(0, done), f(2*w, done), f(2*w, done + d), f(0, done + d)], (na, na, nb, nb))
            done += d
        else: kit.quad(m, *(q if i == n - 1 else (q[3], q[2], q[1], q[0])), 'rim', 9000) if i else kit.quad(m, q[2], q[3], q[0], q[1], 'rim', 9000)
        v = w - t
        g = kit.patch('iron', 2*v, total, 562)
        d, at = math.dist(A, B), min(max(done - (math.dist(a, b) if curved else 0), 0), total - math.dist(A, B))
        kit.add(m, ((B[0], -v, B[1]), (B[0], v, B[1]), (A[0], v, A[1]), (A[0], -v, A[1])), [g(0, at + d), g(2*v, at + d), g(2*v, at), g(0, at)], (-nb, -nb, -na, -na))
    for s in (1, -1):
        g = kit.patch('iron', 100, 15, 300)
        kit.add(m, [(x, s*w, z) for x, z in outer], [g(x + 50, 135 - z) for x, z in outer], [(0, s, 0)]*len(outer))
        g = kit.patch('iron', 100, 15, 300)
        kit.add(m, [(x, s*(w - t), z) for x, z in inner], [g(x + 50, 135 - z) for x, z in inner], [(0, -s, 0)]*len(inner))
    for a, b, _ in SQ:
        kit.quad(m, (50*a[0], w*a[1], z0), (50*b[0], w*b[1], z0), (48*b[0], (w - t)*b[1], z0), (48*a[0], (w - t)*a[1], z0), 'rim', 9000)
    kit.bar(m, (51.7, -30, 123), (51.7, 30, 123), (1.6, 2.4), 'dark', caps=(1, 1), sides='tbfk' if lod == 0 else 'tbf')
    if lod == 0:
        for y in (-25, 25): kit.bar(m, (49.8, y, 122.8), (51, y, 122.8), (3, 1.6), 'dark', caps=(0, 0))
    return m


kit.finish(lambda lod: {'Body': (body(lod), (0, 0, 0)), 'Lid': (lid(lod), (-AXIS[0]/100, 0, AXIS[1]/100))})
