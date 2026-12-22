"""Shared by the build.py of the SteelProps pieces. Unreal axes in centimetres: front +X, viewer's left +Y, floor at z 0.
Faces: f front, k back, l the viewer's left, r right, t top, b bottom."""
import math, os, sys
from pathlib import Path
sys.path.append(str(Path(__file__).resolve().parents[4]/'.agents/skills/shadyport-decor/scripts'))
from prop_kit import Kit  # noqa: E402
KEY = {'f': '-x', 'k': '+x', 'l': '+y', 'r': '-y', 't': '+z', 'b': '-z'}
TOP = (0, 0, 1, 1)


class Steel(Kit):
    def uv(self, face, region, lo, hi, sub=TOP, turn=False):
        """Fits the face to the region, seen from outside and upright. turn: the region runs up the face."""
        x, y, w, h = self.regions[region]
        i, a, b = {'f': (1, hi[1], lo[1]), 'k': (1, lo[1], hi[1]), 'l': (0, lo[0], hi[0]), 'r': (0, hi[0], lo[0]), 't': (1, hi[1], lo[1]), 'b': (1, hi[1], lo[1])}[face]
        j, c, d = (2, hi[2], lo[2]) if face in 'fklr' else (0, lo[0], hi[0])

        def f(q):
            q = (-q[0]*100, q[1]*100, q[2]*100)
            u, v = min(max((q[i] - a)/(b - a), 0), 1), min(max((q[j] - c)/(d - c), 0), 1)
            if turn: u, v = v, 1 - u
            return x + w*(sub[0] + (sub[2] - sub[0])*u), y + h*(sub[1] + (sub[3] - sub[1])*v)
        return f

    def bx(self, m, lo, hi, faces, c=0, edge=None):
        """faces: {'fl': 'region' or ('region', sub[, turn])}. c: bevel in cm, worn with the strip b_<edge>."""
        uv = {}
        for names, r in faces.items():
            r, sub, turn = (r if isinstance(r, tuple) else (r,)) + (TOP, False)[(len(r) - 1 if isinstance(r, tuple) else 0):]
            for f in names: uv[KEY[f]] = self.uv(f, r, lo, hi, sub, turn)
        if edge: self.regions['bevel'] = self.regions['b_' + edge]
        self.box(m, (-hi[0]/100, lo[1]/100, lo[2]/100), (-lo[0]/100, hi[1]/100, hi[2]/100), c/100, uv, 'worn' if edge else None)

    def pt(self, q): return (-q[0]/100, q[1]/100, q[2]/100)

    def face(self, m, p, n, region, t):
        """Free polygon: points in cm, normal(s), region and the place of each point in it as fractions."""
        x, y, w, h = self.regions[region]
        n = n if isinstance(n, list) else [n]*len(p)
        for i in range(1, len(p) - 1):
            if len(p) == 4:
                if i > 1: break
                k = [0, 1, 2, 3]
            else: k = [0, i, i + 1]
            m.poly([self.pt(p[j]) for j in k], [(-n[j][0], n[j][1], n[j][2]) for j in k], [(x + w*t[j][0], y + h*t[j][1]) for j in k])

    def tube(self, m, at, axis, r, a, b, n, side='steel', cap=None, back=None, r2=None):
        """Round bar along an axis (0 x, 1 y, 2 z) from a to b, centred on at. cap: region of the end at b, back at a."""
        r2 = r if r2 is None else r2; u, v = [(1, 2), (0, 2), (0, 1)][axis]

        def ring(k, rr, s):
            q = [0, 0, 0]; q[axis], q[u], q[v] = s, at[0] + rr*math.cos(k), at[1] + rr*math.sin(k); return tuple(q)

        def out(k):
            q = [0, 0, 0]; q[u], q[v] = math.cos(k), math.sin(k); return tuple(q)
        ang = [2*math.pi*i/n for i in range(n + 1)]
        for i in range(n):
            p, q = ang[i], ang[i + 1]
            self.face(m, [ring(p, r, a), ring(q, r, a), ring(q, r2, b), ring(p, r2, b)], [out(p), out(q), out(q), out(p)], side, [(0, i/n), (0, (i + 1)/n), (.3, (i + 1)/n), (.3, i/n)])
        for region, rr, s, d in ((cap, r2, b, 1), (back, r, a, -1)):
            if not region: continue
            no = [0, 0, 0]; no[axis] = d*(1 if b > a else -1)
            f = -1 if axis == 0 else 1
            self.face(m, [ring(k, rr, s) for k in ang[:-1]], tuple(no), region, [(.5 + f*.49*math.cos(k), .5 - .49*math.sin(k)) for k in ang[:-1]])

    def shell(self, m, lo, hi, op, c, out, inn, near, back=1.5, top=None, inner=True, front=None):
        """Folded case with one or more openings side by side in height: op = [(y0, y1, z0, z1), ...] from the bottom."""
        F = hi[0]; n0 = len(m.faces); front = front or out
        self.bx(m, lo, hi, {'flr': 'p_' + out, 't': top or 'p_' + out, **({'k': 'p_' + out} if near else {})}, c, out)
        m.faces = m.faces[:n0] + [q for q in m.faces[n0:] if not all(abs(p[0]*100 + F) < 1e-4 for p in q[0])]
        fr = self.uv('f', 'p_' + front, lo, hi)
        x, y, w, h = self.regions['p_' + front]
        q = lambda y0, y1, z0, z1: (y1 - y0 > .01 and z1 - z0 > .01) and m.poly([self.pt(p) for p in ((F, y1, z1), (F, y0, z1), (F, y0, z0), (F, y1, z0))], [(-1, 0, 0)]*4, [fr(self.pt(p)) for p in ((F, y1, z1), (F, y0, z1), (F, y0, z0), (F, y1, z0))])
        y0, y1 = op[0][:2]; a, b = lo[1] + c, hi[1] - c
        z0, z1 = lo[2], hi[2] - c
        # the lower edge has no bevel, so the ring reaches it
        q(a, y0, z0, z1); q(y1, b, z0, z1); prev = z0
        for o in op: q(y0, y1, prev, o[2]); prev = o[3]
        q(y0, y1, prev, z1)
        if inner:
            xb = lo[0] + back
            for o in op:
                k = (xb, o[0], o[2]), (F, o[1], o[3])
                P = {'r': [(xb, o[1], o[2]), (F, o[1], o[2]), (F, o[1], o[3]), (xb, o[1], o[3])], 'l': [(xb, o[0], o[2]), (F, o[0], o[2]), (F, o[0], o[3]), (xb, o[0], o[3])],
                     't': [(xb, o[0], o[2]), (F, o[0], o[2]), (F, o[1], o[2]), (xb, o[1], o[2])], 'b': [(xb, o[0], o[3]), (F, o[0], o[3]), (F, o[1], o[3]), (xb, o[1], o[3])],
                     'f': [(xb, o[0], o[2]), (xb, o[1], o[2]), (xb, o[1], o[3]), (xb, o[0], o[3])]}
                N = {'r': (0, -1, 0), 'l': (0, 1, 0), 't': (0, 0, 1), 'b': (0, 0, -1), 'f': (1, 0, 0)}
                for f in P: g = self.uv(f, inn, *k); m.poly([self.pt(p) for p in P[f]], [(-N[f][0], N[f][1], N[f][2])]*4, [g(self.pt(p)) for p in P[f]])

    def hinge(self, m, F, y, zs, lod, r=.85, h=7, side='steel'):
        for z in zs: self.tube(m, (F + r + .05, y), 2, r, z - h/2, z + h/2, 8 if lod == 0 else 5, side, side if lod == 0 else None, side if lod == 0 else None)

    def bar(self, m, x0, x1, y0, y1, z0, z1, region, lod, foot=2.5, tall=True, skip=''):
        """Handle: a bar standing on two feet. tall: upright, else level."""
        faces = lambda keep: {k: (region, (.02, 0, .5, 1), tall) for k in keep}
        t = min(1.2, (x1 - x0)*.5)
        if lod == 2: self.bx(m, (x0 if x1 - x0 < 1 else x1 - t, y0, z0), (x1, y1, z1), {'f': (region, TOP, tall)}); return
        self.bx(m, (x1 - t, y0, z0), (x1, y1, z1), faces('fklrtb'), .15 if lod == 0 else 0)
        for i in (0, 1):
            if tall: a, b = (x0, y0 + .1, (z0 + .4, z1 - foot - .4)[i]), (x1 - t, y1 - .1, (z0 + foot + .4, z1 - .4)[i])
            else: a, b = (x0, (y0 + .4, y1 - foot - .4)[i], z0 + .1), (x1 - t, (y0 + foot + .4, y1 - .4)[i], z1 - .1)
            self.bx(m, a, b, faces('lrtb' if lod == 0 else ('lr' if tall else 'tb')))

    def leaf(self, m, F, t, y0, y1, z0, z1, c, out, inn, lod):
        f = {'f': 'p_' + out, 'k': inn, 'l': ('p_' + out, (.1, .1, .16, .9)), 'r': ('p_' + out, (.1, .1, .16, .9))}
        if lod < 2: f['tb'] = ('p_' + out, (.1, .3, .9, .33))
        self.bx(m, (F - t, y0, z0), (F, y1, z1), f, c, out if c else None)

    def tray(self, m, x0, x1, y0, y1, z0, z1, out, inn, lod, t=.5):
        """Open drawer box behind a front at x1."""
        if lod == 2: self.bx(m, (x0, y0, z0), (x1, y1, z1 - .4), {'t': inn}); return
        self.bx(m, (x0, y0, z0), (x1, y1, z1), {'lrk': (out, (.05, .1, .95, .5))})
        k = (x0 + t, y0 + t, z0 + .6), (x1, y1 - t, z1)
        (a, b, c), (d, e, f) = k
        for n, no, p in (('l', (0, 1, 0), [(a, b, c), (d, b, c), (d, b, f), (a, b, f)]), ('r', (0, -1, 0), [(a, e, c), (d, e, c), (d, e, f), (a, e, f)]), ('f', (1, 0, 0), [(a, b, c), (a, e, c), (a, e, f), (a, b, f)]), ('t', (0, 0, 1), [(a, b, c), (d, b, c), (d, e, c), (a, e, c)])):
            g = self.uv(n, *(inn if isinstance(inn, tuple) else (inn,))[:1], *k, *(inn[1:] if isinstance(inn, tuple) else ())); m.poly([self.pt(q) for q in p], [(-no[0], no[1], no[2])]*4, [g(self.pt(q)) for q in p])
        if lod == 0:
            for lo, hi in (((x0, y0, f - .01), (x1, b, f)), ((x0, e, f - .01), (x1, y1, f)), ((x0, b, f - .01), (a, e, f))): self.bx(m, lo, hi, {'t': (out, (.1, .1, .9, .14))})

    def done(self, build):
        pivots = {k: v.get('pivot_cm', (0, 0, 0)) for k, v in self.spec['moves'].items()}
        def run(lod): return {k: (m, self.pt(pivots.get(k, (0, 0, 0)))) for k, m in build(lod).items()}
        self.finish(run)
