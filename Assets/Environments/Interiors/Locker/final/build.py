"""Tall steel locker, 45 x 52 x 188 cm. Folded sheet body, one door, one shelf and a rail."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/"Shared/YardProps"))
from yard import Yard
kit = Yard(__file__, 'lbevel')
W, H, X0, X1 = .225, 1.88, -.235, .26        # sheet body; the handle reaches -0.26
OY, Z0, Z1 = .1975, .040, 1.860              # opening
D0, D1, DY, DZ0, DZ1 = -.231, -.211, .192, .0455, 1.8545  # door


def build(lod):
    b, d = kit.mesh(), kit.mesh(); c = .004 if lod == 0 else 0
    lp = lambda f, sub=(0, 0, 1, 1): kit.to('lpaint', *{'y-': ((0, X0, X1), (2, H, 0)), 'y+': ((0, X1, X0), (2, H, 0)), 'x+': ((1, -W, W), (2, H, 0)), 'z+': ((1, W, -W), (0, X1, X0)), 'x-': ((1, W, -W), (2, H, 0))}[f], sub)
    top = (.05, .25, .95, .50)
    # sides, back and top; the front is a ring around the opening
    kit.quad(b, [(X0 + c, -W, 0), (X1, -W, 0), (X1, -W, H - c), (X0 + c, -W, H - c)], (0, -1, 0), lp('y-')); kit.quad(b, [(X0 + c, W, 0), (X1, W, 0), (X1, W, H - c), (X0 + c, W, H - c)], (0, 1, 0), lp('y+'))
    kit.quad(b, [(X1, -W, 0), (X1, W, 0), (X1, W, H), (X1, -W, H)], (1, 0, 0), lp('x+')); kit.quad(b, [(X0 + c, -W + c, H), (X1, -W + c, H), (X1, W - c, H), (X0 + c, W - c, H)], (0, 0, 1), lp('z+', top))
    o = [(-W + c, 0), (W - c, 0), (W - c, H - c), (-W + c, H - c)]; i = [(-OY, Z0), (OY, Z0), (OY, Z1), (-OY, Z1)]; fr = lp('x-')
    for k in range(4): j = (k + 1) % 4; kit.quad(b, [(X0, *o[k]), (X0, *o[j]), (X0, *i[j]), (X0, *i[k])], (-1, 0, 0), fr)
    if c:
        X, Y, w, h = kit.regions['bevel']
        def worn(p, q, n, k, length): u = min(1, length/.8)*w; b.poly([p[0], p[1], q[1], q[0]], [n]*2 + [k]*2, [(X, Y + 1), (X + u, Y + 1), (X + u, Y + h - 1), (X, Y + h - 1)])
        for s in (1, -1):
            worn([(X0, s*(W - c), 0), (X0, s*(W - c), H - c)], [(X0 + c, s*W, 0), (X0 + c, s*W, H - c)], (-1, 0, 0), (0, s, 0), .8)
            worn([(X0 + c, s*W, H - c), (X1, s*W, H - c)], [(X0 + c, s*(W - c), H), (X1, s*(W - c), H)], (0, s, 0), (0, 0, 1), .5)
            b.poly([(X0, s*(W - c), H - c), (X0 + c, s*W, H - c), (X0 + c, s*(W - c), H)], [(-1, 0, 0), (0, s, 0), (0, 0, 1)], [(X + 4, Y + 2), (X + 8, Y + 2), (X + 6, Y + 6)])
        worn([(X0, -W + c, H - c), (X0, W - c, H - c)], [(X0 + c, -W + c, H), (X0 + c, W - c, H)], (-1, 0, 0), (0, 0, 1), .45)
    if lod < 2:  # inside
        iy, ix = W - .006, X1 - .006; f = lambda ua, a0, a1, va, v0, v1: kit.to('linner', (ua, a0, a1), (va, v0, v1)); xi = X0 + .001
        for s in (1, -1): kit.quad(b, [(xi, s*iy, Z0), (ix, s*iy, Z0), (ix, s*iy, Z1), (xi, s*iy, Z1)], (0, -s, 0), f(0, xi, ix, 2, Z1, Z0))
        kit.quad(b, [(ix, -iy, Z0), (ix, iy, Z0), (ix, iy, Z1), (ix, -iy, Z1)], (-1, 0, 0), f(1, iy, -iy, 2, Z1, Z0))
        kit.quad(b, [(xi, -iy, Z0), (ix, -iy, Z0), (ix, iy, Z0), (xi, iy, Z0)], (0, 0, 1), f(1, iy, -iy, 0, ix, xi)); kit.quad(b, [(xi, -iy, Z1), (ix, -iy, Z1), (ix, iy, Z1), (xi, iy, Z1)], (0, 0, -1), f(1, iy, -iy, 0, xi, ix))
        if lod == 0:
            z = 1.555; kit.box(b, (-.195, -iy, z - .022), (ix, iy, z), 0, {'-x': kit.to('lbevel', (1, iy, -iy), (2, z, z - .022)), '+z': f(1, iy, -iy, 0, ix, -.195), '-z': f(1, iy, -iy, 0, -.195, ix)})
            kit.bar(b, (.005, -iy, 1.455), (.031, iy, 1.481), 'black', .007, '-y +y')
    else: kit.quad(b, [(X0 + .006, -OY, Z0), (X0 + .006, OY, Z0), (X0 + .006, OY, Z1), (X0 + .006, -OY, Z1)], (-1, 0, 0), kit.to('foam', (1, OY, -OY), (2, Z1, Z0)))
    # door: the hinge side is slanted so the leaf clears the folded lip when it turns
    e = .003 if c else 0; sl = .022; fd = kit.to('ldoor', (1, DY, -DY), (2, DZ1, DZ0)); bk = kit.to('linner', (1, -DY, DY), (2, DZ1, DZ0)); sd = kit.to('lpaint', (2, DZ1, DZ0), (0, D0, D1), (.1, .40, .9, .44)); td = kit.to('lpaint', (1, DY, -DY), (0, D0, D1), (.1, .40, .9, .44))
    kit.quad(d, [(D0, -DY + e, DZ0 + e), (D0, DY - e, DZ0 + e), (D0, DY - e, DZ1 - e), (D0, -DY + e, DZ1 - e)], (-1, 0, 0), fd)
    kit.quad(d, [(D1, -DY + sl, DZ0), (D1, DY, DZ0), (D1, DY, DZ1), (D1, -DY + sl, DZ1)], (1, 0, 0), bk)
    kit.quad(d, [(D0 + e, DY, DZ0 + e), (D1, DY, DZ0 + e), (D1, DY, DZ1 - e), (D0 + e, DY, DZ1 - e)], (0, 1, 0), sd)
    if lod < 2:
        g = (.02**2 + sl**2)**.5; kit.quad(d, [(D0 + e, -DY + e*.6, DZ0 + e), (D1, -DY + sl, DZ0 + e), (D1, -DY + sl, DZ1 - e), (D0 + e, -DY + e*.6, DZ1 - e)], (sl/g, -.02/g, 0), sd)
        for z, n, q in ((DZ0, -1, DZ0 + e), (DZ1, 1, DZ1 - e)): kit.quad(d, [(D0 + e, -DY + e, z), (D0 + e, DY - e, z), (D1, DY, z), (D1, -DY + sl, z)], (0, 0, n), td)
    if c:
        def rim(p, n): X, Y, w, h = kit.regions['bevel']; d.poly(p, [(-1, 0, 0)]*2 + [n]*2, [(X, Y + 1), (X + w*.95, Y + 1), (X + w*.95, Y + h - 1), (X, Y + h - 1)])
        rim([(D0, DY - e, DZ0 + e), (D0, DY - e, DZ1 - e), (D0 + e, DY, DZ1 - e), (D0 + e, DY, DZ0 + e)], (0, 1, 0)); rim([(D0, -DY + e, DZ0 + e), (D0, -DY + e, DZ1 - e), (D0 + e, -DY + e*.6, DZ1 - e), (D0 + e, -DY + e*.6, DZ0 + e)], (0, -1, 0))
        for z, zi, n in ((DZ0, DZ0 + e, -1), (DZ1, DZ1 - e, 1)): rim([(D0, -DY + e, zi), (D0, DY - e, zi), (D0 + e, DY - e, z), (D0 + e, -DY + e, z)], (0, 0, n))
    hy, z0, z1 = .150, .810, 1.080
    if lod: kit.bar(d, (-.26, hy - .014, z0), (-.249, hy + .014, z1), 'black', 0, '+x' if lod == 2 else '')
    else:  # bar with a riveted plate at each end
        for a, e_, r, k in ((z0, z0 + .028, 'plate', '+z'), (z0 + .028, z1 - .028, 'black', '-z +z'), (z1 - .028, z1, 'plate', '-z')): kit.bar(d, (-.26, hy - .014, a), (-.249, hy + .014, e_), r, .002, k)
    if lod == 0:
        for a in (z0, z1 - .028): kit.bar(d, (-.249, hy - .012, a), (D0, hy + .012, a + .028), 'black', 0, '-x +x')
    return {'Body': (b, (0, 0, 0)), 'Door': (d, (-.231, -.192, .94))}


kit.finish(build)
