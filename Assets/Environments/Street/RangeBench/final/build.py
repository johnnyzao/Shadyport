"""Shooting bench, 160 x 70 x 105 cm. Oiled wood top, ribbed mat, board shelf and one low divider at the viewer's right."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/"Shared/YardProps"))
from yard import Yard
kit = Yard(__file__, 'bbevel')


def build(lod):
    m = kit.mesh(); c = .005 if lod == 0 else 0; t = -.76
    kit.patch(m, (-.345, t - .006, .831), (.345, .80, .881), {'-x': ('bwood', (0, .7, 1, 1)), '+x': ('bwood', (0, 0, 1, .3)), '+y': ('bwood', (0, .3, .45, .6)), '+z': 'bwood', **({'-z': 'bwood'} if lod < 2 else {})}, c, 'worn')
    if lod < 2: kit.patch(m, (-.27, -.62, .881), (.23, .56, .889), {'-x': ('foam', (0, 0, 1, .1)), '+x': ('foam', (0, 0, 1, .1)), '-y': ('foam', (0, 0, 1, .1)), '+y': ('foam', (0, 0, 1, .1)), '+z': 'rubber'}, .002 if c else 0, '+z')
    else: kit.quad(m, [(-.27, -.62, .884), (.23, -.62, .884), (.23, .56, .884), (-.27, .56, .884)], (0, 0, 1), kit.to('rubber', (1, .56, -.62), (0, .23, -.27)))
    for x in (-.30, .30):
        for y in (-.73, .76): kit.bar(m, (x - .025, y - .025, 0), (x + .025, y + .025, .831), 'black', c*.6, '-z +z')
        if lod == 0: kit.bar(m, (x - .015, -.705, .791), (x + .015, .735, .831), 'lpaint', 0, '-y +y +z', (0, .5, 1, .58))
    if lod == 0:
        kit.regions['bevel'] = kit.regions['bbevel']
        for i in range(4):
            a = -.272 + i*.1375; sub = (0, i*.25, 1, i*.25 + .25)
            kit.bar(m, (a, -.752, .26), (a + .1315, .782, .29), 'bwood', .003, '', sub, 'worn')
    else: kit.bar(m, (-.272, -.752, .26), (.272, .782, .29), 'bwood', 0, '-y +y' if lod == 2 else '')
    # divider: folded frame, foam set back 8 mm on both sides
    ya, yb, z0, z1, f, d = -.80, t, .60, 1.05, .032, .008
    if lod == 2:
        kit.patch(m, (-.35, ya, z0), (.35, yb, z1), {'-y': 'foam', '+y': 'foam', '-x': ('lpaint', (.1, .1, .3, .9)), '+x': ('lpaint', (.1, .1, .3, .9)), '+z': ('lpaint', (.1, .1, .9, .2))})
        return {'Body': (m, (0, 0, 0))}
    kit.regions['bevel'] = kit.regions['lbevel']; b = .003 if c else 0; LP = kit.regions['lpaint']
    flat = lambda q: (LP[0] + 20 + (q[0] + .35)*180 + abs(q[1] + .78)*250, LP[1] + 60 + (1.05 - q[2])*300 + abs(q[1] + .78)*200)
    side = lambda q: (LP[0] + 20 + (q[1] + .80)*330 + abs(q[0])*2, LP[1] + 60 + (1.05 - q[2])*300)
    lid = lambda q: (LP[0] + 20 + (q[0] + .35)*180, LP[1] + 60 + (q[1] + .80)*300 + abs(q[2])*2)
    x0, x1 = -.35, .35
    for s, y in ((-1, ya), (1, yb)):
        o = [(x0 + b, z0 + b), (x1 - b, z0 + b), (x1 - b, z1 - b), (x0 + b, z1 - b)]; i = [(x0 + f, z0 + f), (x1 - f, z0 + f), (x1 - f, z1 - f), (x0 + f, z1 - f)]; yi = y - s*d
        for k in range(4):
            j = (k + 1) % 4; kit.quad(m, [(o[k][0], y, o[k][1]), (o[j][0], y, o[j][1]), (i[j][0], y, i[j][1]), (i[k][0], y, i[k][1])], (0, s, 0), flat)
            if lod == 0: n = [(0, 0, 1), (-1, 0, 0), (0, 0, -1), (1, 0, 0)][k]; kit.quad(m, [(i[k][0], y, i[k][1]), (i[j][0], y, i[j][1]), (i[j][0], yi, i[j][1]), (i[k][0], yi, i[k][1])], n, flat)
        yy = yi if lod == 0 else y
        kit.quad(m, [(p[0], yy, p[1]) for p in i], (0, s, 0), kit.to('foam', (0, x0, x1) if s < 0 else (0, x1, x0), (2, z1, z0)))
        if b:  # worn edge between the frame and its rim
            R = [((x0 + b, z0), (x1 - b, z0), (0, 0, -1)), ((x1, z0 + b), (x1, z1 - b), (1, 0, 0)), ((x1 - b, z1), (x0 + b, z1), (0, 0, 1)), ((x0, z1 - b), (x0, z0 + b), (-1, 0, 0))]
            X, Y, w_, h_ = kit.regions['bevel']
            for k, (p, q, n) in enumerate(R):
                j = (k + 1) % 4; m.poly([(o[k][0], y, o[k][1]), (o[j][0], y, o[j][1]), (q[0], y - s*b, q[1]), (p[0], y - s*b, p[1])], [(0, s, 0)]*2 + [n]*2, [(X, Y + 1), (X + w_*.8, Y + 1), (X + w_*.8, Y + h_ - 1), (X, Y + h_ - 1)])
    e = b
    kit.quad(m, [(x0, ya + e, z0 + e), (x0, yb - e, z0 + e), (x0, yb - e, z1 - e), (x0, ya + e, z1 - e)], (-1, 0, 0), side); kit.quad(m, [(x1, ya + e, z0 + e), (x1, yb - e, z0 + e), (x1, yb - e, z1 - e), (x1, ya + e, z1 - e)], (1, 0, 0), side)
    kit.quad(m, [(x0 + e, ya + e, z1), (x1 - e, ya + e, z1), (x1 - e, yb - e, z1), (x0 + e, yb - e, z1)], (0, 0, 1), lid); kit.quad(m, [(x0 + e, ya + e, z0), (x1 - e, ya + e, z0), (x1 - e, yb - e, z0), (x0 + e, yb - e, z0)], (0, 0, -1), lid)
    if b:
        X, Y, w_, h_ = kit.regions['bevel']
        for xx, sx in ((x0, 1), (x1, -1)):
            for zz, sz in ((z0, 1), (z1, -1)):
                m.poly([(xx + sx*e, ya + e, zz), (xx + sx*e, yb - e, zz), (xx, yb - e, zz + sz*e), (xx, ya + e, zz + sz*e)], [(0, 0, -sz)]*2 + [(-sx, 0, 0)]*2, [(X, Y + 1), (X + 20, Y + 1), (X + 20, Y + h_ - 1), (X, Y + h_ - 1)])
                for yy, sy in ((ya, 1), (yb, -1)): m.poly([(xx + sx*e, yy, zz + sz*e), (xx + sx*e, yy + sy*e, zz), (xx, yy + sy*e, zz + sz*e)], [(0, -sy, 0), (0, 0, -sz), (-sx, 0, 0)], [(X + 4, Y + 2), (X + 8, Y + 2), (X + 6, Y + 6)])
    return {'Body': (m, (0, 0, 0))}


kit.finish(build)
