"""Twenty-foot container, 244 x 606 x 259 cm. Real corrugation on the walls, two leaves with pressed panels."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/"Shared/YardProps"))
from yard import Yard
kit = Yard(__file__, 'crail')
L, W, H = 3.03, 1.22, 2.59          # castings reach the full size
E, FL, FZ = .006, .17, .16          # rails set back, floor height, underside of the leaf
FP = -2.94                          # frame plane behind the leaves, front is -X
WAVE, NS = .261, 22


def wall(m, lod, side):
    """Trapezoidal sheet along X. side 1 or -1; the outer flat sits 12 mm inside the rails."""
    a0, z0, z1 = -NS*WAVE/2, .14, 2.50; yo, yi = side*(W - .018), side*(W - .054)
    sheet(m, lod, lambda s, y, z: (a0 + s, y, z), lambda n, k: (n, side*k, 0), NS, yo, yi, z0, z1, side)


def sheet(m, lod, at, nrm, count, out, inn, z0, z1, side):
    steps = [(0, .072, out, out), (.072, .1305, out, inn), (.1305, .2025, inn, inn), (.2025, WAVE, inn, out)] if lod < 2 else [(0, .1305, out, inn), (.1305, WAVE, inn, out)]
    x, y, w, h = kit.regions['paint']; xi, yy, wi, hi = kit.regions['inner']; d = abs(out - inn)
    for i in range(count):
        k = i % 9 if side > 0 else 8 - (i + 4) % 9
        for a, b, p, q in steps:
            run = b - a; rise = 0 if p == q else (d if p == out else -d); g = (run*run + rise*rise)**.5; n = nrm(rise/g, run/g)
            pts = [at(i*WAVE + a, p, z0), at(i*WAVE + b, q, z0), at(i*WAVE + b, q, z1), at(i*WAVE + a, p, z1)]; u0, u1 = ((k*WAVE + v)/(9*WAVE)*w + x for v in (a, b))
            m.poly(pts, [n]*4, [(u0, y + h), (u1, y + h), (u1, y), (u0, y)])
            if lod == 0:  # inside: shifted straight in, so the folds stay closed
                e = .002 if inn > out else -.002; back = [at(i*WAVE + a, p + e, z0), at(i*WAVE + b, q + e, z0), at(i*WAVE + b, q + e, z1), at(i*WAVE + a, p + e, z1)]; j = i % 4; u0, u1 = ((j*WAVE + v)/(4*WAVE)*wi + xi for v in (a, b))
                m.poly(back, [tuple(-t for t in n)]*4, [(u0, yy + hi), (u1, yy + hi), (u1, yy), (u0, yy)])


def cut(a, b, n):
    """n equal spans: each carries the four painted waves of 'inner'."""
    return [(a + (b - a)*i/n, a + (b - a)*(i + 1)/n) for i in range(n)]


def rail(m, lo, hi, skip, parts=1, bevel=.006):
    k = max(range(3), key=lambda k: hi[k] - lo[k]); step = (hi[k] - lo[k])/parts
    for i in range(parts):
        a, b = list(lo), list(hi); a[k] = lo[k] + i*step; b[k] = lo[k] + (i + 1)*step
        kit.bar(m, tuple(a), tuple(b), 'crail', bevel, skip)


def leaf(m, lod, s):
    """s 1: viewer's left (+Y)."""
    x0, x1, ya, yb, za, zb = -2.995, -2.95, .008, 1.12, FZ, 2.44
    P = lambda x, y, z: (x, s*y, z)
    f = kit.to('paint', (1, 1.12, -1.12), (2, zb, za)); inner = kit.to('inner', (1, -s*ya, -s*yb), (2, zb, za))
    kit.quad(m, [P(x1, ya, za), P(x1, yb, za), P(x1, yb, zb), P(x1, ya, zb)], (1, 0, 0), inner)
    dark = lambda q: (lambda r: (r[0] + 4 + (q[2] - za)/2.3*60 + abs(q[1])*12, r[1] + 4 + (q[0] - x0)*700 + abs(q[1])*20))(kit.regions['foam'])
    for y, n in ((ya, -s), (yb, s)): kit.quad(m, [P(x0, y, za), P(x1, y, za), P(x1, y, zb), P(x0, y, zb)], (0, n, 0), dark)
    for z, n in ((za, -1), (zb, 1)): kit.quad(m, [P(x0, ya, z), P(x0, yb, z), P(x1, yb, z), P(x1, ya, z)], (0, 0, n), dark)
    if lod: kit.quad(m, [P(x0, ya, za), P(x0, yb, za), P(x0, yb, zb), P(x0, ya, zb)], (-1, 0, 0), f)
    else:
        a, b, dep, sl = .36, .98, .022, .03; q = lambda p, n: kit.quad(m, p, n, f); rows = [(.32 + i*.425, .32 + i*.425 + .325) for i in range(5)]
        for u, v in ((ya, a), (b, yb)): q([P(x0, u, za), P(x0, v, za), P(x0, v, zb), P(x0, u, zb)], (-1, 0, 0))
        edges = [za] + [z for r in rows for z in r] + [zb]
        for z, zz in zip(edges[::2], edges[1::2]): q([P(x0, a, z), P(x0, b, z), P(x0, b, zz), P(x0, a, zz)], (-1, 0, 0))
        g = (dep*dep + sl*sl)**.5; i, o = dep/g, sl/g; xd = x0 + dep
        for z, zz in rows:
            q([P(xd, a + sl, z + sl), P(xd, b - sl, z + sl), P(xd, b - sl, zz - sl), P(xd, a + sl, zz - sl)], (-1, 0, 0))
            q([P(x0, a, z), P(x0, b, z), P(xd, b - sl, z + sl), P(xd, a + sl, z + sl)], (-o, 0, i)); q([P(x0, a, zz), P(x0, b, zz), P(xd, b - sl, zz - sl), P(xd, a + sl, zz - sl)], (-o, 0, -i))
            q([P(x0, a, z), P(x0, a, zz), P(xd, a + sl, zz - sl), P(xd, a + sl, z + sl)], (-o, s*i, 0)); q([P(x0, b, z), P(x0, b, zz), P(xd, b - sl, zz - sl), P(xd, b - sl, z + sl)], (-o, -s*i, 0))
    box = lambda xa, xb, u, v, z, zz, r, bev, skip: kit.bar(m, (xa, min(s*u, s*v), z), (xb, max(s*u, s*v), zz), r, bev, skip)
    if s > 0: box(-2.985, -2.955, -.0075, .0075, za + .01, zb - .01, 'foam', 0, '+x -y +y -z +z')  # seal between the leaves
    box(-3.026, -2.999, .172, .199, za + .03, zb - .03, 'galv', .008 if lod == 0 else 0, '+x' + (' -z +z' if lod else ''))
    if lod < 2: box(-3.028, -3.004, .20, .43, 1.055, 1.085, 'galv', .004 if lod == 0 else 0, '+x' if lod else '')
    if lod == 0:
        for z in (.26, 1.03, 2.23): box(-3.0285, x0, .150, .221, z, z + .11, 'galv', .003, '+x')
        for z in (.36, 1.22, 2.08): box(-3.003, x0, 1.00, yb, z, z + .13, 'crail', .002, '+x')


