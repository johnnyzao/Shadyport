"""Shapes the shared kit lacks, in Unreal centimetres (X forward, Y, Z up): lofts, round parts, chamfered bars.
Used by the build.py of the six street pieces. The kit still makes the material, the levels, the GLB and the blend."""
import math
import os
import random
import sys
from mathutils import Matrix, Vector
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../../../.agents/skills/shadyport-decor/scripts'))
from prop_kit import Kit, Mesh  # noqa: E402


class Street(Kit):
    def add(self, mesh, pts, uv, normals=None, turn=None):
        """One face in centimetres, wound so that the normal of the points looks out."""
        p = [Vector(q) for q in pts]
        if turn: p = [turn @ q for q in p]
        n = [Vector(q) for q in normals] if normals else [(p[1] - p[0]).cross(p[2] - p[0]).normalized()]*len(p)
        if turn and normals: n = [(turn.to_3x3() @ q).normalized() for q in n]
        f = lambda q: Vector((-q[0], q[1], q[2]))
        for i in range(1, len(p) - 1, 2):       # glTF tangents want triangles or quads
            k = [0, i, i + 1] + ([i + 2] if i + 2 < len(p) else [])
            mesh.poly([f(p[j])/100 for j in k], [f(n[j]) for j in k], [uv[j] for j in k])

    def patch(self, region, lu, lv, ppm=600, at=(.5, .5)):
        """(u, v) in centimetres, v down, to sheet pixels. Keeps the scale, shrinks only when the piece is larger."""
        x, y, w, h = self.regions[region]
        ku, kv = min(ppm/100, w/lu), min(ppm/100, h/lv)
        ox, oy = x + (w - lu*ku)*at[0], y + (h - lv*kv)*at[1]
        return lambda u, v: (ox + u*ku, oy + v*kv)

    def quad(self, mesh, a, b, c, d, region, ppm=600, at=(.5, .5), turn=None):
        """a top left, b top right, c bottom right, d bottom left, seen from outside."""
        a, b, c, d = map(Vector, (a, b, c, d))
        lu, lv = max((b - a).length, (c - d).length), max((d - a).length, (c - b).length)
        f = self.patch(region, lu, lv, ppm, at)
        i, j = ((lu - (b - a).length)/2, (lu - (c - d).length)/2)
        self.add(mesh, (d, c, b, a), [f(j, lv), f(lu - j, lv), f(lu - i, 0), f(i, 0)], turn=turn)

    def bar(self, mesh, a, b, size, region, chamfer=0, edge=None, end=None, caps=(1, 1), size_b=None, up=(0, 0, 1), ppm=562, sides='tbfk', turn=None, at=(.5, .5), flank=None):
        """Rectangular bar from a to b. size = (width, height), height along `up`. Chamfers run along the bar only.
        sides: t top, b bottom, f and k the two flanks, f on the right looking from a to b. Grain follows the bar.
        flank: another place in the region for f and k."""
        a, b = Vector(a), Vector(b)
        ax = (b - a).normalized()
        side = ax.cross(Vector(up)).normalized()
        top = side.cross(ax).normalized()
        L, w = (b - a).length, []
        for sw, sh in (size, size_b or size):
            c = chamfer
            w.append([(sw/2 - c, sh/2), (sw/2, sh/2 - c), (sw/2, -sh/2 + c), (sw/2 - c, -sh/2), (-sw/2 + c, -sh/2), (-sw/2, -sh/2 + c), (-sw/2, sh/2 - c), (-sw/2 + c, sh/2)])
        A = [a + side*u + top*v for u, v in w[0]]
        B = [b + side*u + top*v for u, v in w[1]]
        flat = {'t': (7, 0, top), 'f': (1, 2, side), 'b': (3, 4, -top), 'k': (5, 6, -side)}
        for k, (i, j, n) in flat.items():
            if k not in sides: continue
            q = (A[j], B[j], B[i], A[i])
            d = max((A[i] - A[j]).length, (B[i] - B[j]).length)
            f = self.patch(region, L, d, ppm, flank if flank and k in 'fk' else at)
            ga, gb = (d - (A[i] - A[j]).length)/2, (d - (B[i] - B[j]).length)/2
            nn = (q[1] - q[0]).cross(q[3] - q[0]).normalized()
            self.add(mesh, q, [f(0, d - ga), f(L, d - gb), f(L, gb), f(0, ga)], [nn if nn.dot(n) > 0 else -nn]*4, turn)
        if chamfer:
            order = [('t', 0, 1, 'f', top, side), ('f', 2, 3, 'b', side, -top), ('b', 4, 5, 'k', -top, -side), ('k', 6, 7, 't', -side, top)]
            for s, i, j, r, n0, n1 in order:
                if s not in sides or r not in sides: continue
                f = self.patch(edge or region, L, chamfer*1.42, 562 if edge else ppm, (random.random(), .5))
                self.add(mesh, (A[i], A[j], B[j], B[i]), [f(0, 0), f(0, chamfer*1.42), f(L, chamfer*1.42), f(L, 0)], (n0, n1, n1, n0), turn)
        for on, P, W, n in ((caps[0], A, w[0], -ax), (caps[1], B, w[1], ax)):
            if not on: continue
            k = range(8) if chamfer else (0, 2, 4, 6)
            sw, sh = (size if P is A else (size_b or size))
            f = self.patch(end or region, sw, sh, ppm)
            self.add(mesh, [P[i] for i in k], [f(W[i][0] + sw/2, sh/2 - W[i][1]) for i in k], [n]*len(k), turn)

    def lathe(self, mesh, centre, rings, n, regions, turn=None, soft=42, ppm=562, phase=0):
        """Round part around Z. rings: (radius, z) from the bottom outside to the top; radius 0 closes it.
        regions: one name or one per step. Neighbouring steps closer than `soft` degrees share the shading."""
        x, y = centre
        steps = len(rings) - 1
        regions = [regions]*steps if isinstance(regions, str) else regions
        tilt = [math.atan2(-(b[0] - a[0]), b[1] - a[1]) for a, b in zip(rings, rings[1:])]   # 0 outwards, 90 up
        ang = [2*math.pi*(i + phase)/n for i in range(n + 1)]
        dirn = lambda t, a: (math.cos(t)*math.cos(a), math.cos(t)*math.sin(a), math.sin(t))
        joint = lambda s, t: (tilt[s] + tilt[t])/2 if 0 <= t < steps and abs(tilt[s] - tilt[t]) < math.radians(soft) else tilt[s]
        for s in range(steps):
            (r0, z0), (r1, z1) = rings[s], rings[s + 1]
            t0, t1, L, C = joint(s, s - 1), joint(s, s + 1), math.hypot(r1 - r0, z1 - z0), 2*math.pi*max(r0, r1)
            P = lambda r, z, i: (x + r*math.cos(ang[i]), y + r*math.sin(ang[i]), z)
            if min(r0, r1) < 1e-6:      # disc, mapped flat
                r, z, zc = (r0, z0, z1) if r1 < 1e-6 else (r1, z1, z0)
                f = self.patch(regions[s], 2*r, 2*r, ppm)
                if abs(z - zc) < 1e-6:
                    ring = [P(r, z, i) for i in range(n)]
                    self.add(mesh, ring, [f(r + r*math.cos(a), r - r*math.sin(a)) for a in ang[:n]], [dirn(tilt[s], 0)]*n, turn)
                    continue
                for i in range(n):
                    te = t0 if r1 < 1e-6 else t1
                    self.add(mesh, (P(r, z, i), P(r, z, i + 1), (x, y, zc)), [f(r + r*math.cos(a), r - r*math.sin(a)) for a in ang[i:i + 2]] + [f(r, r)],
                             (dirn(te, ang[i]), dirn(te, ang[i + 1]), dirn(math.copysign(math.pi/2, tilt[s]) if abs(tilt[s]) > .85 else tilt[s], (ang[i] + ang[i + 1])/2)), turn)
                continue
            # The long way of the part follows the long way of the region.
            ppm = 9000 if regions[s] == 'ironbar' else 562      # worn borders fall on the rings
            wide = self.regions[regions[s]][2] >= self.regions[regions[s]][3]
            f = self.patch(regions[s], L, C, ppm) if wide and L > C else self.patch(regions[s], C, L, ppm)
            g = (lambda c, l: f(l, c)) if wide and L > C else (lambda c, l: f(c, L - l))
            for i in range(n):
                c0, c1 = C*i/n, C*(i + 1)/n
                self.add(mesh, (P(r0, z0, i), P(r0, z0, i + 1), P(r1, z1, i + 1), P(r1, z1, i)), [g(c0, 0), g(c1, 0), g(c1, L), g(c0, L)],
                         (dirn(t0, ang[i]), dirn(t0, ang[i + 1]), dirn(t1, ang[i + 1]), dirn(t1, ang[i])), turn)

    def pipe(self, mesh, a, b, r0, r1, n, region, caps=False):
        """Round bar between two points."""
        a, b = Vector(a), Vector(b)
        m = Matrix.Translation(a) @ (b - a).to_track_quat('Z', 'Y').to_matrix().to_4x4()
        L = (b - a).length
        self.lathe(mesh, (0, 0), ([(0, 0)] if caps else []) + [(r0, 0), (r1, L)] + ([(0, L)] if caps else []), n, region, m)

    def ring(self, mesh, hx, hy, tx, ty, z0, z1, top, side, inner=None, under=None, edge=None, chamfer=0, deep=None):
        """Rectangular frame, open in the middle: outside, top, inside down to `deep`, underside."""
        c, ix, iy = chamfer, hx - tx, hy - ty
        R4 = lambda x, y, z: [(x, -y, z), (x, y, z), (-x, y, z), (-x, -y, z)]
        dirs = [(1, 0, 0), (0, 1, 0), (-1, 0, 0), (0, -1, 0)]
        o0, o1, t1, i1, i0 = R4(hx, hy, z0), R4(hx, hy, z1 - c), R4(hx - c, hy - c, z1), R4(ix, iy, z1), R4(ix, iy, z0 if deep is None else deep)
        u0 = R4(ix, iy, z0)
        for k in range(4):
            j = (k + 1) % 4
            self.quad(mesh, o1[k], o1[j], o0[j], o0[k], side, 562)
            self.quad(mesh, i1[k], i1[j], t1[j], t1[k], top, 562)
            if inner: self.quad(mesh, i1[j], i1[k], i0[k], i0[j], inner, 562)
            if under: self.quad(mesh, o0[k], o0[j], u0[j], u0[k], under, 562)
            if c:
                L = (Vector(o1[k]) - Vector(o1[j])).length
                f, up = self.patch(edge or side, L, c*1.42, 9000), (0, 0, 1)     # whole strip, so its worn ends meet at the corners
                self.add(mesh, (o1[k], o1[j], t1[j], t1[k]), [f(0, c*1.42), f(L, c*1.42), f(L - c, 0), f(c, 0)], (dirs[k], dirs[k], up, up))


def tilt(pivot, degrees):
    """Turn around the Y axis through pivot: positive lifts the front and leans it back."""
    p = Vector(pivot)
    return Matrix.Translation(p) @ Matrix.Rotation(math.radians(-degrees), 4, 'Y') @ Matrix.Translation(-p)
