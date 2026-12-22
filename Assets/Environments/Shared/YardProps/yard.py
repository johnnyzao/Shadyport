"""Shared by the build.py of the YardProps pieces: prop_kit plus sub-region projections, free polygons and a shortcut for boxes."""
import sys
from pathlib import Path
sys.path.append(str(Path(__file__).resolve().parents[4]/'.agents/skills/shadyport-decor/scripts'))
from prop_kit import Kit, AX, normal
from mathutils import Vector


class Yard(Kit):
    def __init__(self, script, bevel='wbevel'):
        super().__init__(script); self.regions['bevel'] = self.regions[bevel]

    def to(self, region, u, v, sub=(0, 0, 1, 1)):
        """u, v: (axis, at the left or top of the area, at the right or bottom). sub: area of the region in fractions."""
        x, y, w, h = self.regions[region]; (ua, u0, u1), (va, v0, v1) = u, v; a, b, c, d = sub
        lim = lambda q, lo, hi: min(max(q, lo - 3), hi + 3)
        return lambda q: (lim(x + w*(a + (q[ua] - u0)/(u1 - u0)*(c - a)), x, x + w), lim(y + h*(b + (q[va] - v0)/(v1 - v0)*(d - b)), y, y + h))

    def quad(self, m, p, n, f):
        """Flat convex polygon, cut into triangles above four sides: tangents need them."""
        for i in range(1, len(p) - 1) if len(p) > 4 else (1,): r = [p[0]] + p[i:i + (2 if len(p) > 4 else 3)]; m.poly(r, [n]*len(r), [f(q) for q in r])

    def bar(self, m, lo, hi, region, bevel=0, skip='', sub=(0, 0, 1, 1), edge=None):
        """Box with one region, its length along the region. skip: faces not built, as '+x -z'."""
        size = [b - a for a, b in zip(lo, hi)]; long = max(range(3), key=lambda k: size[k]); uv = {}
        for f in AX:
            if f in skip.split(): continue
            a, b = [k for k in range(3) if k != AX[f][0]]
            if long == AX[f][0]: # end cap: a square patch
                uv[f] = self.to(region, (a, lo[a], hi[a]), (b, hi[b], lo[b]), (sub[0], sub[1], sub[0] + (sub[2] - sub[0])*.08, sub[3])); continue
            u, v = (long, b if a == long else a), None
            uv[f] = self.to(region, (long, hi[long] if long == 1 else lo[long], lo[long] if long == 1 else hi[long]), (u[1], hi[u[1]], lo[u[1]]), sub)
        self.box(m, lo, hi, bevel, uv, edge)

    def patch(self, m, lo, hi, regions, bevel=0, edge=None):
        """Box with whole faces on given regions: {face: region or (region, sub)}; seen from outside, up is up."""
        uv = {}
        for f, r in regions.items():
            r, sub = r if isinstance(r, tuple) else (r, (0, 0, 1, 1)); k, s = AX[f]
            u = {0: (1, hi[1], lo[1]) if not s else (1, lo[1], hi[1]), 1: (0, lo[0], hi[0]) if not s else (0, hi[0], lo[0]), 2: (1, hi[1], lo[1])}[k]
            uv[f] = self.to(r, u, (2, hi[2], lo[2]) if k < 2 else (0, hi[0], lo[0]), sub)
        self.box(m, lo, hi, bevel, uv, edge)
