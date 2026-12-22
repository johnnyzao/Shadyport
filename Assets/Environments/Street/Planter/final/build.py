"""Street planter: iron corners and rim, three boards a side, clipped box hedge of plain opaque geometry."""
import math
import os
import random
import sys
from mathutils import Vector
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../StreetLamp/final'))
from street_kit import Street  # noqa: E402
kit = Street(__file__)


def board(m, a, b, n, z0, z1, region, c):
    """Outer face of one board, with its two soft edges on level 0."""
    n = Vector(n)
    P = lambda p, z, back=0: Vector((*p, z)) - n*back
    kit.quad(m, P(a, z1 - c), P(b, z1 - c), P(b, z0 + c), P(a, z0 + c), region, 562)
    if not c: return
    L = (Vector(a) - Vector(b)).length
    for zi, zo, v in ((z1 - c, z1, (0, 0, 1)), (z0 + c, z0, (0, 0, -1))):
        f = kit.patch('wwood', L, 1.2, 562, (random.random(), .5))
        kit.add(m, (P(a, zi), P(b, zi), P(b, zo, c), P(a, zo, c)), [f(0, 1.2), f(L, 1.2), f(L, 0), f(0, 0)], (n, n, v, v))


def hedge(m, lod):
    n = (16, 10, 8)[lod]
    levels = [[(20, 60, 37), (23, 63, 44.5), (22.6, 62.6, 55), (19.5, 59.5, 60.6)], [(21, 61, 37), (23, 63, 52), (19, 59, 60.8)], [(22, 62, 37), (21, 61, 60.8)]][lod]
    # Plan points: corners cut, long sides divided. Same count in front and behind, so the top closes in strips.
    half = n//2
    ys = [-1 + 2*i/(half - 1) for i in range(half)]
    plan = [(1 if 0 < i < half - 1 else .8, y) for i, y in enumerate(ys)]
    plan += [(-x, y) for x, y in plan[::-1]]
    noise = [[random.uniform(-1.1, 1.1) if lod < 2 else 0 for _ in range(n)] for _ in levels]
    rings = [[Vector((hx*x + noise[k][i]*(1 if x > 0 else -1), hy*y, z + (noise[k][i]*.7 if k == len(levels) - 1 else 0))) for i, (x, y) in enumerate(plan)] for k, (hx, hy, z) in enumerate(levels)]
    if lod: rings[-1][half//2].z = 62

    def out(p, k):
        up = (-.15, .05, .35, .9)[min(3, k + (4 - len(levels)))]
        q = Vector((p.x/23, 0 if abs(p.y) < 55 else p.y/63*1.2, 0))
        return (q.normalized() + Vector((0, 0, up))).normalized()
    spots = []

    def face(pts, nr):
        a, b = Vector(pts[1]) - Vector(pts[0]), Vector(pts[-1]) - Vector(pts[0])
        lu, lv = max(a.length, 1), max(b.length, 1)
        f = kit.patch('leaves', lu*1.05, lv*1.05, 520, (random.random(), random.random()))
        A = a.normalized()
        B = (b - A*b.dot(A)).normalized()
        g = lambda p: (min(max((Vector(p) - Vector(pts[0])).dot(A), 0), lu*1.05), min(max((Vector(p) - Vector(pts[0])).dot(B), 0), lv*1.05))
        for tri in ((0, 1, 2), (0, 2, 3)):
            kit.add(m, [pts[i] for i in tri], [f(*g(pts[i])) for i in tri], [nr[i] for i in tri])
        spots.append((sum(map(Vector, pts), Vector())/4, pts, sum(map(Vector, nr), Vector()).normalized()))
    for k in range(len(rings) - 1):
        for i in range(n):
            j = (i + 1) % n
            q = [rings[k][i], rings[k][j], rings[k + 1][j], rings[k + 1][i]]
            face(q, [out(q[0], k), out(q[1], k), out(q[2], k + 1), out(q[3], k + 1)])
    top, up = rings[-1], Vector((0, 0, 1))
    for i in range(half - 1):
        q = [top[i], top[i + 1], top[n - 2 - i], top[n - 1 - i]]
        face(q, [(out(p, 9) + up).normalized() for p in q])
    # Loose leaves break the outline, thickest along the top edge.
    first = True
    pool = [s for s in spots if s[0].z > 47]
    for _ in range((84, 26, 0)[lod]):
        _, q, nr = random.choice(pool)
        u, v = random.random(), random.random()
        p = (q[0]*(1 - u) + q[1]*u)*(1 - v) + (q[3]*(1 - u) + q[2]*u)*v
        # Leaves lie almost flat and lift at the tip, so one side is enough.
        t = Vector((random.uniform(-1, 1), random.uniform(-1, 1), random.uniform(-.2, 1)))
        t = (t - nr*t.dot(nr)).normalized()
        d = (t + nr*random.uniform(.35, .95)).normalized()
        side = nr.cross(t)
        L, w = random.uniform(3.6, 5.2), random.uniform(1.0, 1.4)
        p = p - nr*.5
        k = (62 - p.z)/(d*L).z if d.z > 0 else 9
        if k < 1: L *= max(k, .3)
        if first and lod == 0: p.z, first = 62 - (d*L).z, False
        pts = [p, p + d*L*.55 + side*w, p + d*L, p + d*L*.55 - side*w]
        if max(t.z for t in pts) > 62: continue
        x, y, rw, rh = kit.regions['leaf']
        normal = (d.cross(side)).normalized()
        if normal.dot(nr) < 0: normal = -normal
        kit.add(m, pts, [(x + 2, y + rh/2), (x + rw*.55, y + 1), (x + rw - 2, y + rh/2), (x + rw*.55, y + rh - 1)], [(normal*.6 + nr*.6).normalized()]*4)


def build(lod):
    random.seed(7)
    m, c = kit.mesh(), .5 if lod == 0 else 0
    for x in (27.5, -27.5):
        for y in (67.5, -67.5):
            kit.bar(m, (x, y, 0), (x, y, 39.2), (5, 5), 'iron', c, 'wiron', up=(1, 0, 0), caps=(0, 0), sides='tbfk' if lod < 2 else ('t' if x > 0 else 'b') + ('f' if y > 0 else 'k'))
    kit.ring(m, 30, 70, 5, 5, 39.2, 42, 'iron', 'iron', inner='iron' if lod < 2 else None, edge='wiron', chamfer=c, deep=37)
    k = 0
    for a, b, n in (((1, -1), (1, 1), (1, 0, 0)), ((1, 1), (-1, 1), (0, 1, 0)), ((-1, 1), (-1, -1), (-1, 0, 0)), ((-1, -1), (1, -1), (0, -1, 0))):
        hx, hy = (29.2, 65.2) if n[0] else (25.2, 69.2)
        A, B = (a[0]*hx, a[1]*hy), (b[0]*hx, b[1]*hy)
        for i in range(3):
            board(m, A, B, n, 5.4 + i*11.3, 16.2 + i*11.3, f'plank{(k + i) % 4}', c)
        s = [(p[0] - n[0]*1.1, p[1] - n[1]*1.1) for p in (A, B)]
        kit.quad(m, (*s[0], 39.4), (*s[1], 39.4), (*s[1], 5.8), (*s[0], 5.8), 'dark')
        k += 1
    z = 38 if lod < 2 else 41.8
    kit.quad(m, (-25.2, -65.2, z), (-25.2, 65.2, z), (25.2, 65.2, z), (25.2, -65.2, z), 'soil')
    hedge(m, lod)
    return {'Body': (m, (0, 0, 0))}


kit.finish(build)