def build(lod):
    b, le, ri = kit.mesh(), kit.mesh(), kit.mesh(); bv = .006 if lod == 0 else 0
    full = lod == 2; l, w, h = (L, W, H) if full else (L - E, W - E, H - E); base = 0 if full else .02
    for s in (1, -1): wall(b, lod, s)
    sheet(b, lod, lambda t, x, z: (x, -4*WAVE + t, z), lambda n, k: (k, n, 0), 8, L - .018, L - .054, .14, 2.50, 1)
    # posts, rails, header and sill
    for s in (1, -1):
        ya, yb = sorted((s*w, s*(W - .18)))
        kit.bar(b, (FP, ya, base), (-2.86, yb, h), 'crail', bv, '-z' + ('' if full else ' +z')); kit.bar(b, (2.84, ya, base), (l, yb, h), 'crail', bv, '-z' + ('' if full else ' +z'))
        ya, yb = sorted((s*w, s*(W - .075))); inside = '+y' if s < 0 else '-y'
        n = 3 if lod < 2 else 1; rail(b, (-2.86, ya, base), (2.84, yb, .155), '-x +x -z ' + inside, n, 0); rail(b, (-2.86, ya, 2.485), (2.84, yb, h), '-x +x', n, 0)
    top = W - .18
    kit.bar(b, (FP, -top, base), (-2.86 + bv, top, FL), 'crail', bv, '-y +y -z'); kit.bar(b, (FP, -top, 2.42), (-2.86, top, h), 'crail', bv, '-y +y')
    kit.bar(b, (2.90, -top, base), (l, top, .155), 'crail', 0, '-y +y -z -x'); kit.bar(b, (2.90, -top, 2.485), (l, top, h), 'crail', 0, '-y +y')
    if full:  # the leaves stop short of the full length, the sill keeps the size
        kit.bar(b, (-L, -W, 0), (FP, W, .12), 'crail', 0, '-z +x'); kit.bar(b, (-L, -W, 2.47), (FP, W, H), 'crail', 0, '+x')
    # roof
    rz, x0, x1, y1 = H - .022, -2.86, 2.90, W - .075; pt = lambda sub: kit.to('paint', (1, y1, -y1), (0, x1, x0), sub)
    if lod == 0:
        n = 12; step = (x1 - x0)/n; x, y, pw, ph = kit.regions['paint']
        for i in range(n):
            a = x0 + i*step; u = lambda q, a=a, i=i: (x + ((y1 - q[1])/(2*y1) if i % 2 else (y1 + q[1])/(2*y1))*pw, y + 10 + ((i % 4) + (q[0] - a)/step)*ph*.2)
            for p, q, zp, zq in ((0, .30, rz, rz), (.30, .33, rz, rz - .014), (.33, step - .03, rz - .014, rz - .014), (step - .03, step, rz - .014, rz)):
                g = ((q - p)**2 + (zq - zp)**2)**.5; kit.quad(b, [(a + p, -y1, zp), (a + q, -y1, zq), (a + q, y1, zq), (a + p, y1, zp)], (-(zq - zp)/g, 0, (q - p)/g), u)
    else: kit.quad(b, [(x0, -y1, rz), (x1, -y1, rz), (x1, y1, rz), (x0, y1, rz)], (0, 0, 1), pt((0, 0, 1, .8)))
    if lod < 2:  # inside: ceiling and floor boards, plain walls further away
        for u, v in cut(x0, x1, 5): kit.quad(b, [(u, -1.16, 2.50), (v, -1.16, 2.50), (v, 1.16, 2.50), (u, 1.16, 2.50)], (0, 0, -1), kit.to('inner', (0, u, v), (1, 1.16, -1.16), (0, 0, 1, .7)))
        n = 5 if lod == 0 else 1; step = (x1 + .07 - x0)/n
        for i in range(n): a = x0 + i*step; kit.quad(b, [(a, -1.17, FL), (a + step, -1.17, FL), (a + step, 1.17, FL), (a, 1.17, FL)], (0, 0, 1), kit.to('bwood', (1, 1.17, -1.17), (0, a, a + step) if i % 2 else (0, a + step, a)))
        if lod:
            for s in (1, -1):
                for u, v in cut(x0, 2.97, 5): kit.quad(b, [(u, s*1.16, FL), (v, s*1.16, FL), (v, s*1.16, 2.5), (u, s*1.16, 2.5)], (0, -s, 0), kit.to('inner', (0, u, v), (2, 2.5, FL)))
            for u, v in cut(-1.16, 1.16, 2): kit.quad(b, [(2.97, u, FL), (2.97, v, FL), (2.97, v, 2.5), (2.97, u, 2.5)], (-1, 0, 0), kit.to('inner', (1, u, v), (2, 2.5, FL)))
    if not full:
        for x in (-L, L - .18):
            for y in (-W, W - .16):
                for z in (0, H - .118): kit.box(b, (x, y, z), (x + .18, y + .16, z + .118), 0, {f: kit.to('rcast', *{0: ((1, y, y + .16), (2, z + .118, z)), 1: ((0, x, x + .18), (2, z + .118, z)), 2: ((0, x, x + .18), (1, y, y + .16))}[ '-x+x-y+y-z+z'.index(f)//4]) for f in ('-x', '+x', '-y', '+y', '-z', '+z') if not (lod and f in (('+x' if x < 0 else '-x'), ('+y' if y < 0 else '-y'), ('+z' if z == 0 else '-z'))) and not (z == 0 and f == '-z')})
    if lod == 0:  # black seal seen around the leaves, and the hinge lugs on the posts
        k = kit.to('foam', (1, -1.2, 1.2), (2, 2.5, .1)); x = FP - .002
        for y0, y1_, z0, z1 in ((-1.135, 1.135, 2.42, 2.458), (-1.135, 1.135, .142, .18), (-1.135, -1.09, .18, 2.42), (1.09, 1.135, .18, 2.42)): kit.quad(b, [(x, y0, z0), (x, y1_, z0), (x, y1_, z1), (x, y0, z1)], (-1, 0, 0), k)
        for s in (1, -1):
            for z in (.36, 1.22, 2.08): ya, yb = sorted((s*1.180, s*1.212)); kit.bar(b, (-2.985, ya, z), (FP, yb, z + .13), 'crail', .002, '+x')
    leaf(le, lod, -1); leaf(ri, lod, 1)
    return {'Body': (b, (0, 0, 0)), 'Left': (le, (-2.955, -1.12, 0)), 'Right': (ri, (-2.955, 1.12, 0))}


kit.finish(build)
