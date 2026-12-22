"""Shared parts of the house furniture: case, slatted fronts, handles, trays. Sits on prop_kit and borrows a sheet with the
regions of HouseFurniture. Blender axes in metres: front -X, viewer's right -Y, floor at z 0.
"""
import math
import os
import sys
ROOT = os.path.abspath(__file__ + '/../../../../..')
sys.path.append(ROOT + '/.agents/skills/shadyport-decor/scripts')
from prop_kit import Kit, normal  # noqa: E402

GRAIN = 775           # pixels per metre across the grain, the scale of the chest of drawers
BANDS = ((10, 204), (228, 422), (446, 640))   # clean rows of the slats region, between the drawer gaps


class House(Kit):
    bands = BANDS         # another sheet with one clean row sets its own

    def region(self, name): return self.regions[name]

    def fitted(self, region, a, b, lo, hi, turn=False, flip=(1, 1), shift=0., ppm=GRAIN):
        """Projection of the rectangle lo..hi on axes a, b. Keeps ppm while it fits and stretches when the piece is larger.
        turn: the region runs along b. shift 0..1 slides over the spare width of the region."""
        x, y, w, h = self.regions[region]
        if turn: a, b, lo, hi = b, a, lo[::-1], hi[::-1]
        ku, kv = (min(ppm, s/(p - q)) for s, p, q in ((w, hi[0], lo[0]), (h, hi[1], lo[1])))
        ou = (w - ku*(hi[0] - lo[0]))*shift
        ov = (h - kv*(hi[1] - lo[1]))*shift

        def uv(q):
            u = min(max((q[a] - lo[0]) if flip[0] > 0 else (hi[0] - q[a]), 0), hi[0] - lo[0])
            v = min(max((hi[1] - q[b]) if flip[1] > 0 else (q[b] - lo[1]), 0), hi[1] - lo[1])
            return x + ou + u*ku, y + ov + v*kv
        return uv

    def side(self, region, face, lo, hi, turn=False, **k):
        """fitted() for one face of the box lo..hi. The region stands upright unless turn."""
        a, b = {'x': (1, 2), 'y': (0, 2), 'z': (0, 1)}[face[1]]
        return self.fitted(region, a, b, (lo[a], lo[b]), (hi[a], hi[b]), turn, **k)

    def strip(self, region, along, across, lo, hi, flip=(1, 1), at=0., ppm=750):
        """Long strips (rail, post, edge, plyedge, dark): u along the piece, v over its full thickness."""
        x, y, w, h = self.regions[region]
        n = hi[along] - lo[along]
        k = min(ppm, w/n)
        o = (w - k*n)*at

        def uv(q):
            u = (q[along] - lo[along]) if flip[0] > 0 else (hi[along] - q[along])
            v = (hi[across] - q[across]) if flip[1] > 0 else (q[across] - lo[across])
            return x + o + min(max(u*k, 0), k*n), y + min(max(v/(hi[across] - lo[across]), 0), 1)*h
        return uv

    def quad(self, m, p, n, uv): m.poly(p, [n]*4, [uv(q) for q in p])

    def panel(self, m, lo, hi, bevel, faces, edge=None):
        """box() where each face is 'region', ('region', options) or a projection, laid out from the box itself."""
        uv = {}
        for f, r in faces.items():
            if callable(r): uv[f] = r; continue
            r, k = r if isinstance(r, tuple) else (r, {})
            if r in ('rail', 'post', 'edge', 'plyedge', 'dark', 'plinth', 'runner', 'metal') and 'fit' not in k:
                a, b = [i for i in range(3) if i != 'xyz'.index(f[1])]
                if hi[a] - lo[a] < hi[b] - lo[b]: a, b = b, a
                uv[f] = self.strip(r, a, b, lo, hi, **k)
            else: uv[f] = self.side(r, f, lo, hi, **{i: j for i, j in k.items() if i != 'fit'})
        self.box(m, lo, hi, bevel, uv, edge)

    # ------------------------------------------------------------------ case
    def case(self, m, lod, W, F, B, PL, H, T, rail=.030, inside='ply', bottom=False, back=True, inner_back=True, seed=0., top_front='edge', low_front='rail', back_edges=False, reveal=0.):
        """Two full-height sides, top and bottom between them, back and plinth. Returns inner half width, floor and ceiling."""
        c, ov = (.003, .003) if lod == 0 else (0, 0)
        IN, Z0, ZT = W/2 - T, PL + rail, H - T
        flat = tall = (inside, dict(turn=inside != 'board', ppm=880))      # grain along the shelf, or upright on the sides
        if reveal and lod < 2:        # dark edge in front of the door line, so the gaps do not shine; the lining starts behind it
            x, i, e = F + reveal, B - .012, .0004
            for p, n, a, b in ([[(x, -IN + e, Z0), (i, -IN + e, Z0), (i, -IN + e, ZT), (x, -IN + e, ZT)], (0, 1, 0), (0, 2), ((x, Z0), (i, ZT))],
                               [[(x, IN - e, Z0), (i, IN - e, Z0), (i, IN - e, ZT), (x, IN - e, ZT)], (0, -1, 0), (0, 2), ((x, Z0), (i, ZT))],
                               [[(x, -IN, Z0 + e), (i, -IN, Z0 + e), (i, IN, Z0 + e), (x, IN, Z0 + e)], (0, 0, 1), (0, 1), ((x, -IN), (i, IN))],
                               [[(x, -IN, ZT - e), (i, -IN, ZT - e), (i, IN, ZT - e), (x, IN, ZT - e)], (0, 0, -1), (0, 1), ((x, -IN), (i, IN))]):
                self.quad(m, p, n, self.fitted(inside, *a, *b, inside != 'board', ppm=880))
        if reveal: flat = tall = 'dark'      # at every level, or the plywood shines through the gaps
        for s in (1, -1):
            lo, hi = ((F, IN, PL), (B, W/2, H)) if s > 0 else ((F, -W/2, PL), (B, -IN, H))
            out, inn = ('+y', '-y') if s > 0 else ('-y', '+y')
            faces = {out: ('board', dict(flip=(s, 1), shift=seed)), inn: tall, '+z': 'edge',
                     '-x': ('post' if s < 0 and H < 1 else 'edge', dict(flip=(-1, -s), at=1.))}
            if bottom: faces['-z'] = 'edge'
            if lod == 2: del faces['+z']
            if back_edges: faces['+x'] = 'edge'
            self.panel(m, lo, hi, c, faces, 'worn')
        top = {'+z': 'board', '-x': (top_front, dict(flip=(-1, 1))), '-z': flat}
        if back_edges: top['+x'] = 'edge'
        if lod == 2:                 # one top over the whole width
            del top['+z']
            p = [(F, -W/2, H), (B, -W/2, H), (B, W/2, H), (F, W/2, H)]
            self.quad(m, p, (0, 0, 1), self.fitted('board', 0, 1, (F, -W/2), (B, W/2)))
        self.panel(m, (F, -IN - ov, ZT), (B, IN + ov, H), c*.67, top, 'worn')
        low = {'-x': (low_front, dict(flip=(-1, 1), at=1.)), '+z': flat}
        if bottom: low['-z'] = 'board'
        self.panel(m, (F, -IN - ov, PL), (B, IN + ov, Z0), c, low, 'worn')
        if inside and inner_back:
            i = B - .012
            p = [(i, -IN, Z0), (i, IN, Z0), (i, IN, ZT), (i, -IN, ZT)]
            self.quad(m, p, (-1, 0, 0), self.fitted(inside, 1, 2, (-IN, Z0), (IN, ZT), inside != 'board' and ZT - Z0 > 2*IN, ppm=880))
        if back:
            x, w, t = (B - .006, IN, ZT) if back_edges else (B, W/2, H)
            p = [(x, -w, PL), (x, w, PL), (x, w, t), (x, -w, t)]
            self.quad(m, p, (1, 0, 0), self.fitted('board' if back_edges or not inner_back else 'back', 1, 2, (-w, PL), (w, t), H > W and inner_back, ppm=465))
        if PL:
            e = (.002 if lod == 0 else 0)
            self.panel(m, (F + .04, -W/2 + .035, 0), (B - .004, W/2 - .035, PL), e, {k: 'plinth' for k in ('-x', '-y', '+y', '+x')[:4 if lod < 2 else 3]})
        return IN, Z0, ZT

    # ------------------------------------------------------------------ slatted front
    def slats(self, m, lod, x, y0, y1, z0, z1, n, tall, seed=0, windows=5, groove=.0030, deep=.0035):
        """Flat slats with shallow V grooves on the plane x, seen from -X. Level 1 keeps the lines flat, level 2 takes the painted slats."""
        X, Y, w, h = self.regions['slats']
        sw, d = w/12, (y1 - y0)/n
        N = (-1, 0, 0)

        def rows(i, z):
            a, b = self.bands[(i*2 + seed) % len(self.bands)]
            return Y + a + (z1 - z)/(z1 - z0)*(b - a)
        if lod == 2:
            p = [(x, y0, z0), (x, y1, z0), (x, y1, z1), (x, y0, z1)]
            a, b = self.bands[seed % len(self.bands)]
            m.poly(p, [N]*4, [(X + (y1 - q[1])/d*sw*min(1, 12/n), Y + a + (z1 - q[2])/(z1 - z0)*(b - a)) for q in p])
            return
        g, e = groove, .006
        for i in range(n):
            hi, lo = y1 - i*d, y1 - (i + 1)*d     # viewer's left to right
            a, b = hi - (g if i else 0), lo + (g if i < n - 1 else 0)
            p = [(x, b, z0), (x, a, z0), (x, a, z1), (x, b, z1)]
            if tall:
                bx, by, bw, bh = self.regions['board']
                px = min(d*GRAIN, bw/windows)
                k = (i*3 + seed) % 5
                ox, flip = bx + k*(bw - px)/4, (i + seed) % 2
                f = lambda q: (ox + ((hi - q[1])/d if flip else (q[1] - lo)/d)*px, by + bh*((z1 - q[2])/(z1 - z0)))
            else:
                k = (i*5 + seed*3) % 12
                f = lambda q: (X + (k + .10 + .80*(hi - q[1])/d)*sw, rows(i, q[2]))
            m.poly(p, [N]*4, [f(q) for q in p])
            if i == n - 1: continue
            c = lo                              # groove to the next slat, coloured by a painted groove
            gx = X + (1 + (i*5 + seed) % 11)*sw
            t = lambda q: (gx + (c - q[1])/g*1.9, rows(i, q[2]))
            if lod == 0:
                bot, top = (x + deep, c, z0 + e), (x + deep, c, z1 - e)
                for s in (1, -1):
                    A, C = (x, c + s*g, z0), (x, c + s*g, z1)
                    nn = (-.8, -s*.6, 0)
                    m.poly([A, bot, top, C], [nn]*4, [t(q) for q in (A, bot, top, C)])
                for z, q, s in ((z0, bot, 1), (z1, top, -1)):
                    tri = [(x, c + g, z), (x, c - g, z), q]
                    m.poly(tri, [(-.8, 0, s*.6)]*3, [(gx + (c - v[1])/g*1.9, rows(i, v[2]) + (0 if v is not q else -s*2)) for v in tri])
            else:
                p = [(x, c - g, z0), (x, c + g, z0), (x, c + g, z1), (x, c - g, z1)]
                m.poly(p, [N]*4, [t(q) for q in p])

    def front(self, m, lod, x, y0, y1, z0, z1, t, n, tall, seed=0, inner='ply', bevel=.0025):
        """Slatted door or drawer front with real thickness."""
        c = bevel if lod == 0 else 0
        lo, hi = (x, y0, z0), (x + t, y1, z1)
        k = len(m.faces)
        faces = {'-x': 'board', '-y': 'edge', '+y': 'edge', '+z': 'edge', '-z': 'edge'}
        self.panel(m, lo, hi, c, faces, 'worn')
        del m.faces[k]                                  # the slats take the place of the flat face
        self.slats(m, lod, x, y0 + c, y1 - c, z0 + c, z1 - c, n, tall, seed)
        p = [(x + t, y0, z0), (x + t, y1, z0), (x + t, y1, z1), (x + t, y0, z1)]
        self.quad(m, p, (1, 0, 0), self.fitted(inner, 1, 2, (y0, z0), (y1, z1), z1 - z0 > y1 - y0, ppm=880))

    # ------------------------------------------------------------------ metal
    def handle(self, m, lod, y, z, length, width, hx, x, upright):
        """Blackened bar on two stand-offs, bare steel on the edges, from the plane hx to the front at x."""
        a, b, L, r, th = (2, 1, length/2, width/2, .010)
        if not upright: a, b = 1, 2
        mid = [0, y, z]

        def corner(px, al, ac):
            q = [px, 0, 0]
            q[a], q[b] = mid[a] + al, mid[b] + ac
            return tuple(q)
        lo, hi = corner(hx, -L, -r), corner(hx + th, L, r)
        X, Y, w, h = self.regions['handle']
        f = (lambda q: (X + (hi[a] - q[a])/length*w, Y + (hi[b] - q[b])/width*h))
        faces = {'-x': f, '-y': 'metal', '+y': 'metal', '+z': 'metal', '-z': 'metal'}
        if lod == 2: faces = {'-x': f, '-y': 'metal', '+z': 'metal'}
        self.panel(m, lo, hi, .0012 if lod == 0 else 0, faces)
        if lod < 2:
            p = [corner(hx + th, -L, -r), corner(hx + th, L, -r), corner(hx + th, L, r), corner(hx + th, -L, r)]
            self.quad(m, p, (1, 0, 0), self.strip('metal', a, b, lo, hi))
        if lod == 0:
            for s in (1, -1):
                p, q = sorted((s*(L - .004), s*(L - .024)))
                self.panel(m, corner(hx + th - .001, p, -r + .003), corner(x + .001, q, r - .003), 0, {k: 'metal' for k in ('-y', '+y', '-z', '+z')})

    def tube(self, m, y0, y1, x, z, r, n):
        """Smooth round bar along Y."""
        X, Y, w, h = self.regions['metal']
        for i in range(n):
            a, b = (2*math.pi*(i + k)/n for k in (0, 1))
            p = [(x + r*math.cos(t), y, z + r*math.sin(t)) for y, t in ((y0, a), (y1, a), (y1, b), (y0, b))]
            N = [(math.cos(t), 0, math.sin(t)) for t in (a, a, b, b)]
            m.poly(p, N, [(X + 12 + (q[1] - y0)/(y1 - y0)*170, Y + 9 + (i + k)*18/n) for q, k in zip(p, (0, 0, 1, 1))])

    def tray(self, m, lod, x0, x1, hw, z0, z1, travel):
        """Open plywood drawer box behind the front, with steel runners. hw: outer half width."""
        t, zb = .012, z0 + .008
        ed = lambda q: (self.regions['plyedge'][0] + 4 + abs(q[0] - x0)*900, self.regions['plyedge'][1] + 1 + min(abs(abs(q[1]) - hw)/t, 1)*10)
        for s in (1, -1):
            a, b = sorted((s*hw, s*(hw - t)))
            out, inn = ('+y', '-y') if s > 0 else ('-y', '+y')
            if lod == 2:
                p = [(x0, s*hw, z0), (x1, s*hw, z0), (x1, s*hw, z1), (x0, s*hw, z1)]
                for k in (1, -1): self.quad(m, p, (0, k, 0), self.fitted('ply', 0, 2, (x0, z0), (x1, z1), ppm=880))
                continue
            self.panel(m, (x0, a, z0), (x1, b, z1), 0, {out: ('ply', dict(ppm=880)), inn: ('ply', dict(ppm=880)), '+z': ed})
        y = hw - t if lod < 2 else hw
        self.panel(m, (x1 - t, -y, z0), (x1, y, z1), 0, {'-x': ('ply', dict(ppm=880)), '+z': 'plyedge'})
        p = [(x0, -y, zb), (x1 - t, -y, zb), (x1 - t, y, zb), (x0, y, zb)]
        self.quad(m, p, (0, 0, 1), self.fitted('ply', 1, 0, (-y, x0), (y, x1), ppm=880))

    def runner(self, m, x0, x1, y, side, z, h=.026, th=.004):
        """Steel runner on the side plane y, standing out towards side."""
        a, b = sorted((y, y + side*th))
        self.panel(m, (x0, a, z - h/2), (x1, b, z + h/2), 0, {'+y' if side > 0 else '-y': 'runner', '+z': 'metal', '-z': 'metal'})

    # ------------------------------------------------------------------ soft and turned parts
    def turned(self, m, make, point, vector):
        """Builds with make(mesh) and lays the result elsewhere: point and vector map the coordinates."""
        t = self.mesh()
        make(t)
        for p, n, uv in t.faces: m.poly([point(q) for q in p], [vector(q) for q in n], uv)

    def pad(self, m, lo, hi, r, faces):
        """panel() with edges rounded in two steps, for cloth. Corners take four triangles."""
        k, lim, unit = len(m.faces), (lo, hi), lambda v: tuple(q/math.sqrt(sum(i*i for i in v)) for q in v)
        self.panel(m, lo, hi, r, faces)
        flat = m.faces[k:k + len(faces)]
        del m.faces[k + len(faces):]
        uv = {}
        for f, (p, n, t) in zip(faces, flat):        # affine projection read back from the flat face
            a, b = [i for i in range(3) if i != 'xyz'.index(f[1])]
            A = [[q[a], q[b], 1] for q in p[:3]]
            det = lambda M: sum(M[0][i]*(M[1][(i + 1) % 3]*M[2][(i + 2) % 3] - M[1][(i + 2) % 3]*M[2][(i + 1) % 3]) for i in range(3))
            co = [[det([[t[j][e] if c == i else A[j][c] for c in range(3)] for j in range(3)])/det(A) for i in range(3)] for e in (0, 1)]
            uv[f] = lambda q, a=a, b=b, co=co: tuple(c[0]*q[a] + c[1]*q[b] + c[2] for c in co)

        def at(corner, n):                            # corner: faces that meet there, n: direction on the rounding
            q = [0, 0, 0]
            for f in corner:
                i, s = 'xyz'.index(f[1]), f[0] == '+'
                q[i] = lim[s][i] + ((-r if s else r) if f in faces else 0)
            return tuple(c + r*d for c, d in zip(q, n))
        N, fs = {f: normal(f) for f in faces}, list(faces)
        mid = lambda f, g: unit([a + b for a, b in zip(N[f], N[g])])
        for i, f in enumerate(fs):
            for g in fs[i + 1:]:
                if f[1] == g[1]: continue
                e = next(c for c in 'xyz' if c not in (f[1], g[1]))
                h = mid(f, g)
                for own, n0, n1 in ((f, N[f], h), (g, h, N[g])):
                    p = [at((f, g, s + e), n) for s, n in (('-', n0), ('+', n0), ('+', n1), ('-', n1))]
                    m.poly(p, [n0, n0, n1, n1], [uv[own](q) for q in p])
        for c in ((x, y, z) for x in ('-x', '+x') for y in ('-y', '+y') for z in ('-z', '+z')):
            if not all(f in faces for f in c): continue
            a, b, d = c
            ab, bd, da = mid(a, b), mid(b, d), mid(d, a)
            for own, ns in ((a, (N[a], ab, da)), (b, (N[b], ab, bd)), (d, (N[d], bd, da)), (d, (ab, bd, da))):
                p = [at(c, n) for n in ns]
                m.poly(p, list(ns), [uv[own](q) for q in p])

    def cushion(self, m, lo, hi, r, faces, puff=0., lean=0., soft=False):
        """Rounded block of cloth. The first face swells by puff in a fan of four. lean tips it back by metres per metre of height."""
        k = len(m.faces)
        if soft: self.pad(m, lo, hi, r, faces)
        else: self.panel(m, lo, hi, r, faces)
        if puff:
            f = next(iter(faces))
            p, n, uv = m.faces.pop(k)
            c, cu = sum(p[1:], p[0].copy())/4, tuple(sum(u[i] for u in uv)/4 for i in (0, 1))
            c = c + n[0]*puff
            for i in range(4):
                j = (i + 1) % 4
                m.poly([p[i], p[j], c], [n[i], n[j], n[i]], [uv[i], uv[j], cu])
        if lean:
            for i in range(k, len(m.faces)):
                p, n, uv = m.faces[i]
                for q in p: q.x += (q.z - lo[2])*lean
                for q in n: q.z -= q.x*lean; q.normalize()

    def leg(self, m, lod, x, y, z, s, region='metal'):
        """Square steel leg from the floor to z."""
        self.panel(m, (x - s/2, y - s/2, 0), (x + s/2, y + s/2, z), .002 if lod == 0 else 0, {k: region for k in ('-x', '+x', '-y', '+y')})
