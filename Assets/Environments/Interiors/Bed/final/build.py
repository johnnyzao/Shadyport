"""Single bed: wooden frame and slatted headboard, mattress, tucked blanket and pillow. See CONTROL.md."""
import math
import os
import sys
sys.path.append(os.path.dirname(os.path.abspath(__file__)) + '/../../../Shared/HouseKit')
from house_kit import House
kit = House(__file__)
W, D, H = (v/100 for v in kit.spec['size_cm'])
kit.bands = ((2, 200),)
X0, X1, HB = -D/2, D/2, .090                            # foot, head, thickness of the headboard
Z, RAIL, TOPZ = .204, .096, .430
wood = dict(ppm=700)


def pillow(m, lod, cx, cz, lx, ly, h):
    """Soft pillow: a swollen grid with pinched corners over a shallow underside."""
    nx, ny = ((4, 6), (2, 4), (2, 2))[lod]
    x, y, w, hh = kit.regions['linen']

    def at(i, j):
        u, v = 2*i/nx - 1, 2*j/ny - 1
        r = (1 - abs(u)**2.6)*(1 - abs(v)**3.2)
        pinch = 1 - .06*(1 - abs(v)**2)*abs(u)**4, 1 - .05*(1 - abs(u)**2)*abs(v)**4
        return (cx + u*lx/2*pinch[0], cy + v*ly/2*pinch[1], cz + h*.24 + h*.76*max(r, 0)**.5)
    cy = 0

    def nor(i, j):
        u, v = 2*i/nx - 1, 2*j/ny - 1
        n = (math.copysign(abs(u)**3, u)*1.1, math.copysign(abs(v)**4, v)*1.1, 1.)
        k = math.sqrt(sum(q*q for q in n))
        return tuple(q/k for q in n)
    uv = lambda i, j: (x + j/ny*w, y + hh - i/nx*hh)
    for i in range(nx):
        for j in range(ny):
            c = ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1))
            for t in ((0, 1, 2), (0, 2, 3)) if (i < nx/2) == (j < ny/2) else ((0, 1, 3), (1, 2, 3)):
                m.poly([at(*c[k]) for k in t], [nor(*c[k]) for k in t], [uv(*c[k]) for k in t])
    ring = [(i, 0) for i in range(nx)] + [(nx, j) for j in range(ny)] + [(i, ny) for i in range(nx, 0, -1)] + [(0, j) for j in range(ny, 0, -1)]
    for a, b in zip(ring, ring[1:] + ring[:1]):
        p, q = at(*a), at(*b)
        low = [(cx + (s[0] - cx)*.86, s[1]*.90, cz) for s in (p, q)]
        n = [((s[0] - cx)/lx*2, s[1]/ly*2, -.5) for s in (p, q)]
        n = [tuple(e/math.sqrt(sum(f*f for f in v)) for e in v) for v in n]
        ua, ub = uv(*a), uv(*b)
        toward = lambda t: (t[0] + (x + w/2 - t[0])*.12, t[1] + (y + hh/2 - t[1])*.12)
        m.poly([p, q, low[1], low[0]], [n[0], n[1], n[1], n[0]], [ua, ub, toward(ub), toward(ua)])


def build(lod):
    m = kit.mesh()
    c, r = (.003 if lod == 0 else 0), (.022 if lod < 2 else 0)
    beam = lambda flip=(1, 1): ('beam', dict(turn=False, **wood))
    # frame, open under the mattress
    faces = {'-x': beam(), '-y': beam(), '+y': beam(), }
    if lod < 2: faces.update({'-z': 'dark', '+z': 'edge'})
    kit.panel(m, (X0, -W/2, Z), (X1 - HB, W/2, Z + RAIL), c, faces, 'worn')
    # headboard: two posts, cap and lower rail around painted slats set back on both sides
    h0, h1, p, cap, deep = X1 - HB, X1, .035, .040, .012
    for s in (1, -1):
        a, b = sorted((s*W/2, s*(W/2 - p)))
        side = {('+y' if s > 0 else '-y'): ('slats', dict(ppm=0)), ('-y' if s > 0 else '+y'): 'edge', '-x': 'edge', '+x': 'edge'}
        side[next(iter(side))] = kit.fitted('beam', 2, 0, (Z, h0), (H, h1), **wood)
        if lod == 2: del side['-y' if s > 0 else '+y']
        kit.panel(m, (h0, a, Z), (h1, b, H - cap), c, side, 'worn')
    kit.panel(m, (h0, -W/2, H - cap), (h1, W/2, H), c, {'+z': kit.fitted('beam', 1, 0, (-W/2, h0), (W/2, h1), **wood), '-x': 'edge', '+x': 'edge', '-y': 'edge', '+y': 'edge'}, 'worn')
    kit.panel(m, (h1 - deep - .002, -W/2 + p, Z), (h1, W/2 - p, Z + .060), c, {'+x': beam(), '+z': 'edge'} if lod < 2 else {'+x': beam()}, 'worn')
    y = W/2 - p
    kit.slats(m, 2, h0 + deep, -y, y, Z + RAIL, H - cap, 12, False)
    kit.turned(m, lambda t: kit.slats(t, 2, -(h1 - deep), -y, y, Z + .060, H - cap, 12, False), lambda q: (-q.x, -q.y, q.z), lambda q: (-q.x, -q.y, q.z))
    for x in (X0 + .034, X1 - .034):
        for s in (1, -1): kit.leg(m, lod, x, s*(W/2 - .034), Z, .060, 'plinth')
    # mattress, blanket over the lower two thirds and its folded band
    z0, my, fold = Z + RAIL, W/2 - .012, .40
    linen = lambda *k: ('linen', dict(ppm=480, turn='t' in k))
    kit.cushion(m, (fold - .10, -my, z0), (h0 - .001, my, TOPZ - .008), r, {'+z': linen(), '-y': linen(), '+y': linen()})
    k = 390
    x, y, w, h = kit.regions['blue']
    top = lambda q: (x + w/2 + q[1]*k, y + h - 3 - (q[0] - X0)*k*.87)
    sides = lambda s: (lambda q: (x + 3 + (q[0] - X0)*k*.87, y + (3 + (z0 + .16 - q[2])*k if s > 0 else h - 3 - (z0 + .16 - q[2])*k)))
    foot = lambda q: (x + w/2 + q[1]*k, y + h - 70 + (TOPZ - q[2])*k)
    kit.cushion(m, (X0 + .010, -my - .003, z0), (fold, my + .003, TOPZ), r*1.25, {'+z': top, '-x': foot, '-y': sides(1), '+y': sides(-1)}, puff=.006 if lod == 0 else 0, soft=lod == 0)
    band = lambda q: (x + w/2 + q[1]*k, y + 20 + (fold + .012 - q[0])*k)
    drop = lambda q: (x + 20 + (q[0] - fold + .2)*k, y + 200 + (TOPZ - q[2])*k)
    lip = lambda q: (x + w/2 + q[1]*k, y + 130 + (TOPZ + .014 - q[2])*k)
    kit.cushion(m, (fold - .17, -my - .009, z0), (fold + .012, my + .009, TOPZ + .009), .009 if lod == 0 else 0, {'+z': band, '-y': drop, '+y': drop, **({'-x': lip, '+x': lip} if lod < 2 else {})})
    pillow(m, lod, .655, TOPZ - .012, .42, .74, .125)
    return {'Body': (m, (0, 0, 0))}


kit.finish(build)
