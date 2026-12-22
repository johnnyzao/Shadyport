"""Precast concrete barrier, 200 x 60 x 100 cm. One extruded profile with two lift slots."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/"Shared/YardProps"))
from yard import Yard
from math import hypot
kit = Yard(__file__, 'cbevel')
P = [(.30, 0), (.30, .12), (.15, .36), (.10, 1.)]  # half depth, height
SLOTS, SZ = [(-.63, -.37), (.37, .63)], .09


def build(lod):
    m = kit.mesh(); c = .014 if lod == 0 else 0; L = 1. - c
    x, y, w, h = kit.regions['concrete']; ku, kv = w/2., h/1.245
    prof = P[:3] + ([(P[3][0] + .0011, 1 - c), (P[3][0] - c, 1.)] if c else P[3:])
    # v of the sheet unrolls the profile down from the middle of the top
    acc, v = 0, {}
    pts = [(0, 1.)] + prof[::-1]
    for a, b in zip(pts, pts[1:]): v[a] = v.get(a, acc) + .10 if a == (0, 1.) else acc; acc = v[a] + hypot(a[0] - b[0], a[1] - b[1])
    v[pts[-1]] = acc; scale = 1.245/acc
    for s in (1, -1):  # both long faces, turned half a circle, so the chips fall like the image
        def q(ya, yb, a, b, va=None, vb=None, n=None):
            va, vb = v[a] if va is None else va, v[b] if vb is None else vb
            d = (b[0] - a[0], b[1] - a[1]); k = hypot(*d); nn = (d[1]/k, -d[0]/k) if d[1]*0 == 0 else 0
            if nn[0] < 0 or (abs(nn[0]) < 1e-9 and nn[1] < 0): nn = (-nn[0], -nn[1])
            uv = lambda yy, vv: (x + (yy + 1)*ku, y + vv*scale*kv)
            # front is -X and the viewer's right is -Y: u grows to the right on both sides
            p = [(-s*a[0], -s*ya, a[1]), (-s*a[0], -s*yb, a[1]), (-s*b[0], -s*yb, b[1]), (-s*b[0], -s*ya, b[1])]
            m.poly(p, [(-s*nn[0], 0, nn[1])]*4, [uv(ya, va), uv(yb, va), uv(yb, vb), uv(ya, vb)])
        for a, b in zip(prof[1:], prof[2:]): q(-L, L, a, b)
        foot = lambda z: v[P[0]] - (v[P[0]] - v[P[1]])*z/.12
        if lod < 2:
            q(-L, L, (.30, SZ), P[1], foot(SZ))
            for ya, yb in ((-L, -.63), (-.37, .37), (.63, L)): q(ya, yb, P[0], (.30, SZ), None, foot(SZ))
        else: q(-L, L, P[0], P[1])
    top = prof[-1][0]
    for s in (1, -1): kit.quad(m, [(0, -L, 1), (0, L, 1), (-s*top, L, 1), (-s*top, -L, 1)], (0, 0, 1), lambda q, s=s: (x + (1 - s*q[1])*ku, y + (.10 - abs(q[0]))*kv + 2))
    if lod < 2:
        for ya, yb in SLOTS:
            kit.quad(m, [(-.3, ya, SZ), (.3, ya, SZ), (.3, yb, SZ), (-.3, yb, SZ)], (0, 0, -1), kit.to('foam', (0, -.3, .3), (1, ya, yb)))
            for yy, n in ((ya, 1), (yb, -1)): kit.quad(m, [(-.3, yy, 0), (.3, yy, 0), (.3, yy, SZ), (-.3, yy, SZ)], (0, n, 0), kit.to('cend', (0, -.3, .3), (2, SZ, 0), (0, .88, 1, .98)))
    # ends, with a thin chamfer around them
    k = c*.8
    ins = [(.30 - k, 0), (.30 - k, .12 - k*.4), (.15 - k, .36 - k*.4)] + ([(P[3][0] - k, 1 - c), (P[3][0] - c - k*.5, 1. - k)] if c else P[3:])
    for s in (1, -1):
        loop = [(-a, z) for a, z in ins] + [(a, z) for a, z in ins[::-1]]
        f = kit.to('cend', (0, s*.30, -s*.30), (2, 1, 0)); half = len(ins)
        for i in range(half - 1):  # bands between the two sides: every piece convex
            r = [loop[i], loop[i + 1], loop[-2 - i], loop[-1 - i]]; kit.quad(m, [(a, s*1., z) for a, z in r], (0, s, 0), f)
        if c:
            out = [(-a, z) for a, z in prof] + [(a, z) for a, z in prof[::-1]]
            def near(i, t):  # the chamfer continues the long face, so a chipped corner reads through it
                a = out[i]; side = 1 if a[0] < 0 else -1; key = min(v, key=lambda k: abs(k[0] - abs(a[0])) + abs(k[1] - a[1])); right = -s*side > 0
                return (x + w - 6 + 7*t if right else x + 6 - 7*t, y + v[key]*scale*kv)
            for i in range(len(loop) - 1):
                a, b, d, e = out[i], out[i + 1], loop[i + 1], loop[i]; o = (b[0] - a[0], b[1] - a[1]); g = hypot(*o); n = (-o[1]/g, 0, o[0]/g); flat = i == len(prof) - 1
                m.poly([(a[0], s*L, a[1]), (b[0], s*L, b[1]), (d[0], s*1., d[1]), (e[0], s*1., e[1])], [n, n, (0, s, 0), (0, s, 0)], [near(i, 0), near(i + 1, 0), near(i + 1, 1), near(i, 1)] if not flat else [(x + w - 6, y + 4), (x + w - 6, y + 34), (x + w + 1, y + 34), (x + w + 1, y + 4)])
    return {'Body': (m, (0, 0, 0))}


kit.finish(build)
