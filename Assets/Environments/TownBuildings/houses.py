"""Buildings of the TestZone town: walls with cut openings, stone, roofs, balconies and rooftop life. Plain Python.

Centimetres in Unreal's axes, front at -Y, pavement at Z 0. TYPES names every building; build(name) returns three levels of
detail, each {material: [x,y,z,nx,ny,nz, ...]} with one entry per triangle corner, and solids(name) its collision boxes.

    python houses.py          sizes and triangles of every building
    python houses.py out.json the same, plus the meshes for a web preview
"""
import json
import math
import sys

Z = (0, 0, 1)
STONE, TRIM, WHITE, IRON, GLASS, METAL = "Stone:granite", "Wall:cloud", "Flat:cloud", "Flat:ink", "Glass:glass", "Flat:steel"


def add(a, b, k=1): return (a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k)
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def sub(a, b): return add(a, b, -1)


class Mesh:
    def __init__(self, level):
        self.level, self.faces, self.boxes = level, {}, []

    def solid(self, x0, y0, z0, x1, y1, z1):
        """Collision box. Only what a player, a car or a shot can reach."""
        if x1 - x0 > 1 and y1 - y0 > 1 and z1 - z0 > 1:
            self.boxes.append(tuple(round(v, 1) for v in (x0, y0, z0, x1, y1, z1)))

    def poly(self, mat, *p):
        n = (0, 0, 0)
        for i in range(1, len(p) - 1):
            n = add(n, cross(sub(p[i], p[0]), sub(p[i + 1], p[0])))
        size = math.sqrt(sum(v * v for v in n))
        if size < 1e-6:
            return
        n = tuple(v / size for v in n)
        out = self.faces.setdefault(mat, [])
        for i in range(1, len(p) - 1):
            for q in (p[0], p[i], p[i + 1]):
                out += [round(v, 1) for v in q] + [round(v, 3) for v in n]

    def box(self, mat, x0, y0, z0, x1, y1, z1, bottom=False, c=0):
        """Upright box. With c its four upright edges and the top edge are cut, so they catch light."""
        c = c if self.level == 0 else 0
        ring = [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c), (x1 - c, y1), (x0 + c, y1), (x0, y1 - c), (x0, y0 + c)] if c \
            else [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
        self.prism(mat, ring, z0, z1, bottom, c)

    def prism(self, mat, ring, z0, z1, bottom=False, c=0):
        k = len(ring)
        cx, cy = sum(p[0] for p in ring) / k, sum(p[1] for p in ring) / k
        top = [(cx + (x - cx) * (1 - c / max(abs(x - cx), abs(y - cy), 1)), cy + (y - cy) * (1 - c / max(abs(x - cx), abs(y - cy), 1))) for x, y in ring] if c else ring
        for i in range(k):
            a, b = ring[i], ring[(i + 1) % k]
            self.poly(mat, (*a, z0), (*b, z0), (*b, z1 - c), (*a, z1 - c))
            if c:
                self.poly(mat, (*a, z1 - c), (*b, z1 - c), (*top[(i + 1) % k], z1), (*top[i], z1))
        self.poly(mat, *[(*p, z1) for p in top])
        if bottom:
            self.poly(mat, *[(*p, z0) for p in reversed(ring)])

    def sweep(self, mat, box, profile, sides="FRBL"):
        """Runs a profile of (outwards, height) around a rectangle, with mitred corners: plinths, belts, cornices, parapets."""
        x0, y0, x1, y1 = box
        at = lambda o, i: [(x0 - o, y0 - o), (x1 + o, y0 - o), (x1 + o, y1 + o), (x0 - o, y1 + o)][i % 4]
        for i, side in enumerate("FRBL"):
            if side not in sides:
                continue
            for (o0, z0), (o1, z1) in zip(profile, profile[1:]):
                self.poly(mat, (*at(o0, i), z0), (*at(o0, i + 1), z0), (*at(o1, i + 1), z1), (*at(o1, i), z1))


class Side:
    """One wall of a block: local u along it, v up, o outwards."""
    def __init__(self, mesh, box, side):
        x0, y0, x1, y1 = box
        self.m, self.name = mesh, side
        self.o, self.u, self.width = {"F": ((x0, y0, 0), (1, 0, 0), x1 - x0), "R": ((x1, y0, 0), (0, 1, 0), y1 - y0),
                                      "B": ((x1, y1, 0), (-1, 0, 0), x1 - x0), "L": ((x0, y1, 0), (0, -1, 0), y1 - y0)}[side]
        self.n = cross(self.u, Z)

    def at(self, u, v, o=0): return add(add(add(self.o, self.u, u), Z, v), self.n, o)

    def quad(self, mat, u0, v0, u1, v1, o=0):
        self.m.poly(mat, self.at(u0, v0, o), self.at(u1, v0, o), self.at(u1, v1, o), self.at(u0, v1, o))

    def block(self, mat, u0, v0, u1, v1, o0, o1, ends=True, caps=True, c=0):
        """Something standing out of the wall, without the hidden back. c cuts the front edges."""
        c = c if self.m.level == 0 else 0
        A = [(u0, v0), (u1, v0), (u1, v1), (u0, v1)]
        I = [(u0 + c, v0 + c), (u1 - c, v0 + c), (u1 - c, v1 - c), (u0 + c, v1 - c)]
        self.m.poly(mat, *[self.at(*p, o1) for p in I])
        for i in range(4):
            j = (i + 1) % 4
            if (i % 2 == 0 and not caps) or (i % 2 and not ends):
                continue
            self.m.poly(mat, self.at(*A[i], o0), self.at(*A[j], o0), self.at(*A[j], o1 - c), self.at(*A[i], o1 - c))
            if c:
                self.m.poly(mat, self.at(*A[i], o1 - c), self.at(*A[j], o1 - c), self.at(*I[j], o1), self.at(*I[i], o1))

    def ring(self, mat, a, b, o0, o1=None):
        """Flat or sloping frame between two rectangles (u0,v0,u1,v1), from the outer one to the inner one."""
        o1 = o0 if o1 is None else o1
        A = [(a[0], a[1]), (a[2], a[1]), (a[2], a[3]), (a[0], a[3])]
        B = [(b[0], b[1]), (b[2], b[1]), (b[2], b[3]), (b[0], b[3])]
        for i in range(4):
            j = (i + 1) % 4
            self.m.poly(mat, self.at(*A[i], o0), self.at(*A[j], o0), self.at(*B[j], o1), self.at(*B[i], o1))

    def wall(self, mat, z0, z1, holes=(), u0=0, u1=None):
        """Wall with openings (u0,v0,u1,v1). The grid of cuts is shared, so no cracks appear between faces."""
        u1 = self.width if u1 is None else u1
        us = sorted({u0, u1, *[u for h in holes for u in (h[0], h[2])]})
        vs = sorted({z0, z1, *[v for h in holes for v in (h[1], h[3])]})
        for a, b in zip(us, us[1:]):
            for c, d in zip(vs, vs[1:]):
                if not any(h[0] <= a and b <= h[2] and h[1] <= c and d <= h[3] for h in holes):
                    self.quad(mat, a, c, b, d)

    # Openings. Each returns the hole it needs and draws what goes inside and around it.
    def window(self, u, v, w, h, wall, panes=(2, 2), depth=22, stone=True, sill=True, frame=WHITE, shutters=None, hood=False, french=False, grille=False):
        m, L = self.m, self.m.level
        hole = (u - w / 2, v, u + w / 2, v + h)
        if L == 2:
            self.ring(STONE if stone else wall, hole, (hole[0] + 1, v + 1, hole[2] - 1, v + h - 1), 0, -10)
            self.quad(GLASS, *hole, -10)
            return hole
        if stone:
            b = 15
            outer = (hole[0] - b, v - (0 if french else b), hole[2] + b, v + h + b)
            self.ring(STONE, outer, (outer[0] + 1, outer[1] + 1, outer[2] - 1, outer[3] - 1), 0, 5)
            self.ring(STONE, outer, hole, 5)
            self.ring(STONE, hole, hole, 5, -depth)
        else:
            self.ring(wall, hole, hole, 0, -depth)
        f = 7
        inner = (hole[0] + f, v + f, hole[2] - f, v + h - f)
        self.ring(frame, hole, inner, -depth + 6)
        self.ring(frame, inner, inner, -depth + 6, -depth)
        self.quad(GLASS, *inner, -depth)
        if L == 0:
            for i in range(1, panes[0]):
                c = inner[0] + (inner[2] - inner[0]) * i / panes[0]
                self.block(frame, c - 3, inner[1], c + 3, inner[3], -depth, -depth + 5, caps=False)
            for i in range(1, panes[1]):
                c = inner[1] + (inner[3] - inner[1]) * i / panes[1]
                self.block(frame, inner[0], c - 2.5, inner[2], c + 2.5, -depth, -depth + 4, ends=False)
        elif panes[0] > 1:
            self.quad(frame, u - 3, inner[1], u + 3, inner[3], -depth + 2)
        if sill and not french:
            self.block(STONE, hole[0] - 22, v - 17, hole[2] + 22, v - 3, 0, 17, c=2)
        if hood:
            self.block(STONE, hole[0] - 24, v + h + 15, hole[2] + 24, v + h + 25, 0, 20, c=3)
            if L == 0:
                self.block(STONE, hole[0] - 18, v + h + 25, hole[2] + 18, v + h + 31, 0, 12)
        if shutters:
            s = w / 2 - 2
            for a in (hole[0] - 17 - s, hole[2] + 17):
                self.block(shutters, a, v, a + s, v + h, 0, 6)
                if L == 0:
                    self.ring(shutters, (a + 6, v + 8, a + s - 6, v + h - 8), (a + 9, v + 11, a + s - 9, v + h - 11), 6, 3)
                    for i in range(1, 7):
                        z = v + 11 + (h - 22) * i / 7
                        self.block(shutters, a + 9, z - 4, a + s - 9, z + 4, 5, 8, ends=False)
        if grille and L == 0:
            for i in range(1, 6):
                c = hole[0] + w * i / 6
                self.block(IRON, c - 1.2, v, c + 1.2, v + h, 1, 4, caps=False)
            for z in (v + h * .3, v + h * .7):
                self.block(IRON, hole[0], z - 1.5, hole[2], z + 1.5, 2, 5, ends=False)
        return hole

    def balcony(self, u, v, w, deep=75, solid=None):
        """Stone slab on two corbels with an iron rail. v is the floor of the balcony."""
        a, b, L = u - w / 2, u + w / 2, self.m.level
        self.block(STONE, a, v - 14, b, v, 0, deep, c=3)
        if L < 2:
            for c in (a + 18, b - 18):
                self.m.poly(STONE, self.at(c - 7, v - 52, 0), self.at(c + 7, v - 52, 0), self.at(c + 7, v - 14, deep * .7), self.at(c - 7, v - 14, deep * .7))
                for q, s in ((c - 7, 1), (c + 7, -1)):
                    p = [self.at(q, v - 52, 0), self.at(q, v - 14, deep * .7), self.at(q, v - 14, 0)]
                    self.m.poly(STONE, *(p if s > 0 else p[::-1]))
        if solid:
            self.block(solid, a, v, b, v + 82, deep - 12, deep, c=0)
            self.quad(solid, b, v, a, v + 82, deep - 12)
            for e, s in ((a, 0), (b - 12, 0)):
                self.block(solid, e, v, e + 12, v + 82, 0, deep - 12)
            self.block(STONE, a - 3, v + 82, b + 3, v + 90, deep - 15, deep + 3)
            return
        if L == 2:
            return
        def rail(z, t):
            self.block(IRON, a + 2, z, b - 2, z + t, deep - 8, deep - 4)
            self.quad(IRON, b - 2, z, a + 2, z + t, deep - 8)
            for e in (a + 2, b - 6):
                self.block(IRON, e, z, e + 4, z + t, 0, deep - 8)
        rail(v + 92, 5)
        rail(v + 9, 3)
        n = max(3, round(w / (13 if L == 0 else 40)))
        bars = [(a + 4 + (w - 8) * i / n, deep - 6) for i in range(n + 1)]
        k = round(deep / 14)
        if L == 0:
            bars += [(e, deep * i / k) for e in (a + 4, b - 4) for i in range(1, k)]
        for c, o in bars:
            self.block(IRON, c - 1, v + 9, c + 1, v + 92, o - 1, o + 1, caps=False)
            self.quad(IRON, c + 1, v + 9, c - 1, v + 92, o - 1)

    def door(self, u, w, h, colour, step=0, light=45, depth=30, stone=True, pair=True):
        hole, L = (u - w / 2, step, u + w / 2, step + h), self.m.level
        if stone and L < 2:
            b = 20
            out = (hole[0] - b, 0, hole[2] + b, step + h + b)
            self.block(STONE, out[0], 0, hole[0], out[3], 0, 7, c=2)
            self.block(STONE, hole[2], 0, out[2], out[3], 0, 7, c=2)
            self.block(STONE, hole[0], hole[3], hole[2], out[3], 0, 7, ends=False)
            self.block(STONE, u - 12, hole[3] - 3, u + 12, out[3] + 9, 7, 13, c=3)
        self.ring(STONE if stone else TRIM, hole, hole, 7 if stone and L < 2 else 0, -depth)
        self.quad(colour, hole[0], hole[1], hole[2], hole[3] - light, -depth)
        self.quad(GLASS, hole[0], hole[3] - light, hole[2], hole[3], -depth)
        if L == 0:
            self.block(colour, hole[0], hole[3] - light - 5, hole[2], hole[3] - light + 2, -depth, -depth + 6, ends=False)
            leaves = 2 if pair else 1
            for i in range(leaves):
                a = hole[0] + w * i / leaves
                b = a + w / leaves
                for lo, hi in ((.05, .36), (.42, .95)):
                    p = (a + 11, step + (h - light) * lo, b - 11, step + (h - light) * hi)
                    self.ring(colour, p, (p[0] + 4, p[1] + 4, p[2] - 4, p[3] - 4), -depth, -depth + 4)
                    self.quad(colour, p[0] + 4, p[1] + 4, p[2] - 4, p[3] - 4, -depth + 4)
                k = b - 9 if i == 0 else a + 9
                self.block(METAL, k - 2, step + 92, k + 2, step + 112, -depth, -depth + 9)
            if pair:
                self.block(colour, u - 3, step, u + 3, hole[3] - light, -depth, -depth + 6, caps=False)
        if step:
            for i in range(round(step / 16)):
                self.block(STONE, hole[0] - 25, i * 16, hole[2] + 25, (i + 1) * 16, 0, 30 * (round(step / 16) - i))
        return hole

    def shop(self, u, w, h, colour, door=110, depth=26, sign=None, awning=None, low=48):
        """Shopfront: low panel, tall panes, recessed door in the middle, board and awning."""
        hole, L = (u - w / 2, 0, u + w / 2, h), self.m.level
        self.ring(colour, hole, hole, 6 if L < 2 else 0, -depth)
        if L < 2:
            self.ring(colour, (hole[0] - 16, 0, hole[2] + 16, h + 16), hole, 6)
            self.block(colour, hole[0] - 16, 0, hole[0] - 15, h + 16, 0, 6, caps=False)
            self.block(colour, hole[2] + 15, 0, hole[2] + 16, h + 16, 0, 6, caps=False)
        d0, d1 = u - door / 2, u + door / 2
        self.quad(GLASS, hole[0], low, d0, h, -depth)
        self.quad(GLASS, d1, low, hole[2], h, -depth)
        self.quad(GLASS, d0, 25, d1, h, -depth - 45)
        self.quad(colour, d0, 0, d1, 25, -depth - 45)
        for a, s in ((d0, 1), (d1, -1)):
            p = [self.at(a, 0, -depth), self.at(a, 0, -depth - 45), self.at(a, h, -depth - 45), self.at(a, h, -depth)]
            self.m.poly(colour, *(p if s > 0 else p[::-1]))
        for a, b in ((hole[0], d0), (d1, hole[2])):
            self.block(colour, a, 0, b, low, -depth, -depth + 10, ends=False)
            if L == 0:
                k = max(1, round((b - a) / 130))
                for i in range(k):
                    q = (a + (b - a) * i / k + 9, 9, a + (b - a) * (i + 1) / k - 9, low - 9)
                    self.ring(colour, q, (q[0] + 4, q[1] + 4, q[2] - 4, q[3] - 4), -depth + 10, -depth + 6)
                for i in range(k + 1):
                    c = min(max(a + (b - a) * i / k, a + 4), b - 4)
                    self.block(colour, c - 4, low, c + 4, h, -depth, -depth + 9, caps=False)
                self.block(colour, a, h * .74, b, h * .74 + 6, -depth, -depth + 7, ends=False)
        if L == 0:
            for c in (d0 + 5, d1 - 5):
                self.block(colour, c - 5, 0, c + 5, h, -depth - 45, -depth - 39, caps=False)
            self.block(METAL, d1 - 20, 80, d1 - 16, 140, -depth - 45, -depth - 36)
        if sign:
            self.block(sign, hole[0] - 16, h + 18, hole[2] + 16, h + 66, 0, 12, c=3)
            self.block(TRIM, hole[0] - 22, h + 66, hole[2] + 22, h + 74, 0, 20, c=2)
        if awning:
            self.awning(hole[0] - 6, hole[2] + 6, h + 12, awning)
        return hole

    def awning(self, a, b, v, colour, deep=115, drop=42):
        k = max(2, round((b - a) / 45)) if self.m.level < 2 else 1
        for i in range(k):
            c = colour if i % 2 == 0 else WHITE
            p, q = a + (b - a) * i / k, a + (b - a) * (i + 1) / k
            self.m.poly(c, self.at(p, v - drop, deep), self.at(q, v - drop, deep), self.at(q, v, 2), self.at(p, v, 2))
            self.m.poly(c, self.at(q, v - drop - 3, deep), self.at(p, v - drop - 3, deep), self.at(p, v - 3, 2), self.at(q, v - 3, 2))
            self.m.poly(c, self.at(p, v - drop - 20, deep), self.at(q, v - drop - 20, deep), self.at(q, v - drop, deep), self.at(p, v - drop, deep))
            self.m.poly(c, self.at(q, v - drop - 20, deep), self.at(p, v - drop - 20, deep), self.at(p, v - drop, deep), self.at(q, v - drop, deep))
        if self.m.level == 0:
            for c in (a + 4, b - 4):
                self.block(METAL, c - 1.5, v - drop - 4, c + 1.5, v - drop, 0, deep)

    def garage(self, u, w, h, colour=METAL, depth=30):
        hole = (u - w / 2, 0, u + w / 2, h)
        self.ring(STONE, hole, hole, 0, -depth)
        k = 1 if self.m.level == 2 else 5 if self.m.level else 14
        for i in range(k):
            a, b = h * i / k, h * (i + 1) / k
            self.quad(colour, hole[0], a, hole[2], b - (3 if k > 5 else 0), -depth + (4 if k > 5 else 0))
            if k > 5:
                self.m.poly(colour, self.at(hole[0], b - 3, -depth + 4), self.at(hole[2], b - 3, -depth + 4), self.at(hole[2], b, -depth), self.at(hole[0], b, -depth))
                self.m.poly(colour, self.at(hole[0], a, -depth), self.at(hole[2], a, -depth), self.at(hole[2], a, -depth + 4), self.at(hole[0], a, -depth + 4))
        if self.m.level < 2:
            self.block(STONE, hole[0] - 16, 0, hole[0], h + 16, 0, 6, c=2)
            self.block(STONE, hole[2], 0, hole[2] + 16, h + 16, 0, 6, c=2)
            self.block(STONE, hole[0], h, hole[2], h + 16, 0, 6, ends=False)
        return hole

    def corner(self, mat, z0, z1, w=38, o=7, both=True):
        for a in ((0, w), (self.width - w, self.width)) if both else ((0, w),):
            self.block(mat, a[0], z0, a[1], z1, 0, o, caps=False)

    def quoins(self, z0, z1, mat=STONE):
        """Granite corner stones, long and short in turn."""
        if self.m.level:
            return self.corner(mat, z0, z1, 34, 5)
        k = round((z1 - z0) / 46)
        for i in range(k):
            a, b = z0 + (z1 - z0) * i / k, z0 + (z1 - z0) * (i + 1) / k
            w = 52 if (i + (self.name in "FB")) % 2 else 32
            self.block(mat, 0, a + 1, w, b - 1, 0, 6, c=1.5)
            self.block(mat, self.width - w, a + 1, self.width, b - 1, 0, 6, c=1.5)

    def pipe(self, u, z0, z1):
        if self.m.level == 2:
            return
        r = 5
        self.block(METAL, u - r, z0, u + r, z1, 5, 15, caps=False)
        if self.m.level == 0:
            self.block(METAL, u - 11, z1 - 22, u + 11, z1, 3, 22, c=3)
            for i in range(1, 4):
                z = z0 + (z1 - z0) * i / 4
                self.block(METAL, u - 8, z, u + 8, z + 4, 0, 17)

    def unit(self, u, v):
        """Outdoor air conditioning unit on its brackets."""
        if self.m.level == 2:
            return
        self.block(WHITE, u - 42, v, u + 42, v + 58, 8, 40, c=2)
        if self.m.level == 0:
            self.ring(IRON, (u - 34, v + 8, u + 12, v + 50), (u - 28, v + 14, u + 6, v + 44), 40.5)
            for c in (u - 30, u + 30):
                self.block(METAL, c - 2, v - 6, c + 2, v, 0, 40)

    def lamp(self, u, v):
        if self.m.level:
            return
        self.block(IRON, u - 2, v, u + 2, v + 4, 0, 24)
        self.block("Flat:oat", u - 8, v - 24, u + 8, v, 14, 30, c=3)
        self.block(IRON, u - 10, v, u + 10, v + 5, 12, 32)


SIDES = "FRBL"


def block(m, box, z0, z1, wall, openings=None, sides=SIDES, reveal=True):
    """A volume with its openings: openings[side](Side) returns the list of holes."""
    made = {}
    for s in sides:
        side = Side(m, box, s)
        holes = (openings or {}).get(s, lambda _: [])(side)
        side.wall(wall, z0, z1, holes)
        made[s] = side
    return made


def plinth(m, box, h=55, mat=STONE, sides=SIDES, o=8):
    m.sweep(mat, box, [(o, 0), (o, h - 6), (o - 5, h), (0, h)] if m.level < 2 else [(o, 0), (0, h)], sides)


def belt(m, box, z, h=18, o=9, mat=STONE, sides=SIDES):
    m.sweep(mat, box, [(0, z), (o, z + 3), (o, z + h - 5), (o - 4, z + h), (0, z + h)] if m.level == 0 else [(0, z), (o, z), (0, z + h)], sides)


def cornice(m, box, z, o=30, mat=STONE, sides=SIDES):
    """Stepped cornice, 42 cm high."""
    m.sweep(mat, box, [(0, z), (6, z), (6, z + 9), (o * .55, z + 20), (o * .55, z + 26), (o, z + 32), (o, z + 42), (0, z + 42)] if m.level == 0
            else [(0, z), (o, z + 30), (o, z + 42), (0, z + 42)], sides)


def parapet(m, box, z, h=75, wall=TRIM, cap=STONE, floor="Stone:garage"):
    t = 22
    m.sweep(wall, box, [(0, z), (0, z + h)])
    m.sweep(cap, box, [(0, z + h - 2), (6, z + h), (6, z + h + 9), (-t - 6, z + h + 9), (-t - 6, z + h), (-t, z + h)])
    m.sweep(wall, box, [(-t, z + h), (-t, z + 4)])
    x0, y0, x1, y1 = box
    m.poly(floor, (x0 + t, y0 + t, z + 4), (x1 - t, y0 + t, z + 4), (x1 - t, y1 - t, z + 4), (x0 + t, y1 - t, z + 4))


def hip(m, box, z, colour="Roof:tile", pitch=24, eave=42):
    """Four slopes of tiles, with a real edge, gutter and ridge tiles. Returns the height of the ridge and the slope."""
    x0, y0, x1, y1 = box[0] - eave, box[1] - eave, box[2] + eave, box[3] + eave
    k = math.tan(math.radians(pitch))
    half = min(x1 - x0, y1 - y0) / 2
    top, t = z + half * k, 12
    if x1 - x0 < y1 - y0:
        a, b = ((x0 + x1) / 2, y0 + half, top), ((x0 + x1) / 2, y1 - half, top)
        faces = [[(x0, y0), (x1, y0), a], [(x1, y0), (x1, y1), b, a], [(x1, y1), (x0, y1), b], [(x0, y1), (x0, y0), a, b]]
    else:
        a, b = (x0 + half, (y0 + y1) / 2, top), (x1 - half, (y0 + y1) / 2, top)
        faces = [[(x0, y0), (x1, y0), b, a], [(x1, y0), (x1, y1), b], [(x1, y1), (x0, y1), a, b], [(x0, y1), (x0, y0), a]]
    for f in faces:
        m.poly(colour, *[(p[0], p[1], p[2] + t) if len(p) == 3 else (*p, z + t) for p in f])
    outer = (x0, y0, x1, y1)
    # Three steps under the slopes
    for i in range(3):
        e = half * (i + .5) / 3
        m.solid(x0 + e, y0 + e, z + half * k * i / 3, x1 - e, y1 - e, z + half * k * (i + 1) / 3)
    m.sweep(colour, outer, [(0, z), (0, z + t)])
    m.poly(TRIM, (x0, y1, z), (x1, y1, z), (x1, y0, z), (x0, y0, z))
    if m.level < 2:
        m.sweep(METAL, outer, [(0, z - 8), (9, z - 8), (11, z + 6), (8, z + 6), (6, z - 4), (0, z - 4)])
        lift = lambda p: (p[0], p[1], p[2] + t)
        ridges = [(a, b)] + [((*c, z), e) for c, e in ([((x0, y0), a), ((x1, y0), a), ((x1, y1), b), ((x0, y1), b)] if x1 - x0 < y1 - y0
                                                       else [((x0, y0), a), ((x0, y1), a), ((x1, y0), b), ((x1, y1), b)])]
        for p, q in ridges:
            tube(m, colour, lift(p), lift(q), 13)
    return top + t, k


def tube(m, mat, p, q, r):
    """Half round ridge tile along an edge."""
    d = sub(q, p)
    size = math.sqrt(sum(v * v for v in d))
    if size < 1:
        return
    d = tuple(v / size for v in d)
    s = cross(d, Z)
    k = math.sqrt(sum(v * v for v in s)) or 1
    s = tuple(v / k for v in s)
    u = cross(s, d)
    n = 4 if m.level == 0 else 2
    ring = [(math.cos(math.pi * i / n) * r, math.sin(math.pi * i / n) * r * .9 - 4) for i in range(n + 1)]
    pt = lambda b, c: add(add(b, s, c[0]), u, c[1])
    for a, b in zip(ring, ring[1:]):
        m.poly(mat, pt(p, a), pt(q, a), pt(q, b), pt(p, b))
    m.poly(mat, *[pt(q, c) for c in ring])
    m.poly(mat, *[pt(p, c) for c in ring[::-1]])


def gable(m, box, z, wall, colour="Roof:tile", pitch=24, eave=38, along="y"):
    """Two slopes with the gable to the street (along y) or to the sides (along x)."""
    x0, y0, x1, y1 = box
    k, t = math.tan(math.radians(pitch)), 13
    half = (x1 - x0 if along == "y" else y1 - y0) / 2
    top = z + half * k
    P = (lambda a, b, c: (a, b, c)) if along == "y" else (lambda a, b, c: (b, a, c))
    a0, a1, b0, b1 = (x0, x1, y0, y1) if along == "y" else (y0, y1, x0, x1)
    mid, flip = (a0 + a1) / 2, along == "x"
    def face(mat, *p):
        q = [P(*v) for v in p]
        m.poly(mat, *(q[::-1] if flip else q))
    for i in range(3):
        e, lo, hi = half * (i + .5) / 3, z + half * k * i / 3, z + half * k * (i + 1) / 3
        m.solid(*(x0 + e, y0, lo, x1 - e, y1, hi) if along == "y" else (x0, y0 + e, lo, x1, y1 - e, hi))
    face(wall, (a0, b0, z), (a1, b0, z), (mid, b0, top))
    face(wall, (a1, b1, z), (a0, b1, z), (mid, b1, top))
    lo = z - eave * k
    for s, a in ((-1, a0 - eave), (1, a1 + eave)):
        q = [(a, b0 - eave, lo), (mid, b0 - eave, top), (mid, b1 + eave, top), (a, b1 + eave, lo)]
        up = [(p[0], p[1], p[2] + t) for p in q]
        face(colour, *(up if s < 0 else up[::-1]))
        face(TRIM, *(q[::-1] if s < 0 else q))
        for i, j in ((0, 1), (2, 3), (3, 0)):
            w = [q[i], q[j], up[j], up[i]]
            face(colour if (i, j) == (3, 0) else TRIM, *(w if s < 0 else w[::-1]))
    if m.level < 2:
        p, q = P(mid, b0 - eave, top + t), P(mid, b1 + eave, top + t)
        tube(m, colour, p, q, 14)
        for s, a in ((-1, a0 - eave), (1, a1 + eave)):
            p, q = P(a, b0 - eave, lo), P(a, b1 + eave, lo)
            x, y = sorted((p[0], q[0])), sorted((p[1], q[1]))
            if along == "y":
                m.box(METAL, a - 10 if s < 0 else a, y[0], lo - 8, a if s < 0 else a + 10, y[1], lo + 5, True)
            else:
                m.box(METAL, x[0], a - 10 if s < 0 else a, lo - 8, x[1], a if s < 0 else a + 10, lo + 5, True)
    return top + t, k


def chimney(m, x, y, z0, z1, wall=TRIM, w=62, d=46):
    m.box(wall, x - w / 2, y - d / 2, z0, x + w / 2, y + d / 2, z1 - 14)
    m.box(STONE, x - w / 2 - 6, y - d / 2 - 6, z1 - 14, x + w / 2 + 6, y + d / 2 + 6, z1, True)
    if m.level == 0:
        for c in (-15, 15):
            ring = [(x + c + 9 * math.cos(a), y + 9 * math.sin(a)) for a in [math.pi / 3 * i for i in range(6)]]
            m.prism("Roof:terracotta", ring, z1, z1 + 26, c=2)


def dormer(m, x, y, z, w, h, wall, colour="Roof:tile", deep=190):
    """Window house standing on the front slope. y is its front."""
    box = (x - w / 2, y, x + w / 2, y + deep)
    front = Side(m, box, "F")
    hole = front.window(w / 2, z + 22, w - 62, h - 40, wall, sill=False)
    front.wall(wall, z - 30, z + h, [hole])
    for s in "RL":
        Side(m, box, s).wall(wall, z - 30, z + h)
    gable(m, box, z + h, wall, colour, 30, 14)


def vent(m, x, y, z, kind=0):
    """Rooftop life: 0 fan box, 1 mushroom vent, 2 long duct, 3 water tank."""
    if m.level == 2 and kind != 3:
        return
    if kind == 0:
        m.box(METAL, x - 60, y - 45, z + 12, x + 60, y + 45, z + 92, True, 4)
        if m.level == 0:
            for a in (-50, 50):
                m.box(IRON, x + a - 5, y - 45, z, x + a + 5, y + 45, z + 12)
            ring = [(x + 34 * math.cos(math.pi / 5 * i), y + 34 * math.sin(math.pi / 5 * i)) for i in range(10)]
            m.prism(IRON, ring, z + 92, z + 99)
    elif kind == 1:
        m.box(METAL, x - 9, y - 9, z, x + 9, y + 9, z + 48)
        m.box(METAL, x - 22, y - 22, z + 48, x + 22, y + 22, z + 62, True, 6)
    elif kind == 2:
        m.box(METAL, x - 22, y - 130, z + 14, x + 22, y + 130, z + 56, True, 3)
        m.box(METAL, x - 28, y - 134, z, x + 28, y - 92, z + 74, True, 3)
        if m.level == 0:
            for i in range(4):
                m.box(IRON, x - 25, y - 78 + i * 56, z + 11, x + 25, y - 73 + i * 56, z + 59, True)
    else:
        k = 12 if m.level == 0 else 8
        ring = [(x + 70 * math.cos(2 * math.pi / k * i), y + 70 * math.sin(2 * math.pi / k * i)) for i in range(k)]
        for a in (-45, 45):
            m.box(IRON, x + a - 6, y - 50, z, x + a + 6, y + 50, z + 40)
        m.prism(WHITE, ring, z + 40, z + 175, True, 8)


def antenna(m, x, y, z, h=230):
    if m.level == 2:
        return
    m.box(METAL, x - 2, y - 2, z, x + 2, y + 2, z + h)
    if m.level == 0:
        for i in range(4):
            k = 46 - i * 8
            m.box(METAL, x - k, y - 1, z + h - 12 - i * 22, x + k, y + 1, z + h - 9 - i * 22, True)


def stairhead(m, x, y, z, w, d, h, wall, roof=STONE):
    box = (x - w / 2, y - d / 2, x + w / 2, y + d / 2)
    front = Side(m, box, "F")
    front.wall(wall, z, z + h)
    front.block(METAL, w / 2 - 45, z, w / 2 + 45, z + 205, 0, 4, c=1.5)
    for s in "RBL":
        Side(m, box, s).wall(wall, z, z + h)
    m.sweep(roof, box, [(0, z + h - 4), (14, z + h), (14, z + h + 12)])
    e = 14
    m.poly(roof, (box[0] - e, box[1] - e, z + h + 12), (box[2] + e, box[1] - e, z + h + 12), (box[2] + e, box[3] + e, z + h + 12), (box[0] - e, box[3] + e, z + h + 12))


def spread(width, count, margin=0):
    """Centres of equal bays."""
    step = (width - 2 * margin) / count
    return [margin + step * (i + .5) for i in range(count)]


def sides_life(made, z0, z1, floors, level=310, units=(1,), columns=3, margin=60):
    """Pipes on the corners and a few units, so blank sides are not blank."""
    for s in "RL":
        if s in made:
            made[s].pipe(26, 0, z1 - 30)
            made[s].pipe(made[s].width - 26, 60, z1 - 30)
    for i in units:
        if "B" in made:
            w = made["B"].width
            step = (w - 2 * margin) / columns
            made["B"].unit(margin + step * (1 + i % 2 if columns > 2 else 1), z0 + level * i - 150)


# ---------------------------------------------------------------- houses
def porto(m, w, d, floors, wall, wood, bays=2, ground="shop", roof="hip", tile="Roof:tile", dormers=1, balconies="middle", shutter=False, sign=None, low=0):
    """Tall narrow house of the old quarter: granite surrounds, iron balconies, tiled roof with a dormer."""
    box = (-w / 2, -d / 2, w / 2, d / 2)
    g, f = 340, 310
    top = g + floors * f
    centres = spread(w, bays, 46)
    def front(s):
        holes = []
        if ground == "shop":
            holes.append(s.shop(w / 2, w - 150, 262, wood, sign=wood if sign is None else sign, awning=None if low == 2 else "Flat:salmon"))
        elif ground == "door":
            k = 0
            holes.append(s.door(centres[k], 118, 248, wood, 0))
            for c in centres[1:]:
                holes.append(s.window(c, 92, 104, 160, wall, grille=True))
        else:
            holes.append(s.garage(w * .62, w * .5, 235, wood))
            holes.append(s.door(w * .2, 100, 235, wood, pair=False))
        for i in range(floors):
            z = g + i * f
            for j, c in enumerate(centres):
                full = balconies == "all" or (balconies == "middle" and i == 0) or (balconies == "one" and i == 0 and j == len(centres) // 2)
                if full:
                    holes.append(s.window(c, z + 12, 108, 232, wall, (2, 3), french=True, hood=i == 0))
                    if balconies != "middle":
                        s.balcony(c, z + 6, 172)
                else:
                    holes.append(s.window(c, z + 78, 104, 164, wall, (2, 2), shutters=wood if shutter else None))
            if balconies == "middle" and i == 0:
                s.balcony(w / 2, z + 6, w - 60)
        return holes
    def back(s):
        holes = [s.door(centres[0], 96, 215, wood, pair=False, stone=False)]
        holes += [s.window(c, 95, 96, 120, wall, stone=False, grille=True) for c in centres[1:]]
        return holes + [s.window(c, g + i * f + 85, 100, 145, wall, stone=False) for i in range(floors) for c in centres]
    def flank(s):
        return [s.window(s.width * .5, g + i * f + 100, 70, 110, wall, (1, 2), stone=False) for i in range(floors)]
    made = block(m, box, 0, top, wall, {"F": front, "B": back, "R": flank, "L": flank})
    plinth(m, box, 50, sides="RBL")
    belt(m, box, g - 14)
    if floors > 1:
        belt(m, box, g + (floors - 1) * f + 2, 12, 6, sides="F")
    made["F"].quoins(56 if ground != "shop" else 0, top)
    m.solid(box[0], box[1], 0, box[2], box[3], top + 12)
    made["R"].corner(STONE, 0, top, 30, 6, False)
    cornice(m, box, top - 30, 34)
    sides_life(made, g, top, floors, f, range(1, floors + 1), bays, 46)
    made["F"].lamp(30, 290)
    if roof == "hip":
        peak, k = hip(m, box, top + 12, tile)
    else:
        peak, k = gable(m, box, top + 12, wall, tile, along="x" if roof == "side" else "y")
    slope = top + 24 + 42 * k
    for x in {0: [], 1: [0], 2: [-w * .24, w * .24]}[dormers]:
        y = -d / 2 + 55
        dormer(m, x, y, slope + 55 * k - 6, 150, 150, wall, tile, 260)
    chimney(m, w * .3, d * .12, top + 60, peak + 45, wall)
    if m.level == 0:
        chimney(m, -w * .28, d * .28, top + 40, peak + 15, wall, 46, 46)
    antenna(m, -w * .1, d * .2, peak - 60)


def villa(m, w, d, floors, wall, wood, tile="Roof:tile", porch=True, bay=True):
    """Wider house: a projecting volume with its own gable beside the entrance, shutters, porch and side chimney."""
    box = (-w / 2, -d / 2 + (70 if bay else 0), w / 2, d / 2)
    g, f = 336, 310
    top = g + (floors - 1) * f
    b = (-w / 2 + 30, -d / 2, -w / 2 + 30 + w * .44, -d / 2 + 90)
    right = [w * .62, w * .84] if w > 860 else [w * .74]
    def front(s):
        holes = [s.door(right[0], 112, 238, wood, 32 if not porch else 0)]
        holes += [s.window(c, 95, 112, 140, wall, shutters=wood if len(right) == 1 else None) for c in right[1:]]
        for i in range(1, floors):
            holes += [s.window(c, g + (i - 1) * f + 85, 104, 150, wall, shutters=None) for c in right]
        return holes
    def rest(n):
        def draw(s):
            holes = []
            for i in range(floors):
                z = 95 if i == 0 else g + (i - 1) * f + 85
                holes += [s.window(c, z, 104, 140, wall, shutters=wood if n < 3 else None, stone=False) for c in spread(s.width, n, 60)]
            return holes
        return draw
    m.solid(box[0], box[1], 0, box[2], box[3], top + 12)
    made = block(m, box, 0, top, wall, {"F": front, "B": rest(3), "R": rest(2), "L": rest(2)})
    plinth(m, box, 52)
    if floors > 1:
        belt(m, box, g - 12, 14, 7)
    for s in "FB":
        made[s].quoins(56, top)
    cornice(m, box, top - 30, 26)
    peak, k = hip(m, box, top + 12, tile, 25)
    if bay:
        def face(s):
            c = s.width / 2
            holes = [s.window(c, 88, s.width - 130, 155, wall, (3, 2), hood=True)]
            for i in range(1, floors):
                z = g + (i - 1) * f
                holes.append(s.window(c, z + 12, 150, 228, wall, (2, 3), french=True))
                s.balcony(c, z + 6, s.width - 60, 62)
            return holes
        m.solid(b[0], b[1], 0, b[2], b[3], top + 12)
        front_bay = block(m, b, 0, top, wall, {"F": face}, "FRL")
        plinth(m, b, 52, sides="FRL")
        front_bay["F"].quoins(56, top)
        cornice(m, b, top - 30, 24, sides="FRL")
        gable(m, (b[0], b[1], b[2], b[3] + 260), top + 12, wall, tile, 30, 26)
        if m.level == 0:
            face = Side(m, b, "F")
            c, z = face.width / 2, top + 62
            face.ring(STONE, (c - 26, z, c + 26, z + 44), (c - 18, z + 7, c + 18, z + 37), 5)
            face.quad(IRON, c - 18, z + 7, c + 18, z + 37, 2)
    if porch:
        x = -w / 2 + right[0]
        y = box[1]
        for s in (-88, 88):
            m.box(STONE, x + s - 14, y - 118, 0, x + s + 14, y - 90, 34, c=2)
            m.box(TRIM, x + s - 9, y - 113, 34, x + s + 9, y - 95, 262, c=2)
            m.solid(x + s - 14, y - 118, 0, x + s + 14, y - 90, 262)
        a = (x - 118, y - 138, x + 118, y)
        lo, hi = 262, 330
        m.poly(tile, (a[0], a[1], lo), (a[2], a[1], lo), (a[2], a[3], hi), (a[0], a[3], hi))
        m.poly(TRIM, (a[0], a[3], hi - 14), (a[2], a[3], hi - 14), (a[2], a[1], lo - 14), (a[0], a[1], lo - 14))
        m.poly(TRIM, (a[0], a[1], lo - 14), (a[2], a[1], lo - 14), (a[2], a[1], lo), (a[0], a[1], lo))
        for e, s in ((a[0], 1), (a[2], -1)):
            p = [(e, a[3], hi - 14), (e, a[1], lo - 14), (e, a[1], lo), (e, a[3], hi)]
            m.poly(TRIM, *(p if s > 0 else p[::-1]))
        m.box(STONE, x - 110, y - 125, 0, x + 110, y, 8, c=2)
        m.solid(x - 110, y - 125, 0, x + 110, y, 8)
    sides_life(made, g, top, floors, f, range(1, floors))
    chimney(m, w * .34, d * .1, top + 40, peak + 50, wall)
    antenna(m, 0, d * .15, peak - 40)


def flats(m, w, d, floors, wall, wood, bays=4, body=None, roof="flat", second=TRIM, top_back=True, balconies="stack", corner=False, sign=None, awn="Flat:salmon"):
    """City block: shops below, a projecting centre, vertical piers, stacked balconies and a set back top."""
    y0 = -d / 2 + 55
    box = (-w / 2, y0, w / 2, d / 2)
    g, f = 360, 310
    top = g + floors * f
    wide = w * (.44 if bays >= 4 else .5)
    mid = (-wide / 2, -d / 2, wide / 2, y0)
    side = (w - wide) / 2
    n = max(1, round(side / 330))
    lefts = [c for c in spread(side, n, 30)]
    rights = [w - c for c in lefts]
    def front(s):
        holes = [s.shop(side / 2, side - 90, 268, wood, sign=sign or wood, awning=awn), s.shop(w - side / 2, side - 90, 268, wood, sign=sign or wood, awning=awn)]
        for i in range(floors):
            for c in lefts + rights:
                z = g + i * f
                if balconies == "stack":
                    holes.append(s.window(c, z + 14, 140, 228, wall, (2, 3), french=True))
                    s.balcony(c, z + 6, min(230, side / n - 26), 78, second if (i + 1) % 2 == 0 and bays > 4 else None)
                else:
                    holes.append(s.window(c, z + 82, 150, 150, wall, (2, 2)))
        return holes
    def centre(s):
        k = max(2, round(wide / 230))
        holes = [s.door(s.width / 2, 170, 262, wood, 0, 50)]
        for i in range(floors):
            holes += [s.window(c, g + i * f + 60, 128, 190, second, (2, 3), sill=False) for c in spread(s.width, k, 40)]
        for i in range(k + 1):
            c = 40 + (s.width - 80) * i / k
            s.block(STONE, c - 13, g + 6, c + 13, top + 20, 0, 16, caps=True, c=3)
        for i in range(floors):
            if m.level < 2:
                for c in spread(s.width, k, 40):
                    s.ring(second, (c - 64, g + i * f + 252 - f + 24, c + 64, g + i * f + 36), (c - 58, g + i * f + 258 - f + 24, c + 58, g + i * f + 30), 0, -5) if i else None
        return holes
    def rest(s):
        k = max(2, round(s.width / 360))
        holes = [s.window(c, g + i * f + 90, 120, 140, wall, stone=False) for i in range(floors) for c in spread(s.width, k, 60)]
        if s.name == "B":
            holes += [s.garage(s.width * .3, 260, 250), s.door(s.width * .7, 100, 220, METAL, stone=False, pair=False)]
        for i in range(floors):
            if m.level < 2:
                s.block(STONE, 40, g + i * f + 236, s.width - 40, g + i * f + 246, 0, 26, c=2)
        return holes
    made = block(m, box, 0, top, wall, {"F": front, "B": rest, "R": rest, "L": rest})
    block(m, mid, 0, top + 70, second, {"F": centre}, "FRL")
    m.solid(box[0], box[1], 0, box[2], box[3], top + 20)
    m.solid(mid[0], mid[1], 0, mid[2], mid[3] + 60, top + (148 if roof == "flat" else 70))
    plinth(m, box, 60, sides="RBL")
    plinth(m, mid, 60, sides="RL")
    belt(m, box, g - 18, 24, 12)
    belt(m, mid, g - 18, 24, 12, sides="FRL")
    for s in "FB":
        made[s].corner(second, g, top, 44, 8)
    sides_life(made, g, top, floors, f, range(1, floors + 1), max(2, round(w / 360)))
    made["B"].pipe(made["B"].width * .5, 0, top)
    if roof == "flat":
        cornice(m, box, top - 24, 26)
        parapet(m, box, top + 18, 70, wall)
        head = (mid[0], mid[1], mid[2], mid[3] + 60)
        m.sweep(second, head, [(0, top + 60), (0, top + 128)])
        m.sweep(STONE, head, [(0, top + 128), (12, top + 134), (12, top + 148)])
        m.poly(STONE, (head[0] - 12, head[1] - 12, top + 148), (head[2] + 12, head[1] - 12, top + 148), (head[2] + 12, head[3] + 12, top + 148), (head[0] - 12, head[3] + 12, top + 148))
        z = top + 22
        if top_back:
            b = (-w * .32, -d * .16, w * .3, d * .36)
            def pent(s):
                return [s.window(c, z + 25, 170, 205, second, (2, 2), stone=False, french=True) for c in spread(s.width, max(1, round(s.width / 260)), 30)]
            block(m, b, z, z + 290, second, {"F": pent, "R": pent, "L": pent})
            m.sweep(STONE, b, [(0, z + 282), (46, z + 286), (46, z + 304)])
            m.poly(STONE, (b[0] - 46, b[1] - 46, z + 304), (b[2] + 46, b[1] - 46, z + 304), (b[2] + 46, b[3] + 46, z + 304), (b[0] - 46, b[3] + 46, z + 304))
            z2 = z + 304
            m.solid(b[0], b[1], z, b[2], b[3], z2)
            vent(m, b[0] + 120, d * .15, z2, 0)
            vent(m, b[2] - 130, d * .1, z2, 3)
            antenna(m, 0, d * .2, z2)
        vent(m, w * .4, d * .1, z, 2)
        vent(m, -w * .42, d * .3, z, 1)
        vent(m, w * .4, -d * .25, z, 0)
    else:
        cornice(m, box, top - 24, 30)
        peak, k = hip(m, box, top + 18, roof, 20, 46)
        gable(m, (mid[0], mid[1], mid[2], mid[3] + 230), top + 70, second, roof, 22, 24)
        chimney(m, w * .3, d * .1, top + 40, peak + 40, wall)
        chimney(m, -w * .3, d * .1, top + 40, peak + 40, wall)
        antenna(m, w * .05, d * .2, peak - 40)


def passage(m, w, d, side, wall, wood, floors=1, tile="Roof:tile"):
    """Two houses joined by an arch over a street. side is the width of each house."""
    g = 446
    for k in (-1, 1):
        box = (-w / 2, -d / 2, -w / 2 + side, d / 2) if k < 0 else (w / 2 - side, -d / 2, w / 2, d / 2)
        def front(s):
            return [s.shop(s.width / 2, s.width - 130, 262, wood, sign=wood, awning="Flat:salmon")]
        def back(s):
            return [s.window(c, 110, 110, 150, wall, grille=True) for c in spread(s.width, 2, 50)]
        def flank(s):
            return [s.window(c, 110, 100, 160, wall, stone=False) for c in spread(s.width, 3, 120)]
        made = block(m, box, 0, g, wall, {"F": front, "B": back, "R": flank, "L": flank})
        m.solid(box[0], box[1], 0, box[2], box[3], g)
        plinth(m, box, 50, sides="RBL")
        made["F"].quoins(0, g)
        made["B"].quoins(56, g)
    box = (-w / 2, -d / 2, w / 2, d / 2)
    a, b = -w / 2 + side, w / 2 - side
    r = (b - a) / 2
    n = 10 if m.level == 0 else 6 if m.level == 1 else 4
    rise = min(r * .55, 130)
    arc = [(a + (b - a) * i / n, g - rise + rise * math.sin(math.pi * i / n)) for i in range(n + 1)]
    for y, s in ((-d / 2, 1), (d / 2, -1)):
        for p, q in zip(arc, arc[1:]):
            f = [(p[0], y, p[1]), (q[0], y, q[1]), (q[0], y, g), (p[0], y, g)]
            m.poly(wall, *(f if s > 0 else f[::-1]))
            if m.level < 2:
                o = y - 8 * s
                e = [(p[0], o, p[1]), (q[0], o, q[1]), (q[0], o, q[1] + 26), (p[0], o, p[1] + 26)]
                m.poly(STONE, *(e if s > 0 else e[::-1]))
                t = [(p[0], o, p[1] + 26), (q[0], o, q[1] + 26), (q[0], y, q[1] + 26), (p[0], y, p[1] + 26)]
                m.poly(STONE, *(t if s > 0 else t[::-1]))
                t = [(q[0], o, q[1]), (p[0], o, p[1]), (p[0], y, p[1]), (q[0], y, q[1])]
                m.poly(STONE, *(t if s > 0 else t[::-1]))
    for p, q in zip(arc, arc[1:]):
        m.poly(TRIM, (p[0], d / 2, p[1]), (q[0], d / 2, q[1]), (q[0], -d / 2, q[1]), (p[0], -d / 2, p[1]))
    top = g + floors * 310
    def upper(s):
        k = round(s.width / 270)
        holes = []
        for i in range(floors):
            z = g + i * 310
            for j, c in enumerate(spread(s.width, k, 40)):
                full = s.name == "F" and j in (k // 2, (k - 1) // 2)
                holes.append(s.window(c, z + (12 if full else 80), 108, 228 if full else 160, wall, (2, 3 if full else 2), french=full, hood=s.name == "F"))
            if s.name == "F":
                s.balcony(s.width / 2, z + 6, 2 * s.width / k - 30 if k % 2 == 0 else s.width / k - 20, 70)
        return holes
    made = block(m, box, g, top, wall, {s: upper for s in "FBRL"})
    m.solid(box[0], box[1], g, box[2], box[3], top + 12)
    belt(m, box, g - 6, 20, 11)
    for s in "FB":
        made[s].quoins(g + 16, top)
    cornice(m, box, top - 30, 32)
    peak, _ = hip(m, box, top + 12, tile, 21)
    made["R"].pipe(26, g - 440, top - 30)
    made["L"].pipe(26, g - 440, top - 30)
    chimney(m, w * .3, 0, top + 40, peak + 40, wall)
    chimney(m, -w * .3, d * .1, top + 40, peak + 30, wall)


def tower(m, w, d, wall, second, floors=7):
    """Apartment tower on a shop base: recessed balcony bays between full height piers."""
    base = (-w / 2, -d / 2, w / 2, d / 2)
    g = 426
    def shops(s):
        k = 2 if s.name in "RL" else 3
        return [s.shop(c, s.width / k - 110, 290, IRON, sign="Flat:petrol", awning=None) for c in spread(s.width, k, 30)]
    m.solid(base[0], base[1], 0, base[2], base[3], g + 20)
    made = block(m, base, 0, g, wall, {"F": shops, "R": shops, "L": shops})
    for s in "FRL":
        made[s].corner(STONE, 0, g, 40, 10)
    cornice(m, base, g - 26, 40)
    parapet(m, base, g + 16, 80, wall, floor="Stone:granite")
    bw, bd = 1690 / 2, 1135
    y0 = 103 - bd / 2
    box = (-bw, y0, bw, y0 + bd)
    top = g + 16 + floors * 310
    def main(s):
        holes, k = [], 5 if s.name in "FB" else 3
        for i in range(floors):
            z = g + 16 + i * 310
            for j, c in enumerate(spread(s.width, k, 50)):
                if s.name in "FB" and j in (1, 3):
                    holes.append(s.window(c, z + 14, 230, 236, second, (3, 1), depth=34, stone=False, french=True, frame=IRON))
                    s.balcony(c, z + 6, 286, 105, second)
                else:
                    holes.append(s.window(c, z + 86, 150, 156, wall, (2, 1), depth=26, stone=False, frame=IRON))
        if m.level < 2:
            for i in range(k + 1):
                c = min(max(50 + (s.width - 100) * i / k, 22), s.width - 22)
                s.block(second, c - 22, g + 16, c + 22, top + 30, 0, 24, c=4)
        return holes
    block(m, box, g + 16, top, wall, {s: main for s in SIDES})
    m.solid(box[0], box[1], g + 16, box[2], box[3], top + 30)
    m.sweep(STONE, box, [(0, top - 10), (34, top), (34, top + 26), (0, top + 26)])
    parapet(m, box, top + 26, 95, second)
    z = top + 30
    b = (-420, 0, 260, 460)
    def lift(s):
        return [s.window(c, z + 130, 120, 90, second, (2, 1), stone=False) for c in spread(s.width, 3, 60)] if s.name == "F" else []
    block(m, b, z, z + 330, second, {"F": lift})
    m.solid(b[0], b[1], z, b[2], b[3], z + 346)
    m.sweep(STONE, b, [(0, z + 322), (24, z + 328), (24, z + 346)])
    m.poly(STONE, (b[0] - 24, b[1] - 24, z + 346), (b[2] + 24, b[1] - 24, z + 346), (b[2] + 24, b[3] + 24, z + 346), (b[0] - 24, b[3] + 24, z + 346))
    vent(m, 520, 200, z, 3); vent(m, 560, -200, z, 0); vent(m, -600, -100, z, 2); vent(m, -300, 200, z + 346, 0)
    antenna(m, 100, 250, z + 346, 520)


def workshop(m, w, d, wall, roof="Roof:garage"):
    box = (-w / 2, -d / 2, w / 2, d / 2)
    top = 560
    def front(s):
        holes = [s.garage(c, 380, 330, "Flat:azul") for c in (s.width * .27, s.width * .73)]
        holes.append(s.door(s.width / 2, 110, 235, "Flat:azul", pair=False))
        holes += [s.window(c, 400, 300, 110, wall, (4, 2), stone=False, frame=IRON) for c in (s.width * .27, s.width * .73)]
        return holes
    def flank(s):
        return [s.window(c, 330, 230, 150, wall, (4, 3), stone=False, frame=IRON) for c in spread(s.width, 4, 60)]
    m.solid(box[0], box[1], 0, box[2], box[3], top)
    made = block(m, box, 0, top, wall, {"F": front, "B": flank, "R": flank, "L": flank})
    plinth(m, box, 70, "Brick:shade")
    for s, k in (("F", 3), ("B", 5), ("R", 5), ("L", 5)):
        side = made[s]
        for i in range(k):
            c = min(max(side.width * i / (k - 1), 24), side.width - 24)
            if s == "F" and i == 1:
                continue
            side.block("Brick:shade", c - 24, 70, c + 24, top, 0, 16, c=3)
    belt(m, box, top - 24, 24, 18)
    peak, _ = gable(m, box, top, wall, roof, 17, 40)
    front = made["F"]
    front.block("Flat:azul", w / 2 - 330, top + 20, w / 2 + 330, top + 110, 0, 14, c=4)
    front.block(TRIM, w / 2 - 310, top + 34, w / 2 + 310, top + 96, 14, 16)
    if m.level < 2:
        k = 4
        for i in range(k):
            y = -d / 2 + d * (i + .5) / k
            m.box(METAL, -45, y - 60, peak - 30, 45, y + 60, peak + 46, True, 8)
    made["R"].unit(400, 210); made["L"].unit(700, 210)
    sides_life(made, 300, top, 1, units=())
    made["F"].lamp(w * .5 - 90, 285); made["F"].lamp(w * .5 + 90, 285)


def restaurant(m, w, d, wall, wood):
    box = (-w / 2, -263, w / 2, d / 2)
    g, top = 330, 470
    def front(s):
        return [s.shop(c, s.width / 2 - 120, 270, wood, awning="Flat:mint") for c in spread(s.width, 2, 40)]
    def rest(s):
        return [s.window(c, 100, 150, 150, wall, (3, 2)) for c in spread(s.width, 3, 60)]
    m.solid(box[0], box[1], 0, box[2], box[3], top + 20)
    made = block(m, box, 0, top, wall, {"F": front, "B": rest, "R": rest, "L": rest})
    plinth(m, box, 56, sides="RBL")
    for s in "FB":
        made[s].corner(STONE, 0, top, 42, 10)
    made["F"].block("Flat:petrol", w * .2, 335, w * .8, 430, 0, 16, c=5)
    made["F"].block(TRIM, w * .2 + 14, 348, w * .8 - 14, 417, 16, 18)
    cornice(m, box, top - 26, 36)
    parapet(m, box, top + 16, 70, wall)
    m.sweep(wall, (-w * .24, -263, w * .24, -225), [(0, top + 40), (0, top + 150)])
    m.box(STONE, -w * .24 - 10, -273, top + 150, w * .24 + 10, -215, top + 166, True, 3)
    # Terrace over the pavement with a rail, two steps and planters
    y = -d / 2 + 20
    m.box("Stone:sand", -w / 2, y, 0, w / 2, -263, 16)
    m.solid(-w / 2, y, 0, w / 2, -263, 16)
    for k in (-1, 1):
        a, b = sorted((k * 120, k * (w / 2 - 6)))
        m.box(TRIM, a, y + 4, 16, b, y + 34, 74, c=2)
        m.solid(a, y + 4, 16, b, y + 34, 104)
        m.box("Flat:leaf", a + 6, y + 8, 74, b - 6, y + 30, 104, c=8)
    z = top + 22
    vent(m, w * .3, 150, z, 2); vent(m, -w * .28, 200, z, 0); vent(m, 0, 350, z, 1)
    sides_life(made, g, top, 1, units=())


def civic(m, w, d, wall, bays, floors, mark, ground=314, side=900):
    """Police or jewellery hall: base with a deep entrance, columns the whole height and a heavy attic."""
    box = (-w / 2, -d / 2, w / 2, d / 2)
    g, f = ground, 310
    top = g + floors * f
    gate = w - 2 * side
    porch = 240
    # Ground floor: two wings and a deep entrance between them
    for k in (-1, 1):
        b = (-w / 2, -d / 2, -w / 2 + side, d / 2) if k < 0 else (w / 2 - side, -d / 2, w / 2, d / 2)
        n = max(1, round(side / 300))
        m.solid(b[0], b[1], 0, b[2], b[3], g)
        made = block(m, b, 0, g, "Stone:granite", {"F": lambda s: [s.window(c, 80, 150, 175, STONE, (2, 2), stone=False, grille=True) for c in spread(s.width, n, 40)],
                                                   ("L" if k < 0 else "R"): lambda s: [s.window(c, 90, 130, 160, STONE, stone=False) for c in spread(s.width, 3, 80)]})
        plinth(m, b, 56)
    m.solid(-gate / 2, -d / 2 + porch, 0, gate / 2, d / 2, g)
    core = (-gate / 2, -d / 2 + porch, gate / 2, d / 2)
    Side(m, core, "B").wall("Stone:granite", 0, g)
    plinth(m, core, 56, sides="B")
    inner = Side(m, core, "F")
    inner.wall(wall, 0, g, [inner.shop(gate / 2, gate - 60, 270, IRON, 180)])
    m.poly(TRIM, (-gate / 2, -d / 2 + porch, g), (gate / 2, -d / 2 + porch, g), (gate / 2, -d / 2, g), (-gate / 2, -d / 2, g))
    k = max(2, round(gate / 260))
    for i in range(k + 1):
        x = -gate / 2 + 40 + (gate - 80) * i / k
        if abs(x) < 80:
            continue
        sides = 12 if m.level == 0 else 6
        ring = [(x + 24 * math.cos(2 * math.pi / sides * j), -d / 2 + 40 + 24 * math.sin(2 * math.pi / sides * j)) for j in range(sides)]
        m.prism(TRIM, ring, 0, g)
        m.solid(x - 24, -d / 2 + 16, 0, x + 24, -d / 2 + 64, g)
        m.box(STONE, x - 32, -d / 2 + 8, 0, x + 32, -d / 2 + 72, 24, c=3)
        m.box(STONE, x - 32, -d / 2 + 8, g - 22, x + 32, -d / 2 + 72, g, True)
    def upper(s):
        n = bays if s.name in "FB" else max(3, round(s.width / 320))
        holes = [s.window(c, g + i * f + 55, 140, 205, wall, (2, 3), hood=i == 0, sill=True) for i in range(floors) for c in spread(s.width, n, 40)]
        if m.level < 2:
            for i in range(n + 1):
                c = min(max(40 + (s.width - 80) * i / n, 24), s.width - 24)
                s.block(TRIM, c - 20, g + 14, c + 20, top, 0, 20, c=4)
        return holes
    made = block(m, box, g, top, wall, {s: upper for s in SIDES})
    m.solid(box[0], box[1], g, box[2], box[3], top + 26)
    belt(m, box, g - 10, 26, 24)
    cornice(m, box, top - 20, 48)
    parapet(m, box, top + 22, 85, wall)
    # Raised centre with the sign
    c = min(w * .36, 760) / 2
    m.box(wall, -c, -d / 2 - 14, top + 20, c, -d / 2 + 40, top + 190)
    m.box(STONE, -c - 14, -d / 2 - 26, top + 190, c + 14, -d / 2 + 50, top + 208, True, 4)
    m.box(mark, -c + 40, -d / 2 - 22, top + 70, c - 40, -d / 2 - 14, top + 160, True, 3)
    z = top + 26
    vent(m, w * .3, 100, z, 0); vent(m, w * .38, 250, z, 0); vent(m, -w * .3, 0, z, 2); vent(m, -w * .1, 300, z, 3)
    stairhead(m, w * .12, d * .22, z, 340, 300, 270, wall)
    antenna(m, w * .12, d * .22, z + 282, 420)
    sides_life(made, g, top, floors, f, ())


# ---------------------------------------------------------------- dress of the rooms that open
def skirt(m, w, d, h, door, back, wall, wood, sides=SIDES, inset=20):
    """Relief on the outside of a room: plinth, corners, door and window surrounds. The room keeps its own walls."""
    box = (-w / 2, -d / 2, w / 2, d / 2)
    head = min(h - 20, 340 if door > 300 else 240)
    for s in sides:
        side = Side(m, box, s)
        gap = door if s == "F" else back if s == "B" else 0
        c = side.width / 2
        runs = [(0, c - gap / 2 - 16), (c + gap / 2 + 16, side.width)] if gap else [(0, side.width)]
        for a, b in runs:
            side.block(STONE, a, 0, b, 50, 0, 7, c=2)
        if s in "FB":
            side.quoins(52, h)
        if gap:
            for a, b in ((c - gap / 2 - 18, c - gap / 2), (c + gap / 2, c + gap / 2 + 18)):
                side.block(STONE, a, 0, b, head + 18, 0, 8, c=2)
            side.block(STONE, c - gap / 2, head, c + gap / 2, head + 18, 0, 8, ends=False)
            if gap < 180:
                side.block(STONE, c - 12, head - 2, c + 12, head + 28, 8, 14, c=3)
        half = c - gap / 2
        if s == "F" and half >= 260:
            for q in (-1, 1):
                k = c + q * (gap / 2 + (c - inset - gap / 2) / 2)
                hole = (k - 70, 110, k + 70, 215)
                side.ring(STONE, (hole[0] - 15, 95, hole[2] + 15, 230), (hole[0] - 14, 96, hole[2] + 14, 229), 0, 5)
                side.ring(STONE, (hole[0] - 15, 95, hole[2] + 15, 230), hole, 5)
                side.block(STONE, hole[0] - 22, 93, hole[2] + 22, 107, 5, 17, c=2)
                side.block(STONE, hole[0] - 20, 230, hole[2] + 20, 239, 0, 18, c=2)
        elif s in "RL" and m.level < 2:
            for k in spread(side.width, 2, 80):
                a = (k - 55, 100, k + 55, 225)
                side.ring(STONE, (a[0] - 12, 88, a[2] + 12, 237), a, 5)
                side.ring(STONE, a, a, 5, 1)
                side.quad(wood, *a, 1.5)
                side.block(STONE, a[0] - 18, 86, a[2] + 18, 99, 0, 15, c=2)
                for i in range(1, 9):
                    z = 100 + 125 * i / 9
                    side.block(wood, a[0] + 5, z - 5, a[2] - 5, z + 4, 1, 5, ends=False) if m.level == 0 else None
            side.pipe(26, 50, h)


def terrace(m, w, d, h, door, wall, wood):
    """The flat with an open roof: relief on the three sides free of the stairs."""
    skirt(m, w, d, h, door, 0, wall, wood, sides="FRB")
    box = (-w / 2, -d / 2, w / 2, d / 2)
    m.sweep(STONE, box, [(0, h - 18), (6, h - 18), (14, h - 6), (24, h), (24, h + 12), (0, h + 12)], "FRB")
    s = Side(m, box, "F")
    s.awning(w / 2 - 100, w / 2 + 100, 296, "Flat:petrol", 90, 34)


def over(m, w, d, room, floors, wall, wood, door, back, tile="Roof:tile", bays=3, style="house", awning=None, name=False):
    box = (-w / 2, -d / 2, w / 2, d / 2)
    # The warehouse door is on the long axis, where the side walls do not shorten the front
    skirt(m, w, d, room, door, back, wall, wood, inset=0 if style == "store" else 20)
    base = room + 20
    if floors:
        belt(m, box, base - 22, 24, 11)
    else:
        # The sign of the drive-in hangs right under the roof
        m.sweep(wall, box, [(0, base), (0, base + 30)])
    top = base + floors * 310
    if floors:
        m.solid(box[0], box[1], base, box[2], box[3], top + 12)
        def front(s):
            holes, cs = [], spread(s.width, bays, 40)
            for i in range(floors):
                z = base + i * 310
                for j, c in enumerate(cs):
                    full = style == "house" and i == 0 and j == bays // 2
                    # Room for the sign over the door of a shop
                    lift = 26 if name and i == 0 else 0
                    holes.append(s.window(c, z + (12 if full else 80 + lift), 108, 230 if full else 160 - lift, wall, (2, 3 if full else 2), french=full, hood=full, shutters=wood if style == "house" and not full else None))
                    if full:
                        s.balcony(c, z + 6, 190, 72)
            return holes
        def rest(s):
            return [s.window(c, base + i * 310 + 85, 100, 145, wall, stone=False) for i in range(floors) for c in spread(s.width, 3 if s.name == "B" else 2, 60)]
        made = block(m, box, base, top, wall, {"F": front, "B": rest, "R": rest, "L": rest})
        for s in "FB":
            made[s].quoins(base + 4, top)
        sides_life(made, base, top, floors, 310, range(1, floors + 1))
    if awning:
        s = Side(m, box, "F")
        head = min(room - 20, 340 if door > 300 else 240)
        s.awning(w / 2 - door / 2 - 20, w / 2 + door / 2 + 20, head + 62, awning, 110, 44)
        s.lamp(w / 2 - door / 2 - 60, head + 40)
        s.lamp(w / 2 + door / 2 + 60, head + 40)
    cornice(m, box, top - 30 if floors else top + 10, 32)
    z = top + (12 if floors else 52)
    if tile:
        peak, k = hip(m, box, z, tile, 23 if style != "store" else 16)
        chimney(m, w * .3, d * .12, z + 30, peak + 45, wall)
        antenna(m, -w * .12, d * .1, peak - 50)
        if style == "house" and floors:
            dormer(m, 0, -d / 2 + 60, z + 12 + (60 + 42) * math.tan(math.radians(23)) - 6, 150, 150, wall, tile, 240)
        if style == "store":
            for y in (-d * .25, d * .05, d * .3):
                m.box(METAL, -40, y - 45, peak - 26, 40, y + 45, peak + 40, True, 8)
    else:
        parapet(m, box, z, 78, wall)
        stairhead(m, w * .18, d * .15, z + 4, 330, 300, 250, wall)
        vent(m, -w * .28, d * .2, z + 4, 0); vent(m, -w * .3, -d * .15, z + 4, 1); vent(m, w * .38, -d * .1, z + 4, 2)
        antenna(m, w * .18, d * .15, z + 262, 260)


PETROL, PINE, SHADE, AZUL = "Flat:petrol", "Flat:pine", "Flat:shade", "Flat:azul"
TYPES = {
    "OverTerrace": lambda m: terrace(m, 1200, 900, 300, 130, "Wall:ivory", PETROL),
    "HouseSlim": lambda m: porto(m, 631, 1006, 2, "Wall:pink", PETROL, 2, "shop", tile="Roof:shade", dormers=1, balconies="middle", low=2),
    "HouseNarrow": lambda m: porto(m, 712, 1036, 2, "Wall:sky", SHADE, 3, "shop", tile="Roof:terracotta", dormers=1, balconies="all"),
    "HouseDeep": lambda m: porto(m, 799, 1246, 2, "Wall:azure", PINE, 3, "door", tile="Roof:tile", dormers=2, balconies="one"),
    "HouseLow": lambda m: villa(m, 882, 1070, 1, "Wall:ivory", AZUL, "Roof:shade"),
    "HouseWide": lambda m: villa(m, 1006, 1084, 2, "Wall:pearl", PINE, "Roof:tile"),
    "BlockSlim": lambda m: flats(m, 1226, 1400, 3, "Wall:ivory", PETROL, 3, balconies="plain", second="Wall:oat"),
    "BlockWide": lambda m: flats(m, 1984, 1216, 4, "Wall:mint", IRON, 5, second="Wall:cloud"),
    "BlockLow": lambda m: flats(m, 1946, 1312, 2, "Wall:sand", SHADE, 4, roof="Roof:tile", second="Wall:ivory"),
    "BlockCorner": lambda m: flats(m, 1428, 1452, 4, "Wall:rose", IRON, 3, second="Wall:pearl"),
    "Passage": lambda m: passage(m, 1610, 1223, 585, "Wall:oat", PINE, 2),
    "PassageLow": lambda m: passage(m, 1798, 1250, 679, "Wall:sky", SHADE, 1, "Roof:terracotta"),
    "Tower": lambda m: tower(m, 1832, 1720, "Wall:sky", "Wall:cloud"),
    "Workshop": lambda m: workshop(m, 1853, 1424, "Wall:ivory"),
    "Restaurant": lambda m: restaurant(m, 1358, 1226, "Wall:pink", PETROL),
    "Jeweller": lambda m: civic(m, 1500, 1200, "Wall:pearl", 5, 2, "Flat:petrol", 328, 450),
    "Police": lambda m: civic(m, 2800, 1200, "Wall:ivory", 8, 2, "Flat:azul", 328, 900),
    "OverGuns": lambda m: over(m, 1000, 1000, 400, 1, "Wall:ivory", SHADE, 600, 0, "Roof:tile", 3, "shop", "Flat:shade", True),
    "OverCars": lambda m: over(m, 1000, 1000, 400, 2, "Wall:pearl", AZUL, 600, 0, None, 3, "shop", "Flat:azul", True),
    "OverHouseA": lambda m: over(m, 1000, 800, 300, 1, "Wall:pink", PINE, 130, 130),
    "OverHouseB": lambda m: over(m, 1000, 800, 300, 2, "Wall:sky", SHADE, 130, 130),
    "OverHouseC": lambda m: over(m, 1000, 800, 300, 1, "Wall:sand", PETROL, 130, 130),
    "OverHouseD": lambda m: over(m, 1000, 800, 300, 2, "Wall:rose", PINE, 130, 130, "Roof:shade"),
    "OverMarket": lambda m: over(m, 1200, 900, 320, 2, "Wall:mint", PETROL, 200, 0, None, 4, "shop", "Flat:salmon", True),
    "OverWarehouse": lambda m: over(m, 1000, 1400, 450, 0, "Brick:shade", METAL, 380, 0, "Roof:garage", 3, "store", None, True),
    "OverPharmacy": lambda m: over(m, 900, 900, 320, 1, "Wall:mint", PINE, 200, 0, "Roof:tile", 3, "shop", "Flat:leaf", True),
    "OverJewelry": lambda m: over(m, 900, 900, 320, 2, "Wall:pearl", PETROL, 200, 0, None, 3, "shop", "Flat:petrol", True),
}


def build(name):
    levels = []
    for level in range(3):
        mesh = Mesh(level)
        TYPES[name](mesh)
        levels.append(mesh.faces)
    return levels


def solids(name):
    mesh = Mesh(0)
    TYPES[name](mesh)
    return mesh.boxes


if __name__ == "__main__":
    made = {name: build(name) for name in TYPES}
    for name, levels in made.items():
        count = [sum(map(len, level.values())) // 18 for level in levels]
        corners = [[v for face in levels[0].values() for v in face[i::6]] for i in range(3)]
        print(f"{name:14} triangles {count}  collision boxes {len(solids(name)):2}  size "
              + " x ".join(f"{max(c) - min(c):.0f}" for c in corners))
    if sys.argv[1:]:
        with open(sys.argv[1], "w", encoding="utf-8") as out:
            json.dump(made, out, separators=(",", ":"))
