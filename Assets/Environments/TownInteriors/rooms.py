"""Set dressing of the TestZone rooms: wall finishes, floors, windows and the small things of daily life. Plain Python.

Same kit, axes and output as ../TownBuildings/houses.py: centimetres, origin at the centre of the room on the floor, three levels of
detail. One mesh per room, so a whole interior costs a single batch. The furniture that opens is not here: it stays in the plan.

    python rooms.py            triangles and collision boxes of every room
    python rooms.py out.json   the same, plus the meshes for a web preview
"""
import json
import math
import random
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "TownBuildings"))
from houses import Mesh, Side, add  # noqa: E402

# Finishes the city palette lacks. Flat is matt paint, Gloss is ceramic and metal, Glow is lit.
COLOURS = {
    "walnut": "6E4638", "oak": "B98A63", "oakdark": "9A6B4C", "linen": "EFE3CF", "felt": "2F5A48", "screen": "8FE0F0", "moss": "5E7350", "navy": "2B4C74", "wine": "8E3B46",
    "mustard": "D9A441", "brass": "C9A24B", "black": "2A2D33", "grey": "9AA1A8", "paper": "F6F1E6", "leather": "7A4A35", "kraft": "C59A6B",
    "lemon": "EBCB4B", "orange": "E8893A", "tomato": "C8402F", "aubergine": "5B3A5E", "warm": "FFD9A0", "day": "F4F6FF",
    "plank1": "AD7B58", "plank2": "B8865F", "plank3": "A37150", "pale1": "CFA679", "pale2": "C99E70", "pale3": "D6B085",
    "deep1": "80533F", "deep2": "8A5B45", "deep3": "754A39",
}
F = "Flat:"
DARK, WOOD, OAK = F + "black", F + "walnut", F + "oak"


class In(Side):
    """Inner face of one wall. Sides as in the plan: 0 +X, 1 +Y, 2 -X, 3 -Y. o points into the room."""
    def __init__(self, room, side):
        a, b = room.a - 1, room.b - 1
        self.m, self.name, self.room = room.m, side, room
        self.o, self.u, self.width = [((a, b, 0), (0, -1, 0), 2 * b), ((-a, b, 0), (1, 0, 0), 2 * a),
                                      ((-a, -b, 0), (0, 1, 0), 2 * b), ((a, -b, 0), (-1, 0, 0), 2 * a)][side]
        self.n = [(-1, 0, 0), (0, -1, 0), (1, 0, 0), (0, 1, 0)][side]
        self.half, self.sign = self.width / 2, 1 if side in (1, 2) else -1

    def wall(self, mat, z0, z1, holes=(), u0=0, u1=None):
        cut = [(a, max(b, z0), c, min(d, z1)) for a, b, c, d in holes]
        super().wall(mat, z0, z1, [q for q in cut if q[1] < q[3]], u0, u1)

    def U(self, world):
        """Place along the wall of a room coordinate."""
        return self.half + self.sign * world

    def put(self, world, o, z=0):
        """Something standing o cm off this wall, facing the room (its front is +X)."""
        x, y, _ = self.at(self.U(world), 0, o)
        return Put(self.m, x, y, z, [180, 270, 0, 90][self.name])


class Put:
    """Local axes of one object. Front is +X, as in the furniture."""
    def __init__(self, m, x, y, z=0, yaw=0):
        self.m, self.x, self.y, self.z, self.yaw = m, x, y, z, yaw
        self.c, self.s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))

    def p(self, x, y, z=0):
        return self.x + x * self.c - y * self.s, self.y + x * self.s + y * self.c, self.z + z

    def to(self, x, y, z=0, yaw=0):
        return Put(self.m, *self.p(x, y, z), self.yaw + yaw)

    def poly(self, mat, *pts, both=False):
        q = [self.p(*p) for p in pts]
        self.m.poly(mat, *q)
        if both:
            self.m.poly(mat, *q[::-1])

    def box(self, mat, x0, y0, z0, x1, y1, z1, bottom=False, c=0):
        if max(x1 - x0, y1 - y0, z1 - z0) < (0, 8, 45)[self.m.level]:
            return
        c = c if self.m.level == 0 else 0
        ring = [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c), (x1 - c, y1), (x0 + c, y1), (x0, y1 - c), (x0, y0 + c)] if c \
            else [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
        low, high = [self.p(*q, z0) for q in ring], [self.p(*q, z1) for q in ring]
        for i in range(len(ring)):
            j = (i + 1) % len(ring)
            self.m.poly(mat, low[i], low[j], high[j], high[i])
        self.m.poly(mat, *high)
        if bottom:
            self.m.poly(mat, *low[::-1])

    def cyl(self, mat, x, y, z0, z1, r0, r1=None, n=10, cap=True, bottom=False, inside=False):
        """Upright round body with soft shading."""
        if max(2 * r0, 2 * (r0 if r1 is None else r1)) < (0, 6, 34)[self.m.level]:
            return
        r1, n = r0 if r1 is None else r1, n if self.m.level == 0 else max(5, n // 2)
        out, tilt = self.m.faces.setdefault(mat, []), (r0 - r1) / max(z1 - z0, .1)
        size = math.sqrt(1 + tilt * tilt)
        ring = [(math.cos(2 * math.pi * i / n), math.sin(2 * math.pi * i / n)) for i in range(n)]

        def corner(q, r, z, k):
            place = self.p(x + q[0] * r, y + q[1] * r, z)
            normal = (k * (q[0] * self.c - q[1] * self.s) / size, k * (q[0] * self.s + q[1] * self.c) / size, k * tilt / size)
            out.extend([round(v, 1) for v in place] + [round(v, 3) for v in normal])
        for k in ((1, -1) if inside else (1,)):
            for i in range(n):
                a, b = (ring[i], ring[(i + 1) % n])[::k]
                face = [(a, r0, z0), (b, r0, z0), (b, r1, z1), (a, r1, z1)]
                for j in (0, 1, 2, 0, 2, 3):
                    corner(*face[j], k)
        if cap and r1 > .1:
            self.poly(mat, *[(x + q[0] * r1, y + q[1] * r1, z1) for q in ring])
        if bottom:
            self.poly(mat, *[(x + q[0] * r0, y + q[1] * r0, z0) for q in ring[::-1]])

    def turn(self, mat, x, y, profile, n=10, **kw):
        """Turned body from (radius, height) pairs."""
        for i, ((r0, z0), (r1, z1)) in enumerate(zip(profile, profile[1:])):
            self.cyl(mat, x, y, z0, z1, r0, r1, n, cap=i == len(profile) - 2, **kw)

    def rod(self, mat, a, b, r=1.2):
        """Thin square bar between two points."""
        if self.m.level == 2:
            return
        d = [q - p for p, q in zip(a, b)]
        size = math.sqrt(sum(v * v for v in d)) or 1
        d = [v / size for v in d]
        e = (0, 0, 1) if abs(d[2]) < .9 else (1, 0, 0)
        u = [d[1] * e[2] - d[2] * e[1], d[2] * e[0] - d[0] * e[2], d[0] * e[1] - d[1] * e[0]]
        k = math.sqrt(sum(v * v for v in u))
        u = [v / k * r for v in u]
        v = [d[1] * u[2] - d[2] * u[1], d[2] * u[0] - d[0] * u[2], d[0] * u[1] - d[1] * u[0]]
        ring = [(-1, -1), (1, -1), (1, 1), (-1, 1)]
        at = lambda c, q: tuple(c[i] + u[i] * q[0] + v[i] * q[1] for i in range(3))
        for i in range(4):
            j = (i + 1) % 4
            self.poly(mat, at(a, ring[i]), at(a, ring[j]), at(b, ring[j]), at(b, ring[i]))

    def solid(self, x0, y0, z0, x1, y1, z1):
        a, b = self.p(x0, y0, z0), self.p(x1, y1, z1)
        self.m.solid(min(a[0], b[0]), min(a[1], b[1]), a[2], max(a[0], b[0]), max(a[1], b[1]), b[2])

    @property
    def near(self): return self.m.level == 0

    @property
    def mid(self): return self.m.level < 2


# ---- Things ----

def rug(p, w, d, field, border, line=F + "linen", bands=0):
    """w across the front, d deep."""
    z = 3.4
    p.box(border, -d / 2, -w / 2, 2, d / 2, w / 2, z)
    p.box(line, -d / 2 + 9, -w / 2 + 9, 2, d / 2 - 9, w / 2 - 9, z + .3)
    p.box(field, -d / 2 + 12, -w / 2 + 12, 2, d / 2 - 12, w / 2 - 12, z + .6)
    if p.near:
        for i in range(bands):
            y = -w / 2 + 12 + (w - 24) * (i + .5) / bands
            s = min((w - 24) / bands * .36, d * .22)
            p.poly(line, (-s, y, z + .9), (0, y - s, z + .9), (s, y, z + .9), (0, y + s, z + .9))
            p.poly(border, (-s * .55, y, z + 1.2), (0, y - s * .55, z + 1.2), (s * .55, y, z + 1.2), (0, y + s * .55, z + 1.2))
        n = int(w / 7)
        for e in (-1, 1):
            for i in range(n):
                y = -w / 2 + 3.5 + i * 7
                p.poly(line, *[(e * d / 2, y - 1.4, 2.6), (e * (d / 2 + 6), y - 1.4, 2.3), (e * (d / 2 + 6), y + 1.4, 2.3), (e * d / 2, y + 1.4, 2.6)][::e])


def leaf(p, mat, yaw, reach, rise, wide, droop=.35, z=0):
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    at = lambda f, w, h: (c * f - s * w, s * f + c * w, z + h)
    a, b, tip = at(reach * .08, 0, 0), at(reach * .55, 0, rise), at(reach, 0, rise * (1 - droop))
    l, r = at(reach * .5, wide / 2, rise * .86), at(reach * .5, -wide / 2, rise * .86)
    for tri in ((a, r, b), (r, tip, b), (a, b, l), (b, tip, l)):
        p.poly(mat, *tri, both=True)


def plant(p, size=60, pot=F + "terracotta", green=F + "leaf", seed=1, n=11):
    r, rng = size * .2, random.Random(seed)
    p.turn(pot, 0, 0, [(r * .72, 0), (r * .95, r * 1.35), (r * 1.08, r * 1.36), (r * 1.08, r * 1.62)], 10)
    p.cyl(F + "bark", 0, 0, r * 1.62, r * 1.66, r * .94, n=10)
    n = n if p.near else max(5, n // 2)
    for i in range(n):
        tall = rng.uniform(.55, 1) * size * (.95 if i % 2 else .7)
        leaf(p, green if i % 3 else F + "lime", i * 137.5, size * rng.uniform(.34, .55), tall, size * .2, rng.uniform(.1, .5), r * 1.6)


def cactus(p, h=22, pot=F + "salmon"):
    p.cyl(pot, 0, 0, 0, 8, 4.5, 6, 8)
    p.turn(F + "pine", 0, 0, [(3, 8), (4.2, 8 + h * .3), (4, 8 + h * .8), (1.5, 8 + h)], 8)


def books(p, width, seed=0, height=24, deep=17):
    """A row of books on a shelf, spines to +X, along Y from 0 to width."""
    rng, y = random.Random(seed), 0
    tones = ["navy", "wine", "moss", "mustard", "linen", "petrol", "terracotta", "ink", "shade", "oat"]
    while y < width - 3:
        t, h = rng.uniform(2.6, 5.5) if p.near else 9, height * rng.uniform(.72, 1)
        t = min(t, width - y)
        colour = F + rng.choice(tones)
        p.box(colour, -deep, y, 0, -rng.uniform(0, 2.5), y + t - .3, h)
        if p.near and t > 3.4:
            p.poly(F + "paper", (.1, y + .8, h * .62), (.1, y + t - 1.1, h * .62), (.1, y + t - 1.1, h * .8), (.1, y + .8, h * .8))
        y += t


def pile(p, n=3, seed=0, size=24):
    rng, z = random.Random(seed), 0
    for i in range(n):
        h, k = rng.uniform(2.5, 4.5), rng.uniform(.8, 1)
        q = p.to(0, 0, z, rng.uniform(-18, 18))
        q.box(F + rng.choice(["wine", "navy", "mustard", "moss", "salmon", "petrol"]), -size * k / 2, -size * k * .36, 0, size * k / 2, size * k * .36, h)
        if p.near:
            q.box(F + "paper", -size * k / 2 + .6, -size * k * .36 + .6, .6, size * k / 2 + .3, size * k * .36 + .3, h - .6)
        z += h


def mug(p, colour=F + "salmon"):
    if not p.near:
        return
    p.cyl(colour, 0, 0, 0, 9, 3.6, 4, 8, cap=False, inside=True)
    p.cyl(WOOD, 0, 0, 6.8, 7, 3.7, n=8)
    p.box(colour, -.7, 3.8, 2, .7, 6.4, 7)


def plate(p, r=12, colour="Gloss:paper", rim=None):
    p.turn(colour, 0, 0, [(r * .6, 0), (r, 2)], 12)
    if rim and p.near:
        p.cyl(rim, 0, 0, 2, 2.2, r * .72, n=12)


def fruit(p, colours=("orange", "lemon", "tomato", "lime"), r=16, bowl="Gloss:petrol"):
    p.turn(bowl, 0, 0, [(r * .4, 0), (r * .85, r * .35), (r, r * .62)], 12)
    for i in range(6 if p.near else 3):
        a, k = i * 63, 0 if i == 5 else r * .5
        ball(p.to(k * math.cos(math.radians(a)), k * math.sin(math.radians(a)), r * (.95 if i == 5 else .72)), F + colours[i % len(colours)], r * .32)


def ball(p, mat, r, n=8):
    if n < 6:
        return p.turn(mat, 0, 0, [(r * .3, -r * .8), (r, 0), (r * .3, r * .85)], n)
    p.turn(mat, 0, 0, [(r * .05, -r), (r * .75, -r * .68), (r, 0), (r * .75, r * .68), (r * .05, r)], n)


def bottle(p, colour="Gloss:pine", h=28, r=3.8, label=F + "paper"):
    p.turn(colour, 0, 0, [(r, 0), (r, h * .58), (r * .36, h * .76), (r * .36, h)], 8 if label else 5)
    if label and p.near:
        p.cyl(label, 0, 0, h * .16, h * .44, r + .15, n=8, cap=False)


def jar(p, colour, h=16, r=5.5, lid=F + "oak"):
    p.cyl(colour, 0, 0, 0, h, r, n=8)
    p.cyl(lid, 0, 0, h, h + 2.6, r + .4, n=8)


def flowers(p, vase="Gloss:azul", petals=("salmon", "lemon", "paper"), h=22):
    p.turn(vase, 0, 0, [(4.5, 0), (7, h * .35), (3.4, h * .8), (4.6, h)], 10)
    if not p.mid:
        return
    rng = random.Random(3)
    for i in range(8 if p.near else 4):
        a, k = math.radians(i * 47), rng.uniform(4, 13)
        tip = (math.cos(a) * k, math.sin(a) * k, h + rng.uniform(12, 24))
        p.rod(F + "leaf", (0, 0, h - 3), tip, .5)
        ball(p.to(*tip), F + petals[i % 3], 3.8, 6)


def lamp(p, h=46, shade=F + "linen", base="Gloss:petrol", wide=15, bulb=True):
    """Table or floor lamp. The shade is lit."""
    foot = min(wide * .6, 14)
    p.turn(base, 0, 0, [(foot, 0), (foot, 1.8), (1.6 if h > 80 else foot * .7, 4), (1.2 if h > 80 else 2.2, h * .62)], 10)
    p.cyl("Glow:warm" if bulb else shade, 0, 0, h * .62, h, wide, wide * .66, 12, cap=False, inside=True)
    if p.near:
        p.cyl(shade, 0, 0, h * .62 - .4, h * .62 + 1.6, wide + .2, wide + .1, 12, cap=False)
        p.cyl(shade, 0, 0, h - 1.4, h + .3, wide * .68, wide * .67, 12, cap=False)


def pendant(p, drop=70, wide=24, colour=F + "petrol", kind=0):
    """Hangs from z 0 down."""
    p.cyl(DARK, 0, 0, -3, 0, 6, n=8, bottom=True)
    p.rod(DARK, (0, 0, 0), (0, 0, -drop), .6)
    if kind == 0:
        p.turn(colour, 0, 0, [(wide, -drop - wide * .8), (wide * .72, -drop - wide * .3), (wide * .2, -drop)], 12, inside=True)
        ball(p.to(0, 0, -drop - wide * .62), "Glow:warm", wide * .28)
    elif kind == 1:
        ball(p.to(0, 0, -drop - wide), "Glow:warm", wide, 12)
        p.cyl("Gloss:brass", 0, 0, -drop - wide * .2, -drop, wide * .34, wide * .2, 10)
    else:
        p.box(colour, -9, -wide, -drop - 7, 9, wide, -drop, True)
        p.box("Glow:day", -6, -wide + 3, -drop - 7.6, 6, wide - 3, -drop - 6.9, True)


def chair(p, wood=OAK, seat=F + "petrol"):
    for x in (-18, 18):
        for y in (-17, 17):
            p.box(wood, x - 2, y - 2, 2, x + 2, y + 2, 44 if x > 0 else 88)
    p.box(wood, -21, -21, 41, 21, 21, 45, True, 1)
    p.box(seat, -17, -18, 45, 19, 18, 48, c=1.5)
    for z in (58, 74):
        p.box(wood, -20, -16, z, -17, 16, z + 9, True)
    p.solid(-21, -21, 0, 21, 21, 48)


def stool(p, h=68, seat=F + "leather", leg=DARK):
    p.cyl(leg, 0, 0, 2, 4, 19, n=12)
    p.cyl("Gloss:steel", 0, 0, 4, h - 6, 2.4, n=8)
    p.turn(seat, 0, 0, [(15, h - 6), (18, h - 3), (17, h)], 12, bottom=True)
    p.solid(-15, -15, 0, 15, 15, h)


def cushion(p, colour, size=42):
    """Leans back, plump in the middle. Front is +X."""
    rim, ring = [(0, -.5), (0, .5), (1, .5), (1, -.5)], []
    for k, puff in ((1, 0), (.62, 6)):
        for side in (1, -1):
            pts = []
            for up, across in rim:
                h, y = .5 + (up - .5) * k, across * k
                pts.append((-h * size * .3 + side * puff, y * size, h * size * .94))
            ring.append(pts)
    (front, back, inner, behind) = ring
    for outer, middle, turn in ((front, inner, 1), (back, behind, -1)):
        for i in range(4):
            j = (i + 1) % 4
            p.poly(colour, *[outer[i], outer[j], middle[j], middle[i]][::turn])
        p.poly(colour, *middle[::turn])


def curtain(s, u, z0, z1, w, colour, side):
    """Gathered cloth hanging in front of a wall, from u to the side."""
    n = 6 if s.m.level == 0 else 3
    pts = [(u + side * w * i / n, 5 + (4.5 if i % 2 else 0)) for i in range(n + 1)]
    for (a, oa), (b, ob) in zip(pts, pts[1:]):
        q = [s.at(a, z0, oa), s.at(b, z0, ob), s.at(b, z1, ob), s.at(a, z1, oa)]
        s.m.poly(colour, *q)
        s.m.poly(colour, *q[::-1])


def picture(s, u, v, w, h, kind=0, frame=WOOD):
    """Framed picture: 0 river and hills, 1 fruit, 2 abstract, 3 boat, 4 mirror."""
    a, b = u - w / 2, v - h / 2
    if s.m.level == 2:
        return s.quad(frame, a, b, a + w, b + h, 2)
    s.block(frame, a, b, a + w, b + h, 0, 3)
    t = 3.5
    if kind == 4:
        return s.quad("Glass:glass", a + t, b + t, a + w - t, b + h - t, 3.2)
    x0, y0, W, H = a + t, b + t, w - 2 * t, h - 2 * t
    s.quad(F + "paper", x0, y0, x0 + W, y0 + H, 3.2)
    if kind != 2:
        x0, y0, W, H = x0 + W * .08, y0 + H * .08, W * .84, H * .84
    shape = lambda mat, o, *pts: s.m.poly(mat, *[s.at(x0 + W * x, y0 + H * y, 3.2 + o * .3) for x, y in pts])
    box = lambda mat, o, x, y, x1, y1: shape(mat, o, (x, y), (x1, y), (x1, y1), (x, y1))
    disc = lambda mat, o, x, y, r, ry=None: shape(mat, o, *[(x + r * math.cos(k * math.pi / 5), y + (ry or r * W / H) * math.sin(k * math.pi / 5)) for k in range(10)])
    if kind == 0:
        box(F + "pearl", 1, 0, .45, 1, 1); disc(F + "salmon", 2, .7, .72, .09)
        shape(F + "hill", 3, (0, .4), (1, .4), (1, .55), (.75, .68), (.5, .52), (.25, .7), (0, .56))
        shape(F + "pine", 4, (0, .3), (1, .3), (1, .42), (.6, .5), (.3, .4), (0, .47)); box(F + "azul", 5, 0, 0, 1, .34)
        for i in range(3):
            box(F + "sky", 6, .1 + i * .28, .08 + i * .08, .32 + i * .28, .1 + i * .08)
    elif kind == 1:
        box(F + "oat", 1, 0, 0, 1, 1); box(F + "terracotta", 2, 0, 0, 1, .3); disc(F + "orange", 3, .36, .4, .16); disc(F + "lemon", 4, .58, .36, .14)
        disc(F + "wine", 5, .72, .46, .1); shape(F + "leaf", 6, (.36, .56), (.5, .68), (.42, .74))
    elif kind == 2:
        box(F + "linen", 1, 0, 0, 1, 1); disc(F + "salmon", 2, .4, .62, .22); box(F + "petrol", 3, .1, .12, .55, .4); disc(F + "mustard", 4, .68, .36, .17); box(F + "ink", 5, .64, .5, .68, .9)
    else:
        box(F + "sky", 1, 0, 0, 1, 1); box(F + "wave", 2, 0, 0, 1, .32); shape(WOOD, 3, (.2, .34), (.3, .22), (.7, .22), (.82, .34))
        shape(F + "paper", 4, (.5, .38), (.78, .38), (.5, .88)); shape(F + "salmon", 5, (.47, .38), (.47, .78), (.26, .38))


def clock(s, u, v, r=17, rim=F + "petrol"):
    ring = [(math.cos(k * math.pi / 8), math.sin(k * math.pi / 8)) for k in range(16)]
    disc = lambda mat, q, o: s.m.poly(mat, *[s.at(u + c * q, v + d * q, o) for c, d in ring])
    disc(rim, r, 4)
    for i in range(16):
        (a, b), (c, d) = ring[i], ring[(i + 1) % 16]
        s.m.poly(rim, s.at(u + a * r, v + b * r, 0), s.at(u + c * r, v + d * r, 0), s.at(u + c * r, v + d * r, 4), s.at(u + a * r, v + b * r, 4))
    disc(F + "paper", r * .84, 4.2)
    if s.m.level == 0:
        for du, dv, t in ((-.42, .24, 1.1), (.1, .62, .8)):
            k = math.hypot(du, dv)
            nu, nv = -dv / k * t, du / k * t
            pts = [(u - nu, v - nv), (u + du * r - nu, v + dv * r - nv), (u + du * r + nu, v + dv * r + nv), (u + nu, v + nv)]
            s.m.poly(DARK, *[s.at(*q, 4.6) for q in pts])
        for k in range(12):
            a, b = math.cos(k * math.pi / 6) * r * .7, math.sin(k * math.pi / 6) * r * .7
            s.quad(DARK, u + a - .7, v + b - .7, u + a + .7, v + b + .7, 4.5)


def ledge(s, u, v, w, wood=OAK, deep=22):
    """Wall shelf on two brackets. Returns the place of its top, y along the wall."""
    s.block(wood, u - w / 2, v - 3, u + w / 2, v, 0, deep)
    for q in (-1, 1):
        s.block(DARK, u + q * (w / 2 - 12) - 1, v - 16, u + q * (w / 2 - 12) + 1, v - 3, 0, 2)
        s.block(DARK, u + q * (w / 2 - 12) - 1, v - 5, u + q * (w / 2 - 12) + 1, v - 3, 2, deep - 4)
    world = (u - s.half) * s.sign
    return s.put(world, deep, v)


def tiles(s, u0, z0, u1, z1, size=20, base="Gloss:paper", ink="Gloss:azul", second=F + "sky"):
    """Painted tiles, the blue and white of the houses of the river."""
    nu, nv = max(1, round((u1 - u0) / size)), max(1, round((z1 - z0) / size))
    a, b = (u1 - u0) / nu, (z1 - z0) / nv
    s.block(base, u0, z0, u1, z1, 0, 1.2)
    if s.m.level:
        return
    for i in range(nu):
        for j in range(nv):
            x, y = u0 + i * a, z0 + j * b
            at = lambda f, g: s.at(x + a * f, y + b * g, 1.5)
            if (i + j) % 2:
                s.m.poly(ink, at(.5, .1), at(.9, .5), at(.5, .9), at(.1, .5))
                s.m.poly(base, *[s.at(x + a * f, y + b * g, 1.8) for f, g in ((.5, .3), (.7, .5), (.5, .7), (.3, .5))])
            else:
                for c, d in ((0, 0), (1, 0), (1, 1), (0, 1)):
                    q = [at(c, d), at(abs(c - .3), d), at(c, abs(d - .3))]
                    s.m.poly(ink, *(q if (c + d) % 2 == 0 else q[::-1]))
    s.block(ink, u0, z1, u1, z1 + 3, 0, 2)


def cupboard(s, u, v, w, h=62, deep=32, colour=F + "petrol", doors=2, knob="Gloss:brass"):
    """Closed kitchen wall unit, only for show."""
    s.block(colour, u - w / 2, v, u + w / 2, v + h, 0, deep)
    if s.m.level:
        return
    k = w / doors
    for i in range(doors):
        a = u - w / 2 + i * k
        s.ring(DARK, (a + 1, v + 1, a + k - 1, v + h - 1), (a + 1.7, v + 1.7, a + k - 1.7, v + h - 1.7), deep + .2)
        s.block(colour, a + 8, v + 8, a + k - 8, v + h - 8, deep, deep + 1.2)
        g = a + k - 5 if i % 2 == 0 else a + 5
        s.block(knob, g - 1, v + 8, g + 1, v + 18, deep, deep + 3)


def worktop(s, u, w, h=88, deep=58, front=F + "petrol", top=F + "oak", sink=True, stove=False):
    """Run of kitchen furniture with sink and stove, only for show."""
    a, b = u - w / 2, u + w / 2
    s.block(DARK, a, 0, b, 9, 0, deep - 6)
    s.block(front, a, 9, b, h - 4, 0, deep - 2)
    s.block(top, a - 1, h - 4, b + 1, h, 0, deep, c=1)
    world = (u - s.half) * s.sign
    s.put(world, 0).solid(0, -w / 2, 0, deep, w / 2, h)
    n = max(1, round(w / 48))
    if s.m.level == 0:
        for i in range(n):
            c = a + w * i / n
            s.ring(DARK, (c + 1, 11, c + w / n - 1, h - 6), (c + 1.8, 11.8, c + w / n - 1.8, h - 6.8), deep - 1.8)
            s.block("Gloss:brass", c + w / n / 2 - 8, h - 17, c + w / n / 2 + 8, h - 15, deep - 2, deep + 1.5)
    p = s.put(world, 0, h)
    if sink:
        y = -w / 4 * s.sign if stove else 0
        p.box("Gloss:steel", 12, y - 23, 0, 46, y + 23, 1)
        p.box(DARK, 15, y - 20, 0, 43, y + 20, 1.3)
        p.rod("Gloss:steel", (8, y, 0), (8, y, 26), 1.3); p.rod("Gloss:steel", (8, y, 26), (24, y, 24), 1.2)
    if stove:
        y = w / 4 * s.sign
        p.box(DARK, 8, y - 26, 0, 50, y + 26, 1.4)
        for x in (19, 38):
            for q in (-13, 13):
                p.cyl("Gloss:steel", x, y + q, 1.4, 2, 7, n=10)
        pot(p.to(19, y - 13, 2)); kettle(p.to(38, y + 13, 2))
    return p


def pot(p, colour="Gloss:tomato", r=10, h=13):
    p.cyl(colour, 0, 0, 0, h, r, n=12)
    p.turn(colour, 0, 0, [(r + .6, h), (r + .6, h + 1.4), (r * .3, h + 3.6)], 12)
    p.cyl(DARK, 0, 0, h + 3.6, h + 6, 1.6, n=6)
    for q in (-1, 1):
        p.box(DARK, -2.5, q * (r + 2) - 2, h - 4, 2.5, q * (r + 2) + 2, h - 2, True)


def kettle(p, colour="Gloss:mint"):
    p.turn(colour, 0, 0, [(9, 0), (10, 5), (7, 14), (3, 17)], 12)
    p.rod(colour, (7, 0, 9), (15, 0, 16), 1.5)
    for a, b in (((-6, 0, 14), (-6, 0, 22)), ((-6, 0, 22), (5, 0, 22)), ((5, 0, 22), (5, 0, 14))):
        p.rod(DARK, a, b, .9)


def hangers(s, u, v, w, things):
    """Rail with hooks. things: pan, ladle, cloth, coat, bag, hat, key."""
    s.block("Gloss:steel" if "pan" in things else OAK, u - w / 2, v, u + w / 2, v + (2 if "pan" in things else 8), 0, 3)
    for i, name in enumerate(things):
        c = u - w / 2 + w * (i + .5) / len(things)
        kind, _, tone = name.partition(":")
        colour = F + (tone or "steel")
        s.block(DARK, c - .8, v - 4, c + .8, v + 4, 3, 5)
        if s.m.level == 2:
            continue
        ring = [(math.cos(k * math.pi / 6), math.sin(k * math.pi / 6)) for k in range(12)]
        if kind == "pan":
            s.block(DARK, c - 1.2, v - 24, c + 1.2, v - 3, 3, 4.5)
            for r, o, mat in ((12, 7, DARK), (9.5, 7.3, "Gloss:steel")):
                s.m.poly(mat, *[s.at(c + a * r, v - 35 + b * r, o) for a, b in ring])
            for k in range(12):
                (a, b), (d, e) = ring[k], ring[(k + 1) % 12]
                s.m.poly(DARK, s.at(c + a * 12, v - 35 + b * 12, 2), s.at(c + d * 12, v - 35 + e * 12, 2), s.at(c + d * 12, v - 35 + e * 12, 7), s.at(c + a * 12, v - 35 + b * 12, 7))
        elif kind == "ladle":
            s.block("Gloss:steel", c - .8, v - 30, c + .8, v - 3, 3, 4.2); s.block("Gloss:steel", c - 4, v - 37, c + 4, v - 29, 2.5, 6, c=2)
        elif kind == "cloth":
            s.block(colour, c - 9, v - 42, c + 9, v - 2, 2.5, 5, c=.8); s.block(F + "paper", c - 9, v - 36, c + 9, v - 33, 5, 5.3)
        elif kind == "coat":
            shape = [(-6, 0), (-19, -10), (-23, -60), (-15, -62), (-14, -88), (14, -88), (15, -62), (23, -60), (19, -10), (6, 0)]
            front = [s.at(c + a, v + b, 11 if abs(a) < 16 else 8) for a, b in shape]
            back = [s.at(c + a, v + b, 2) for a, b in shape]
            s.m.poly(colour, *front)
            for k in range(len(shape)):
                j = (k + 1) % len(shape)
                s.m.poly(colour, back[k], back[j], front[j], front[k])
            s.block(DARK, c - .5, v - 84, c + .5, v - 6, 11, 11.4)
            for b in (-20, -36, -52):
                s.block("Gloss:brass", c + 2, v + b, c + 4, v + b + 2, 11, 12)
        elif kind == "bag":
            s.block(colour, c - 14, v - 52, c + 14, v - 24, 2, 12, c=2); s.block(DARK, c - 14, v - 34, c + 14, v - 33, 12, 12.4)
            for q in (-8, 8):
                s.block(colour, c + q - 1, v - 24, c + q + 1, v - 2, 4, 5.5)
        elif kind == "hat":
            for r, o0, o1 in ((14, 3, 5), (8, 5, 13)):
                s.m.poly(colour, *[s.at(c + a * r, v - 6 + b * r, o1) for a, b in ring])
                for k in range(12):
                    (a, b), (d, e) = ring[k], ring[(k + 1) % 12]
                    s.m.poly(colour, s.at(c + a * r, v - 6 + b * r, o0), s.at(c + d * r, v - 6 + e * r, o0), s.at(c + d * r, v - 6 + e * r, o1), s.at(c + a * r, v - 6 + b * r, o1))
        elif kind == "key":
            s.block("Gloss:brass", c - 2, v - 9, c + 2, v - 4, 3, 4); s.block(colour, c - 2.4, v - 16, c + 2.4, v - 9, 2.6, 4.2)


def shoes(p, colour=F + "wine"):
    for y in (-7, 7):
        p.box(DARK, -13, y - 4.5, 2, 13, y + 4.5, 4); p.box(colour, -12, y - 4, 4, 2, y + 4, 12, c=1); p.box(colour, 2, y - 4, 4, 12, y + 4, 8, c=1)


def mat(p, colour=F + "moss", w=80, d=48):
    p.box(DARK, -d / 2, -w / 2, 2, d / 2, w / 2, 3.2); p.box(colour, -d / 2 + 4, -w / 2 + 4, 2, d / 2 - 4, w / 2 - 4, 3.6)


def basket(p, r=20, h=30, fill=None):
    p.turn(F + "kraft", 0, 0, [(r * .8, 2), (r, h)], 12, inside=True)
    if p.near:
        for i in range(1, 5):
            z = 2 + (h - 2) * i / 5
            p.cyl(F + "oakdark", 0, 0, z, z + 1.4, r * (.8 + .2 * i / 5) + .4, n=12, cap=False)
    p.cyl(fill or F + "linen", 0, 0, h * .7, h * .78, r * .92, r * .7, 10)


def telly(p, w=92):
    h = w * .56
    p.box(DARK, -10, -w * .2, 0, 10, w * .2, 2); p.box(DARK, -3, -4, 2, 2, 4, 9)
    p.box(DARK, -3, -w / 2, 8, 3, w / 2, 8 + h, True, 1)
    p.poly(F + "ink", (3.1, -w / 2 + 2, 10), (3.1, w / 2 - 2, 10), (3.1, w / 2 - 2, 6 + h), (3.1, -w / 2 + 2, 6 + h))
    if p.near:
        p.poly("Glass:glass", (3.3, -w / 2 + 2, 10), (3.3, -w * .1, 10), (3.3, w * .1, 6 + h), (3.3, -w / 2 + 2, 6 + h))


def radio(p, colour=F + "salmon"):
    p.box(colour, -7, -17, 0, 7, 17, 20, c=2)
    if p.near:
        p.poly(F + "linen", (7.1, -15, 3), (7.1, 3, 3), (7.1, 3, 17), (7.1, -15, 17))
        for i in range(5):
            p.box(DARK, 7, -14, 4.5 + i * 2.6, 7.4, 2, 5.5 + i * 2.6)
        p.box("Gloss:brass", 7, 6, 4, 9, 13, 10); p.rod("Gloss:steel", (-4, 14, 20), (-10, 26, 46), .4)


def monitor(p):
    p.box(DARK, -8, -12, 0, 8, 12, 1.5); p.box(DARK, -2, -2, 1.5, 1, 2, 14); p.box(DARK, -2, -29, 12, 2, 29, 47, True, 1)
    p.poly("Glow:day", (2.1, -27, 14), (2.1, 27, 14), (2.1, 27, 45), (2.1, -27, 45))
    if p.near:
        for y, z, w, h, c in ((-24, 20, 18, 20, "azul"), (-3, 31, 26, 9, "mint"), (-3, 20, 26, 7, "salmon")):
            p.poly(F + c, (2.4, y, z), (2.4, y + w, z), (2.4, y + w, z + h), (2.4, y, z + h))
        p.box(F + "grey", 18, -20, 0, 31, 14, 2); p.box(F + "grey", 20, 19, 0, 28, 24, 2.4)


def papers(p, n=3):
    for i in range(n if p.near else 0):
        p.to(i * 5, i * 9 - 8, i * .25, i * 23 - 20).box(F + "paper", -14, -10, 0, 14, 10, .3)


def carton(p, w=50, d=40, h=36, colour=F + "kraft", solid=True):
    p.box(colour, -d / 2, -w / 2, 0, d / 2, w / 2, h)
    if p.near:
        p.box(F + "oat", -d / 2 - .2, -3, 0, d / 2 + .2, 3, h + .2)
        p.poly(F + "paper", (d / 2 + .3, w * .16, h * .5), (d / 2 + .3, w * .4, h * .5), (d / 2 + .3, w * .4, h * .8), (d / 2 + .3, w * .16, h * .8))
    if solid:
        p.solid(-d / 2, -w / 2, 0, d / 2, w / 2, h)


def produce(p, colour, w=58, d=40, size=5, seed=0):
    """Slatted crate full of round things, tilted to the customer when p is raised."""
    for x in (-d / 2, d / 2 - 2):
        for z in (0, 9):
            p.box(OAK, x, -w / 2, z, x + 2, w / 2, z + 7)
    for y in (-w / 2, w / 2 - 2):
        p.box(OAK, -d / 2, y, 0, d / 2, y + 2, 16)
    p.box(F + "oakdark", -d / 2 + 2, -w / 2 + 2, 8, d / 2 - 2, w / 2 - 2, 10)
    if p.mid:
        nx, ny = (3, 4) if p.near else (2, 3)
        rng = random.Random(seed)
        for i in range(nx):
            for j in range(ny):
                ball(p.to((i + .5) / nx * (d - 6) - d / 2 + 3, (j + .5) / ny * (w - 6) - w / 2 + 3, 13 + rng.uniform(0, 3)), F + colour, size, 5)


def goods(p, width, seed=0, kinds=("box", "tin", "bottle"), tall=24, deep=26):
    """Shop stock on a shelf, front at x 0, along Y from 0 to width."""
    rng, y = random.Random(seed), 1
    tones = ["salmon", "azul", "mustard", "mint", "tomato", "petrol", "lime", "paper", "orange", "navy"]
    while y < width - 7:
        kind, tone, n = rng.choice(kinds), rng.choice(tones), rng.randint(2, 3)
        for _ in range(n):
            w = {"box": 14, "tin": 10, "bottle": 9}[kind]
            if y + w > width:
                return
            if kind == "box":
                p.box(F + tone, -deep, y, 0, -1, y + w - .8, tall * .86)
                if p.near:
                    p.poly(F + "paper", (-.8, y + 1.5, tall * .3), (-.8, y + w - 2.3, tall * .3), (-.8, y + w - 2.3, tall * .56), (-.8, y + 1.5, tall * .56))
            elif kind == "tin":
                p.cyl("Gloss:" + tone, -6, y + 5, 0, 13, 4.6, n=6)
            else:
                bottle(p.to(-6, y + 4.4), "Gloss:" + tone, tall * .95, 3.8, None)
            y += w
        y += 1.5


def rack(p, w=180, h=210, d=50, levels=4, frame=F + "azul", fill="box", seed=0):
    """Metal rack against a wall, front +X, back at x 0."""
    for y in (-w / 2, w / 2 - 4):
        for x in (0, d - 4):
            p.box(frame, x, y, 0, x + 4, y + 4, h)
    rng = random.Random(seed)
    for i in range(levels):
        z = 12 + (h - 24) * i / (levels - 1)
        p.box(F + "oat" if fill == "carton" else F + "steel", 0, -w / 2, z - 3, d, w / 2, z, True)
        if fill == "carton":
            y = -w / 2 + 8
            while y < w / 2 - 34:
                b, t = rng.uniform(28, 46), rng.uniform(22, 38)
                b = min(b, w / 2 - 6 - y)
                carton(p.to(d / 2, y + b / 2, z, rng.uniform(-4, 4)), b, d * .8, t, F + rng.choice(["kraft", "kraft", "oat", "blue"]), False)
                y += b + rng.uniform(3, 14)
        elif i < levels - 1 or fill != "med":
            goods(p.to(d - 2, -w / 2 + 6, z), w - 12, seed * 10 + i, {"med": ("box", "box", "bottle"), "shop": ("box", "tin", "bottle")}.get(fill, ("tin", "box")), min(26, (h - 24) / (levels - 1) - 10), min(26, d - 8))
    p.solid(0, -w / 2, 0, d, w / 2, h)


def goods_row(m, i):
    """One board of a shop shelf that opens, a mesh of its own: the game takes it away with the loot. Origin on the board."""
    p = Put(m, 0, 0)
    if m.level == 2:
        p.box(F + ("mustard", "petrol", "salmon", "orange")[i], -10, -49, 0, 19, 49, 20)
        return
    goods(p.to(20, -50, 0), 100, 40 + i, ("box", "tin", "bottle") if i % 2 else ("box", "tin"), 27, 30)


def books_row(m, i):
    """The same for a bookcase."""
    p, (a, w) = Put(m, 0, 0), ((-42, 84), (-42, 56), (-20, 62), (-42, 70))[i]
    if m.level == 2:
        p.box(F + ("wine", "navy", "moss", "petrol")[i], -6, a, 0, 13, a + w, 25)
        return
    books(p.to(14, a), w, 11 + i, 30, 20)
    if i == 1:
        pile(p.to(2, 28), 3, 11, 22)
    if i == 2:
        jar(p.to(6, -32), F + "terracotta", 15)


def tyre(p, r=32, w=20):
    p.turn(F + "black", 0, 0, [(r * .62, 0), (r * .94, 0), (r, w * .2), (r, w * .8), (r * .94, w)], 16)
    p.cyl("Gloss:steel", 0, 0, w, w + .3, r * .6, n=14); p.cyl(DARK, 0, 0, w + .3, w + .6, r * .2, n=8)
    if p.near:
        for i in range(5):
            a = math.radians(i * 72)
            p.rod(F + "grey", (math.cos(a) * r * .16, math.sin(a) * r * .16, w + .5), (math.cos(a) * r * .56, math.sin(a) * r * .56, w + .5), 2)


def car_picture(s, u, v, w=120, h=66, paint="salmon", back="pearl"):
    """Poster with the side of a sports car."""
    s.block(DARK, u - w / 2, v - h / 2, u + w / 2, v + h / 2, 0, 2)
    x0, y0, W, H = u - w / 2 + 3, v - h / 2 + 3, w - 6, h - 6
    q = lambda mat, o, *pts: s.m.poly(mat, *[s.at(x0 + W * x, y0 + H * y, 2.2 + o * .3) for x, y in pts])
    q(F + back, 0, (0, 0), (1, 0), (1, 1), (0, 1))
    if s.m.level == 2:
        return
    q(F + "shale", 1, (0, 0), (1, 0), (1, .26), (0, .26))
    q(F + paint, 2, (.08, .24), (.92, .24), (.94, .4), (.88, .5), (.68, .54), (.12, .52), (.07, .42))
    q(F + paint, 2, (.28, .52), (.7, .52), (.56, .72), (.4, .72))
    q(F + "ink", 3, (.33, .53), (.64, .53), (.545, .68), (.42, .68))
    for x in (.25, .76):
        for r, c, o in ((.085, DARK, 4), (.05, "Gloss:steel", 5)):
            q(c, o, *[(x + r * math.cos(k * math.pi / 6), .25 + r * W / H * math.sin(k * math.pi / 6)) for k in range(12)])


def pegboard(s, u, v, w, h, colour):
    s.block(OAK, u - w / 2 - 3, v - 3, u + w / 2 + 3, v + h + 3, 0, 2.4); s.block(colour, u - w / 2, v, u + w / 2, v + h, 2.4, 3)
    if s.m.level == 0:
        for i in range(int(w / 16)):
            for j in range(int(h / 16)):
                x, y = u - w / 2 + 8 + i * 16, v + 8 + j * 16
                s.quad(F + "oakdark", x - .8, y - .8, x + .8, y + .8, 3.1)


def tools(s, u, v, w=150, h=90):
    pegboard(s, u, v, w, h, F + "garage")
    if s.m.level == 2:
        return
    b = lambda mat, x, y, a, c, o=4: s.block(mat, u - w / 2 + x, v + y, u - w / 2 + x + a, v + y + c, 3, 3 + o)
    for i, x in enumerate((14, 26, 38, 50)):
        b("Gloss:steel", x, 30 + i * 3, 3, 40 - i * 3, 2); b("Gloss:steel", x - 2, 68, 7, 9, 2.4)
    b(OAK, 70, 28, 4, 44); b(DARK, 62, 70, 20, 9, 6)
    b(F + "tomato", 92, 60, 12, 14, 5); b("Gloss:steel", 96, 26, 3, 34, 2); b(F + "mustard", 112, 58, 7, 20, 5); b("Gloss:steel", 114.5, 36, 2, 22, 2)
    s.m.poly("Gloss:steel", *[s.at(u - w / 2 + x, v + y, 4.5) for x, y in ((92, 10), (140, 10), (140, 20), (96, 24))]); b(OAK, 126, 8, 14, 16, 3)


def pallet(p, w=110, d=90):
    for y in (-w / 2, -6, w / 2 - 12):
        p.box(F + "oakdark", -d / 2, y, 2, d / 2, y + 12, 10)
    for i in range(6 if p.mid else 1):
        x = -d / 2 + (d - 11) * i / 5 if p.mid else -d / 2
        p.box(OAK, x, -w / 2, 10, x + 11 if p.mid else d / 2, w / 2, 13, True)


def sacks(p, colour=F + "linen", n=3):
    for i in range(n):
        q = p.to((i % 2) * 5, 0, 13 + i * 15, (i % 2) * 9)
        q.box(colour, -24, -36, 0, 24, 36, 15, c=5)
        if p.near:
            q.box(F + "petrol", -24.3, -9, 3, 24.3, 9, 11)


def cone(p):
    p.box(DARK, -15, -15, 2, 15, 15, 5, c=2); p.turn(F + "orange", 0, 0, [(11, 5), (8, 20)], 10); p.turn(F + "paper", 0, 0, [(8, 20), (5.8, 31)], 10); p.turn(F + "orange", 0, 0, [(5.8, 31), (2.5, 48)], 10)


def drum(p, colour=F + "azul"):
    p.turn(colour, 0, 0, [(28, 0), (28, 28), (29.4, 29), (29.4, 31), (28, 32), (28, 58), (29.4, 59), (29.4, 61), (28, 62), (28, 88)], 14)
    p.cyl("Gloss:steel", 0, 0, 88, 89, 26, n=14); p.solid(-28, -28, 0, 28, 28, 88)


def bunting(p, a, b, z, sag=26, n=12):
    """Festival flags across the room, from point a to b."""
    if not p.mid:
        return
    at = lambda t: (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, z - sag * 4 * t * (1 - t))
    tones = ["tomato", "leaf", "lemon", "azul", "salmon"]
    for i in range(n):
        q, r = at(i / n), at((i + 1) / n)
        p.rod(DARK, q, r, .4)
        if p.near:
            m = tuple((x + y) / 2 for x, y in zip(q, r))
            e = lambda t: tuple(x + (y - x) * t for x, y in zip(q, r))
            p.poly(F + tones[i % 5], e(.22), (m[0], m[1], m[2] - 19), e(.78), both=True)


def bust(p, colour=F + "ink"):
    """Necklace stand."""
    p.turn(colour, 0, 0, [(8, 0), (8, 1.5), (5, 3), (6, 10), (9.4, 18), (8.6, 22), (3.8, 25), (3.4, 33)], 12)
    if p.near:
        for i in range(9):
            a = math.radians(-70 + i * 17.5)
            ball(p.to(9.6 * math.cos(a), 9.6 * math.sin(a), 23 - 5.5 * math.cos(a) ** 2), "Gloss:lemon" if i != 4 else "Gloss:tomato", 1.1 if i != 4 else 2, 6)


def chandelier(p, drop=60):
    p.cyl("Gloss:brass", 0, 0, -4, 0, 9, n=10, bottom=True); p.rod("Gloss:brass", (0, 0, 0), (0, 0, -drop), .8)
    p.turn("Gloss:brass", 0, 0, [(1, -drop - 20), (5, -drop - 12), (2, -drop)], 10)
    for i in range(8 if p.near else 4):
        a = math.radians(i * (45 if p.near else 90))
        c, s = math.cos(a), math.sin(a)
        p.rod("Gloss:brass", (c * 4, s * 4, -drop - 12), (c * 34, s * 34, -drop - 16), .9)
        p.cyl("Glow:warm", c * 34, s * 34, -drop - 15, -drop - 3, 2.6, 1.8, 6)
        ball(p.to(c * 20, s * 20, -drop - 21), "Gloss:sky", 2, 6)


def cross(s, u, v, r=26, colour="Glow:mint"):
    t = r * .34
    s.block(F + "paper", u - r - 6, v - r - 6, u + r + 6, v + r + 6, 0, 4, c=2)
    s.block(colour, u - t, v - r, u + t, v + r, 4, 7); s.block(colour, u - r, v - t, u - t, v + t, 4, 7); s.block(colour, u + t, v - t, u + r, v + t, 4, 7)


def chalk(s, u, v, w=90, h=64):
    s.block(OAK, u - w / 2, v, u + w / 2, v + h, 0, 3); s.quad(DARK, u - w / 2 + 4, v + 4, u + w / 2 - 4, v + h - 4, 3.2)
    if s.m.level == 0:
        for i, (a, b, c) in enumerate(((.12, .5, "paper"), (.12, .42, "paper"), (.12, .56, "paper"), (.12, .36, "paper"))):
            y = v + h - 18 - i * 11
            s.quad(F + c, u - w / 2 + w * a, y, u - w / 2 + w * b, y + 2, 3.5); s.quad(F + "lemon", u + w * .22, y, u + w * .38, y + 2, 3.5)


# ---- Rooms ----

class Room:
    def __init__(self, m, w, d, h, door, gap, back=0):
        self.m, self.a, self.b, self.h, self.door, self.gap, self.back = m, w / 2 - 20, d / 2 - 20, h, door, gap, back
        self.head = min(h - 20, 340 if gap > 300 else 240)
        self.s = [In(self, i) for i in range(4)]

    def at(self, x, y, z=0, yaw=0): return Put(self.m, x, y, z, yaw)

    def windows(self):
        """Centres of the two windows beside the front door, as Room() in ShadyportTestTown.cpp cuts them."""
        half = self.a if self.door % 2 else self.b + 20
        # Along the short walls the stretch reaches the corner behind the side wall
        return [q * (self.gap / 2 + half) / 2 for q in (-1, 1)] if half - self.gap / 2 >= 260 else []

    def shell(self, wall, low=None, dado=0, rail=F + "linen", skirt=F + "linen", ceiling=F + "paper", beams=None, cornice=F + "linen", cloth=None, frame=F + "linen"):
        m, h = self.m, self.h
        for i, s in enumerate(self.s):
            gap = self.gap if i == self.door else self.back if i == (self.door + 2) % 4 else 0
            c, holes = s.half, []
            if gap:
                holes.append((c - gap / 2, 0, c + gap / 2, self.head))
            if i == self.door:
                holes += [(s.U(k) - 70, 110, s.U(k) + 70, 215) for k in self.windows()]
            if dado:
                s.wall(low, 0, dado, holes); s.wall(wall, dado, h, holes)
            else:
                s.wall(wall, 0, h, holes)
            runs = [(0, c - gap / 2 - 9), (c + gap / 2 + 9, s.width)] if gap else [(0, s.width)]
            for a, b in runs:
                s.block(skirt, a, 0, b, 11, 0, 1.8, ends=bool(gap))
                if dado:
                    cut = sorted([(q[0] - 9, q[2] + 9) for q in holes[1:] if a < q[0] < b and q[1] <= dado + 5])
                    for p, q in zip([a] + [q[1] for q in cut], [q[0] for q in cut] + [b]):
                        s.block(rail, p, dado - 2, q, dado + 4, 0, 2.4)
            if cornice:
                s.block(cornice, 0, h - 9, s.width, h, 0, 5, ends=False)
            if gap:
                for a, b in ((c - gap / 2 - 9, c - gap / 2), (c + gap / 2, c + gap / 2 + 9)):
                    s.block(frame, a, 0, b, self.head + 9, 0, 3)
                s.block(frame, c - gap / 2, self.head, c + gap / 2, self.head + 9, 0, 3, ends=False)
            if i == self.door:
                for u0, v0, u1, v1 in holes[1:]:
                    s.ring(frame, (u0 - 9, v0 - 9, u1 + 9, v1 + 9), (u0, v0, u1, v1), 3)
                    for a, b in ((u0 - 9, u0 - 8), (u1 + 8, u1 + 9)):
                        s.block(frame, a, v0 - 9, b, v1 + 9, 0, 3)
                    s.block(frame, u0 - 14, v0 - 4, u1 + 14, v0, 0, 17)
                    if cloth and m.level < 2:
                        s.block("Gloss:brass", u0 - 34, v1 + 17, u1 + 34, v1 + 19.5, 5, 7.5)
                        curtain(s, u0 - 30, 60, v1 + 17, 34, cloth, 1); curtain(s, u1 + 30, 60, v1 + 17, 34, cloth, -1)
        a, b = self.a - 1, self.b - 1
        m.poly(ceiling, (-a, -b, h - .6), (-a, b, h - .6), (a, b, h - .6), (a, -b, h - .6))
        if beams and m.level < 2:
            n = round(2 * a / 160)
            for i in range(n):
                x = -a + 2 * a * (i + .5) / n
                m.box(beams, x - 8, -b, h - 17, x + 8, b, h - .7, True)

    def boards(self, tones=("plank1", "plank2", "plank3"), width=24, length=190):
        """Wooden floor. Flush planks, only colour."""
        a, b, z = self.a - 1, self.b - 1, 2.2
        self.m.poly(F + tones[-1], (-a, -b, z), (a, -b, z), (a, b, z), (-a, b, z))
        if self.m.level:
            return
        rng, y, i = random.Random(5), -b, 0
        while y < b - 1:
            x = -a - rng.uniform(0, length)
            while x < a:
                x0, x1, y1 = max(-a, x), min(a, x + length), min(b, y + width)
                if x1 - x0 > 3:
                    self.m.poly(F + tones[rng.randrange(len(tones))], (x0 + .5, y + .5, z + .3), (x1 - .5, y + .5, z + .3), (x1 - .5, y1 - .5, z + .3), (x0 + .5, y1 - .5, z + .3))
                x += length
            y += width; i += 1

    def checks(self, one=F + "paper", two=F + "garage", size=60, x0=None, y0=None, x1=None, y1=None):
        a, b, z = self.a - 1, self.b - 1, 2.6
        x0, y0, x1, y1 = -a if x0 is None else x0, -b if y0 is None else y0, a if x1 is None else x1, b if y1 is None else y1
        self.m.poly(one, (x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z))
        if self.m.level:
            return
        nx, ny = round((x1 - x0) / size), round((y1 - y0) / size)
        p, q = (x1 - x0) / nx, (y1 - y0) / ny
        for i in range(nx):
            for j in range(i % 2, ny, 2):
                x, y = x0 + i * p, y0 + j * q
                self.m.poly(two, (x, y, z + .3), (x + p, y, z + .3), (x + p, y + q, z + .3), (x, y + q, z + .3))

    def partition(self, x, y0, y1, wall, low, dado, skirt=F + "linen", rail=F + "linen"):
        """Finish of the free wall of a house, 20 cm thick, from y0 to y1."""
        for z0, z1, mat_ in ((0, dado, low), (dado, self.h - .8, wall)):
            self.m.box(mat_, x - 11, y0 - 1, z0, x + 11, y1, z1)
        self.m.box(skirt, x - 12.8, y0 - 2.8, 0, x + 12.8, y1, 11); self.m.box(rail, x - 13.4, y0 - 3.4, dado - 2, x + 13.4, y1, dado + 4, True)
        self.m.box(skirt, x - 12.5, y0 - 2.5, 11, x + 12.5, y0 + 5, self.h - 9)

    def face(self, x, y0, y1, side):
        """One side of a partition as a wall to hang things on: side 1 looks to +X, -1 to -X. u runs with world y or against it."""
        s = In.__new__(In)
        s.m, s.name, s.room, s.width, s.half = self.m, 2 if side > 0 else 0, self, y1 - y0, (y1 - y0) / 2
        s.o, s.u, s.n, s.sign = ((x + 11, y0, 0), (0, 1, 0), (1, 0, 0), 1) if side > 0 else ((x - 11, y1, 0), (0, -1, 0), (-1, 0, 0), -1)
        return s


def bed_things(r, x, y, head=-1, cover=F + "salmon", pillow=F + "paper", fold=F + "linen"):
    """Pillows, folded blanket over a bed with its head at -X. x, y: centre of the bed."""
    p = r.at(x, y)
    for q in (-23, 23):
        p.box(pillow, -92, q - 20, 50, -58, q + 20, 61, c=4)
    p.box(cover, 8, -53.5, 34, 78, 53.5, 52.4, c=1)
    p.box(fold, 8, -53.9, 34, 18, 53.9, 52.8, c=1)
    if p.near:
        for i in range(3):
            p.box(fold, 32 + i * 14, -53.8, 34, 35 + i * 14, 53.8, 52.7)


def table_set(r, x, y, chairs, cloth=F + "tomato", seat=F + "petrol", top=76):
    """Laid table, 80 along X and 135 along Y."""
    p = r.at(x, y, top)
    p.box(F + "paper", -18, -68, .1, 18, 68, .7)
    p.box(cloth, -14, -68, .1, -11, 68, .9); p.box(cloth, 11, -68, .1, 14, 68, .9)
    fruit(p.to(0, 0, .9))
    for cx, cy, yaw in chairs:
        chair(r.at(x + cx, y + cy, 0, yaw), OAK, seat)
        c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        if p.near:
            q = p.to(-c * 24 if abs(c) > .5 else cx * .8, cy * .9 if abs(c) > .5 else -s * 48, .9, yaw)
            plate(q, 11, "Gloss:paper", F + "sky"); mug(q.to(6, 17), "Gloss:mustard")
            for k in (-14, -16.5):
                q.box("Gloss:steel", -9, k, 0, 8, k + 1.2, .5)


def house_ad(m, wall, low, accent, cloth, art, seed):
    """Houses A and D: bedroom behind a partition, kitchen and laid table on the other side."""
    r = Room(m, 1000, 800, 300, 3, 130, 130)
    r.shell(wall, low, 104, beams=F + "oakdark", cloth=cloth)
    r.boards()
    r.partition(-140, 30, 380, wall, low, 104)
    px, back, mx, front = r.s
    # Kitchen in the corner, between the back door and the fridge
    r.checks(F + "paper", F + "terracotta", 40, 90, 120, 479, 379)
    u = back.U(212)
    tiles(back, u - 125, 88, u + 125, 148)
    top = worktop(back, u, 240, front=accent, stove=True)
    cupboard(back, back.U(300), 186, 130, 64, colour=accent); hangers(back, back.U(160), 196, 110, ["pan", "ladle", "pan", "cloth:tomato"])
    bottle(top.to(14, 8), "Gloss:lemon", 24); jar(top.to(13, 24), F + "terracotta"); jar(top.to(13, -4), F + "oat", 13); cactus(top.to(16, 62), 14)
    tiles(px, px.U(240) - 46, 74, px.U(240) + 46, 134)
    k = px.put(240, 0, 72)
    radio(k.to(16, 22), F + "mint"); jar(k.to(12, -12), F + "tomato", 14); jar(k.to(12, -26), F + "mustard", 18); mug(k.to(28, -4), "Gloss:azul")
    q = ledge(px, px.U(240), 178, 84)
    for i, c in enumerate(("petrol", "mustard", "salmon", "paper", "azul")):
        plate(q.to(-11, -32 + i * 16), 7, "Gloss:" + c); mug(q.to(-10, -32 + i * 16, 2.4), "Gloss:" + c)
    pendant(r.at(300, 200, r.h - 1), 56, 20, accent)
    # Table under the window
    rug(r.at(300, -150, 0, 90), 230, 190, F + "oat", accent)
    table_set(r, 300, -150, [(-62, -30, 0), (-62, 34, 0), (62, -30, 180), (62, 34, 180)], F + "tomato", accent)
    pendant(r.at(300, -150, r.h - 1), 78, 30, F + "mustard")
    picture(px, px.U(-150), 176, 100, 68, art, OAK); clock(px, px.U(60), 200)
    plant(r.at(432, -325), 105, F + "salmon", seed=seed); picture(px, px.U(-290), 176, 40, 52, 1, OAK)
    basket(r.at(440, 40), 22, 34, F + "tomato")
    # Bedroom
    rug(r.at(-262, -200, 0, 0), 170, 130, F + "wine" if seed % 2 else F + "navy", F + "ink", bands=3)
    bed_things(r, -378, -200, cover=cloth)
    lamp(r.at(-462, -105, 52), 38, F + "linen", "Gloss:mustard", 13); pile(r.at(-450, -88, 52), 2, seed, 17)
    picture(mx, mx.U(-200), 190, 96, 62, 0 if art else 3, WOOD); picture(mx, mx.U(20), 176, 42, 56, 2, OAK)
    s = r.face(-140, 30, 380, -1)
    picture(s, s.half + 60, 158, 62, 118, 4, F + "mustard"); hangers(s, s.half - 75, 178, 110, ["coat:petrol", "hat:mustard", "bag:leather"])
    plant(r.at(-190, 335), 88, F + "petrol", seed=seed + 4)
    pile(r.at(-440, 175, 210), 2, seed + 3, 34); basket(r.at(-448, 128, 208), 17, 20)
    pendant(r.at(-300, -40, r.h - 1), 40, 24, F + "linen", 1)
    # Way in
    mat(r.at(0, -330, 0, 90)); shoes(r.at(-96, -356, 0, 90), accent); shoes(r.at(-140, -354, 0, 86), F + "mustard")
    s = r.face(-140, 30, 380, 1)
    q = ledge(s, s.half - 40, 150, 100); books(q.to(0, -46), 44, seed); plant(q.to(-11, 22), 24, F + "mustard", seed=9, n=8); bottle(q.to(-9, 38), "Gloss:azul", 18, 4, None)
    picture(s, s.half + 82, 170, 58, 74, 1 if art == 3 else 3, WOOD)
    rug(r.at(-30, 40, 0, 0), 250, 80, F + "petrol", F + "ink", bands=5)


def house_bc(m, wall, low, accent, cloth, art, seed):
    """Houses B and C: living room with library, sofa under a gallery and a small kitchen behind the partition."""
    r = Room(m, 1000, 800, 300, 3, 130, 130)
    r.shell(wall, low, 104, beams=F + "walnut", cloth=cloth)
    r.boards(("pale1", "pale2", "pale3"))
    r.partition(200, 100, 380, wall, low, 104)
    px, back, mx, front = r.s
    # Sofa and low light
    rug(r.at(300, -150, 0, 0), 280, 210, accent, F + "ink", bands=4)
    cushion(r.at(452, -205, 43, 180), F + "mustard"); cushion(r.at(450, -160, 43, 172), F + "salmon"); cushion(r.at(452, -96, 43, 186), F + "paper")
    p = r.at(260, -150, 76); pile(p.to(6, -34), 3, seed); mug(p.to(-12, -8), "Gloss:tomato"); flowers(p.to(4, 30)); papers(p.to(-14, 12, .1), 2)
    for i, (y, w, h, k) in enumerate(((-226, 58, 44, art), (-150, 72, 92, 2), (-74, 58, 44, 1))):
        picture(px, px.U(y), 176, w, h, k, OAK if i % 2 else WOOD)
    lamp(r.at(440, -310), 165, F + "linen", "Gloss:brass", 26)
    plant(r.at(438, 0), 110, F + "petrol", seed=seed)
    # Library
    p = r.at(-462, 200, 195); pile(p.to(0, -24), 3, seed + 1, 26); plant(p.to(0, 20), 36, F + "salmon", seed=2, n=9)
    q = ledge(mx, mx.U(40), 150, 150); books(q.to(0, -70), 60, seed + 5); jar(q.to(-10, 4), F + "terracotta", 15); books(q.to(0, 16), 34, seed + 6); cactus(q.to(-10, 62), 14)
    q = ledge(mx, mx.U(40), 196, 150); books(q.to(0, -68), 36, seed + 7); flowers(q.to(-10, -14), "Gloss:mustard", h=16); books(q.to(0, 8), 60, seed + 8)
    # Record player and telly on a low board
    s = mx.put(40, 0)
    s.box(WOOD, 4, -85, 14, 42, 85, 50, True, 1); s.solid(4, -85, 0, 42, 85, 50)
    for x in (9, 36):
        for y in (-78, 78):
            s.box(DARK, x - 1.5, y - 1.5, 2, x + 1.5, y + 1.5, 14)
    if s.near:
        for y in (-84, -28, 28):
            s.poly(F + "oakdark", (42.2, y + 1.5, 16), (42.2, y + 54.5, 16), (42.2, y + 54.5, 48), (42.2, y + 1.5, 48)); s.box("Gloss:brass", 42, y + 25, 38, 44, y + 31, 40)
    telly(s.to(20, -20, 50), 100); radio(s.to(22, 62, 50), F + "tomato")
    # Desk corner under the left window: reading chair
    a = r.at(-314, -205, 0, 60)
    rug(r.at(-330, -200, 0, 0), 190, 170, F + "oat", F + "terracotta", bands=2)
    a.box(accent, -36, -38, 14, 34, 38, 42, True, 4); a.box(accent, -42, -38, 14, -22, 38, 92, True, 5)
    for y in (-46, 34):
        a.box(accent, -36, y, 14, 32, y + 12, 60, True, 4)
    for x in (-32, 28):
        for y in (-40, 40):
            a.box(WOOD, x - 2, y - 2, 2, x + 2, y + 2, 14)
    cushion(a.to(-20, 0, 42), F + "linen", 38); r.at(-314, -205).solid(-42, -42, 0, 42, 42, 60)
    lamp(r.at(-270, -330), 150, F + "salmon", DARK, 22); pile(r.at(-262, -160, 2.5), 4, seed + 9, 26)
    # Kitchen corner behind the partition
    r.checks(F + "paper", F + "petrol" if seed % 2 else F + "garage", 40, 212, 120, 479, 379)
    u = back.U(346)
    tiles(back, u - 128, 88, u + 130, 148); top = worktop(back, u, 256, front=accent, stove=True)
    cupboard(back, back.U(410), 186, 130, 64, colour=accent); hangers(back, back.U(276), 196, 106, ["pan", "ladle", "pan"])
    bottle(top.to(13, 2), "Gloss:tomato", 22); jar(top.to(13, 16), F + "oat")
    tiles(px, px.U(235) - 58, 74, px.U(235) + 58, 134)
    k = px.put(250, 0, 72); jar(k.to(12, 26), F + "mustard"); jar(k.to(12, 12), F + "terracotta", 20); fruit(k.to(20, -18), r=13, bowl="Gloss:salmon")
    q = ledge(px, px.U(250), 178, 84)
    for i, c in enumerate(("azul", "paper", "mint", "tomato", "paper")):
        plate(q.to(-11, -32 + i * 16), 7, "Gloss:" + c); mug(q.to(-10, -32 + i * 16, 2.4), "Gloss:" + c)
    pendant(r.at(340, 230, r.h - 1), 56, 20, F + "tomato"); pendant(r.at(-60, -120, r.h - 1), 58, 30, accent, 1)
    # Way in
    mat(r.at(0, -330, 0, 90), F + "wine"); shoes(r.at(96, -354, 0, 90), F + "navy")
    s = r.face(200, 100, 380, -1); hangers(s, s.half - 60, 178, 120, ["coat:tomato", "bag:petrol", "hat:linen"]); picture(s, s.half + 78, 165, 66, 84, art, WOOD)
    picture(back, back.U(-250), 176, 130, 78, 0 if art else 3, OAK); plant(r.at(-430, 335), 95, F + "mustard", seed=seed + 2)
    rug(r.at(-60, 120, 0, 90), 220, 90, F + "terracotta", F + "wine", bands=4)


def flat(m):
    """Attic flat of someone who works from home, not always legally."""
    r = Room(m, 1200, 900, 300, 1, 130)
    r.shell("Wall:ivory", "Wall:garage", 104, cloth=F + "mustard", beams=F + "walnut")
    r.boards(("deep1", "deep2", "deep3"))
    px, back, mx, front = r.s
    rug(r.at(-330, 230, 0, 0), 230, 210, F + "petrol", F + "ink", bands=4); bed_things(r, -478, 250, cover=F + "mustard", fold=F + "petrol")
    picture(mx, mx.U(250), 190, 104, 62, 2, OAK); lamp(r.at(-530, 150), 140, F + "linen", "Gloss:brass", 20); picture(mx, mx.U(40), 174, 74, 96, 0, WOOD)
    plant(r.at(-530, 40), 80, F + "salmon", seed=3); basket(r.at(-548, -170, 210), 18, 20); pile(r.at(-545, -225, 210), 3, 2, 32)
    # Desk with the plan of the next job
    d = r.at(544, -150, 76, 180)
    monitor(d.to(-14, 22)); papers(d.to(8, -34), 3); mug(d.to(12, -6), "Gloss:tomato"); lamp(d.to(-16, -56), 40, F + "petrol", DARK, 11)
    q = r.at(462, -150, 0, 0)
    q.cyl(DARK, 0, 0, 2, 7, 26, 20, 5); q.cyl("Gloss:steel", 0, 0, 7, 44, 2.6, n=8); q.box(DARK, -22, -23, 44, 22, 23, 52, True, 3); q.box(DARK, -26, -20, 58, -20, 20, 102, True, 2); q.box(DARK, -24, -3, 48, -20, 3, 60)
    q.solid(-26, -23, 0, 22, 23, 52)
    s = px
    s.block(OAK, s.U(-150) - 92, 132, s.U(-150) + 92, 232, 0, 3); s.block(F + "kraft", s.U(-150) - 88, 136, s.U(-150) + 88, 228, 3, 3.4)
    if m.level < 2:
        spots = []
        for i, (x, y, w, h, c) in enumerate(((-80, 180, 34, 26, "paper"), (-34, 188, 28, 32, "sky"), (8, 176, 40, 28, "pearl"), (54, 190, 26, 30, "paper"), (-70, 144, 30, 24, "oat"), (-20, 146, 36, 24, "paper"), (38, 142, 34, 26, "mint"))):
            u = s.U(-150) + x
            s.quad(F + c, u, y, u + w, y + h, 3.8); s.quad(F + ("ink" if i % 2 else "hill"), u + 3, y + 7, u + w - 3, y + h - 4, 4); spots.append((u + w / 2, y + h - 2))
        for (a, b), (c, e) in zip(spots, spots[1:]):
            k = math.hypot(c - a, e - b); nu, nv = -(e - b) / k * .5, (c - a) / k * .5
            f = [s.at(a - nu, b - nv, 4.6), s.at(c - nu, e - nv, 4.6), s.at(c + nu, e + nv, 4.6), s.at(a + nu, b + nv, 4.6)]
            m.poly(F + "tomato", *f); m.poly(F + "tomato", *f[::-1])
        for a, b in spots:
            s.block("Gloss:tomato", a - 1.4, b - 1.4, a + 1.4, b + 1.4, 4, 6.5)
    p = r.at(552, 0, 130); plant(p.to(0, -8), 34, F + "mustard", seed=6, n=8); pile(p.to(0, 12), 2, 8, 20)
    rug(r.at(430, -120, 0, 0), 250, 170, F + "wine", F + "ink")
    # Kitchen along the back
    r.checks(F + "paper", F + "garage", 40, -190, -429, 210, -270)
    u = front.U(10); tiles(front, u - 170, 88, u + 170, 148); top = worktop(front, u, 340, front=F + "moss", stove=True)
    cupboard(front, front.U(-90), 186, 140, 64, colour=F + "moss"); hangers(front, front.U(100), 196, 130, ["pan", "ladle", "pan", "cloth:mustard"])
    bottle(top.to(14, 10), "Gloss:pine", 26); bottle(top.to(13, 20), "Gloss:lemon", 22); jar(top.to(13, -8), F + "terracotta"); fruit(top.to(28, 6), r=13)
    # Armchair of the player's visitors: weights and a punching bag
    b = r.at(350, 300)
    b.rod("Gloss:steel", (0, 0, r.h), (0, 0, 212), .8); b.turn(F + "tomato", 0, 0, [(9, 92), (19, 97), (19, 205), (8, 212)], 14, bottom=True); b.cyl(F + "paper", 0, 0, 148, 160, 19.2, n=14, cap=False)
    b.solid(-17, -17, 92, 17, 17, 212)
    for i, y in enumerate((-34, 0, 34)):
        w = r.at(520, 300 + y, 2, 0); w.rod("Gloss:steel", (-12, 0, 7), (12, 0, 7), 1.6)
        for x in (-14, 14):
            w.box(DARK, x - 5, -7, 0, x + 5, 7, 14, True, 3)
    picture(px, px.U(240), 176, 80, 104, 3, DARK); clock(back, back.U(170), 210, 18, F + "tomato"); rug(r.at(430, 300, 0, 90), 260, 190, F + "garage", F + "ink")
    plant(r.at(540, 400), 90, F + "petrol", seed=8); mat(r.at(0, 385, 0, 90), F + "mustard"); hangers(back, back.U(-150), 178, 110, ["coat:black", "hat:black", "bag:moss"]); shoes(r.at(-110, 402, 0, -90), DARK)
    pendant(r.at(-330, 60, r.h - 1), 40, 26, F + "linen", 1); pendant(r.at(10, -330, r.h - 1), 60, 20, F + "moss"); pendant(r.at(330, -60, r.h - 1), 70, 28, F + "petrol")


def market(m):
    r = Room(m, 1200, 900, 320, 1, 200)
    r.shell("Wall:cloud", "Wall:mint", 96, cloth=None, cornice=F + "mint")
    r.checks(F + "paper", F + "mint", 60)
    px, back, mx, front = r.s
    # Wall behind the counter
    for i, z in enumerate((128, 172, 216)):
        q = ledge(px, px.U(100), z, 250, OAK, 24)
        goods(q.to(0, -122), 244, 20 + i, ("bottle", "tin", "box") if i else ("bottle", "bottle", "tin"), 28, 20)
    c = r.at(400, 100, 105, 180); jar(c.to(16, 66), "Gloss:tomato", 18, 8, "Gloss:steel"); jar(c.to(16, 46), "Gloss:lemon", 18, 8, "Gloss:steel"); plant(c.to(-12, 76), 26, F + "salmon", seed=5, n=8)
    stool(r.at(495, 60), 62, F + "mint"); mat(r.at(330, 100, 0, 0), F + "petrol", 150, 46)
    # Back wall between and beside the shelves that open
    rack(front.put(60, 0), 200, 200, 42, 5, F + "mint", "shop", 3); rack(front.put(300, 0), 190, 200, 42, 5, F + "mint", "shop", 4)
    chalk(front, front.U(-300), 212, 110, 70)
    # Island with fruit
    p = r.at(-90, 20)
    p.box(OAK, -60, -140, 2, 60, 140, 52, True); p.box(WOOD, -62, -142, 52, 62, 142, 56, c=1); p.solid(-62, -142, 0, 62, 142, 72)
    for i, (y, a, b) in enumerate(((-102, "orange", "lemon"), (-34, "tomato", "lime"), (34, "aubergine", "terracotta"), (102, "leaf", "lemon"))):
        for x, tone in ((-30, a), (30, b)):
            produce(p.to(x, y, 56), tone, 62, 50, 6.4, i)
    for y in (-70, 70):
        pendant(r.at(-90, 20 + y, r.h - 1), 88, 28, F + "petrol")
    # Beside the fridge and the door
    for y, tone in ((40, "tomato"), (110, "azul")):
        q = mx.put(y, 26); q.box(F + tone, -22, -30, 2, 22, 30, 26, c=1); q.box(F + tone, -22, -30, 27, 22, 30, 51, c=1); q.solid(-22, -30, 0, 22, 30, 51)
        if q.near:
            for z in (26, 51):
                for i in range(3):
                    for j in range(4):
                        bottle(q.to(-14 + i * 14, -22 + j * 15, z - 6), "Gloss:pine", 20, 3, None) if z == 51 else None
    picture(mx, mx.U(150), 196, 120, 80, 1, OAK); picture(mx, mx.U(300), 190, 80, 100, 3, OAK)
    for i, tone in enumerate(("oat", "linen", "oat")):
        s = r.at(-520 + i * 62, 385, -11, 90 + i * 7); sacks(s, F + tone, 2 if i % 2 else 3)
    r.at(-458, 385).solid(-90, -32, 0, 90, 32, 40)
    basket(r.at(230, 390), 24, 40, F + "salmon"); basket(r.at(290, 392), 24, 40, F + "petrol"); plant(r.at(540, 392), 110, F + "terracotta", seed=7)
    w = r.at(0, 0)
    bunting(w, (-578, -200, 300), (578, 260, 300), 300); bunting(w, (-578, 260, 300), (578, -200, 300), 300); clock(px, px.U(-60), 250, 18, F + "mint"); mat(r.at(0, 370, 0, 90), F + "petrol", 180, 70)
    lights = ((-380, -250), (300, 260))
    for x, y in lights:
        pendant(r.at(x, y, r.h - 1), 18, 70, F + "steel", 2)


# The weapons on the seller's table: name, place on the table from its centre, turn. They lie on their side.
GUNS = [("KA47", 26, -208, 82), ("MK4A", 26, -100, 98), ("MX7", 26, 0, 84), ("VX9", 26, 100, 96), ("GR12", 26, 205, 84),
        ("AWX", -36, -120, 90), ("R880", -36, 130, 90), ("PX9S", -40, -196, 60), ("DesertHawk", -40, 200, 118)]

# The boards with weapons of the game, by wall: middle along the wall in room coordinates, base, width, height.
BOARDS = {0: (0, 218, 560, 124), 1: (-230, 232, 340, 112), 3: (-190, 214, 420, 130)}
# What hangs on them, at real size: name, wall, middle along the wall, height of the middle. TOWN_HUNG repeats it: change both.
HUNG = [("KA47", 0, -185, 319), ("AWX", 0, 0, 319), ("MK4A", 0, 185, 319),
        ("VX9", 0, -185, 280), ("R880", 0, 0, 280), ("GR12", 0, 185, 280),
        ("PX9S", 0, -185, 241), ("MX7", 0, 0, 241), ("DesertHawk", 0, 185, 241),
        ("AWX", 1, -148, 309), ("VX9", 1, -312, 309), ("R880", 1, -148, 267), ("MX7", 1, -312, 267),
        ("AWX", 3, -290, 316), ("VX9", 3, -90, 316), ("R880", 3, -290, 272), ("MX7", 3, -90, 272), ("PX9S", 3, -290, 235), ("DesertHawk", 3, -90, 235)]
# Measured on the meshes: length, height, how far the pegs stand out, and two places from the middle where they carry it.
HELD = {"KA47": (88, 29.4, 10, ((-27, 1.8), (20, 5.4))), "MK4A": (84, 32.4, 10, ((-29, -.3), (19, 3.7))),
        "MX7": (58.9, 32.8, 9, ((-19, 3.1), (11, 3.6))), "VX9": (84, 30.3, 10, ((-27.5, 5.4), (14.5, 4.4))),
        "GR12": (84.2, 33, 15, ((-29, 1.3), (19, 2.3))), "AWX": (118, 29.6, 13, ((-50, -12.5), (27, -6.1))),
        "R880": (97, 21, 9, ((-30, -4), (22, .1))), "PX9S": (37.1, 17.5, 7, ((-7.5, -1.1), (10, 4.4))),
        "DesertHawk": (27, 15.8, 8, ((-2, -1.3), (8, 2.5)))}


def weapon_board(r, side):
    """Board with the pegs of its weapons. The weapons are the models of the game (HUNG), muzzle to the left."""
    s, (along, base, w, h) = r.s[side], BOARDS[side]
    pegboard(s, s.U(along), base, w, h, F + ("oat" if side == 3 else "garage"))
    if s.m.level == 0:
        for name, wall, x, z in HUNG:
            if wall == side:
                for dx, dz in HELD[name][3]:
                    s.block("Gloss:brass", s.U(x) + dx - .6, z + dz - 1.2, s.U(x) + dx + .6, z + dz, 3, 3 + HELD[name][2])


def ammo_box(p, colour, size=0, full=True):
    """Open box of rounds: 0 a metal can, 1 a carton of pistol rounds, 2 shotgun shells."""
    w, d, h = ((14, 24, 17), (11, 17, 7), (13, 18, 9))[size]
    p.box(colour, -w / 2, -d / 2, 0, w / 2, d / 2, h, c=.5)
    if not p.near or not full:
        return
    p.box(F + "ink", -w / 2 + 1, -d / 2 + 1, h, w / 2 - 1, d / 2 - 1, h + .3)
    p.box(F + "mustard", -w / 2 - .3, -d * .3, h * .3, -w / 2, d * .3, h * .7)
    rows, columns = (3, 5) if size != 1 else (3, 6)
    for i in range(rows):
        for j in range(columns):
            x, y = (i + .5) / rows * (w - 3) - (w - 3) / 2, (j + .5) / columns * (d - 3) - (d - 3) / 2
            if size == 2:
                p.cyl("Gloss:tomato", x, y, h, h + 3.5, 1.3, n=6)
            else:
                p.turn("Gloss:brass", x, y, [(1.1, h), (1.1, h + 2), (.2, h + 5)], 5)


def round_down(p, size=5.4):
    """A loose round lying on the table."""
    if p.near:
        p.rod("Gloss:brass", (0, 0, 0), (size, 0, 0), 1.1); p.rod("Gloss:terracotta", (size, 0, 0), (size * 1.5, 0, 0), .7)


SPIN = (130, 0, 272)  # centre and radius of the turntable, in centimetres of the room


def turntable(r):
    """Fixed base, light ring and rope. The disc itself is `disc`, because it turns with the car."""
    x, y, radius = SPIN
    p = r.at(x, y)
    p.cyl(F + "ink", 0, 0, 2, 9, radius, n=40)
    for i in range(40):
        a, b = i * math.pi / 20, (i + 1) * math.pi / 20
        at = lambda k, q, z: (q * math.cos(k), q * math.sin(k), z)
        p.poly("Glow:day", at(a, radius + .4, 4), at(a, radius + .4, 7), at(b, radius + .4, 7), at(b, radius + .4, 4))
    # Rope posts, open towards the kiosk; they also explain why nobody walks onto the disc.
    ring = radius + 22
    posts = [(ring * math.cos(k * math.pi / 6), ring * math.sin(k * math.pi / 6)) for k in range(12)]
    for i, (a, b) in enumerate(posts):
        p.turn("Gloss:brass", a, b, [(11, 0), (11, 2.5), (2.2, 5), (2.2, 86), (4, 89), (0.5, 94)], 8)
        c, d = posts[(i + 1) % 12]
        steps = 5 if p.near else 1
        for k in range(steps):
            f, g = k / steps, (k + 1) / steps
            low = lambda t: 82 - 60 * t * (1 - t) if p.near else 82
            p.rod(F + "tomato", (a + (c - a) * f, b + (d - b) * f, low(f)), (a + (c - a) * g, b + (d - b) * g, low(g)), 1.7)
    for k in range(3):
        half, depth = ((ring, ring * .4), (ring * .9, ring * .7), (ring * .6, ring))[k]
        p.solid(-half, -depth, 0, half, depth, 90)
    # Kiosk with the screen where the car is chosen
    k = r.at(-250, 0, 0, 180)
    k.box(F + "azul", -18, -26, 0, 18, 26, 6, True, 2); k.box(F + "paper", -8, -14, 6, 8, 14, 96, c=2); k.solid(-18, -26, 0, 18, 26, 112)
    k.poly(F + "ink", (-14, -30, 116), (18, -30, 96), (18, 30, 96), (-14, 30, 116)); k.box(F + "ink", -14, -30, 92, 16, 30, 96)
    k.poly("Glow:screen", (-11, -27, 114.8), (15, -27, 98.6), (15, 27, 98.6), (-11, 27, 114.8))
    # Light above the car
    for i in range(24 if p.near else 12):
        n = 24 if p.near else 12
        a, b = i * 2 * math.pi / n, (i + 1) * 2 * math.pi / n
        A, B = (math.cos(a), math.sin(a)), (math.cos(b), math.sin(b))
        z = r.h - 42
        p.poly("Glow:day", *[(q * K[0], q * K[1], z) for K, q in ((A, 188), (B, 188), (B, 210), (A, 210))])
        p.rod(F + "steel", (212 * A[0], 212 * A[1], z + 4), (212 * B[0], 212 * B[1], z + 4), 4)
    for i in range(4):
        a = math.pi / 4 + i * math.pi / 2
        p.rod(DARK, (205 * math.cos(a), 205 * math.sin(a), r.h - 38), (205 * math.cos(a), 205 * math.sin(a), r.h), .7)


def disc(m):
    """The part that turns with the car: its own mesh, 9 cm tall, with the origin at its centre."""
    x, y, radius = SPIN
    p, r = Put(m, 0, 0), radius - 12
    p.cyl("Gloss:steel", 0, 0, 0, 9, r + 4, r, n=48)
    p.cyl("Gloss:paper", 0, 0, 8.6, 9.2, r - 3, n=48)
    if m.level == 0:
        for i in range(12):
            p.to(0, 0, 9.2, i * 30).box(F + "azul", r - 57, -1.5, 0, r - 7, 1.5, .3)


def guns(m):
    """The desk of the seller fills the far half. Only the near half is dressed."""
    r = Room(m, 1000, 1000, 400, 2, 600)
    r.shell("Wall:ivory", "Wall:shade", 120, beams=F + "walnut", cornice=F + "walnut", skirt=F + "walnut", rail=F + "walnut", frame=F + "walnut")
    r.boards(("deep1", "deep2", "deep3"))
    px, back, mx, front = r.s
    weapon_board(r, 3)
    for x in (-350, -30):
        rack(front.put(x, 0), 100, 150, 40, 4, F + "walnut", "ammo", int(-x))
    weapon_board(r, 1)
    for x, tone in ((-430, "tomato"),):
        s, u = back, back.U(x)
        s.block(OAK, u - 38, 130, u + 38, 214, 0, 2)
        for k, (q, c) in enumerate(((34, "paper"), (27, "ink"), (20, "paper"), (13, tone), (5, "paper"))):
            m.poly(F + c, *[s.at(u + q * math.cos(a * math.pi / 8), 172 + q * math.sin(a * math.pi / 8), 2.3 + k * .3) for a in range(16)])
    # The seller's table. The nine weapons on it are the models of the game (GUNS).
    p = r.at(190, 0)
    p.box(WOOD, -58, -285, 2, 58, 285, 84, True); p.solid(-64, -292, 0, 64, 292, 92)
    p.box(OAK, -64, -292, 84, 64, 292, 90, c=1); p.box(F + "felt", -56, -284, 90, 56, 284, 90.6)
    if p.near:
        for i in range(6):
            y = -282 + i * 94.4
            p.poly(F + "walnut", (-58.3, y + 5, 10), (-58.3, y + 5, 78), (-58.3, y + 89, 78), (-58.3, y + 89, 10))
            p.box("Gloss:brass", -60, y + 40, 44, -58.3, y + 54, 47)
    q = p.to(0, 0, 90.6)
    for x, y, yaw, tone, size in ((-38, -262, 8, "moss", 0), (-8, -266, -6, "moss", 0), (-40, 22, 4, "azul", 1), (-40, 256, -10, "tomato", 1), (-6, 264, 6, "mustard", 2), (34, 262, -4, "moss", 0), (36, -262, 5, "petrol", 2), (-44, -8, -8, "tomato", 1), (-46, 4, 12, "mustard", 2), (4, -152, 0, "moss", 0), (8, 52, 6, "azul", 1), (4, 152, -7, "tomato", 2)):
        ammo_box(q.to(x, y, 0, yaw), F + tone, size)
    for i, (x, y) in enumerate(((-46, 58), (-40, 66), (-49, 70), (-34, 60), (-44, -226), (-36, -220), (-50, -218), (-46, 218), (-38, 224), (-50, 228))):
        round_down(q.to(x, y, 1.4, i * 67), 5.4 if i < 7 else 7.4)
    # Wall behind the seller
    weapon_board(r, 0)
    for x, seed in ((-150, 7), (150, 19)):
        k = r.at(440, x, 0, 180); k.box(WOOD, -34, -140, 2, 26, 140, 74, True); k.box(OAK, -34, -143, 74, 29, 143, 79, c=1); k.solid(-34, -143, 0, 29, 143, 79)
        for j in range(6):
            ammo_box(k.to(-4, -115 + j * 46, 79, (j * 7 + seed) % 11 - 5), F + ("moss", "tomato", "azul", "mustard")[(j + seed) % 4], j % 3, j % 3 == 1)
    for y in (-150, 150):
        pendant(r.at(190, y, r.h - 1), 130, 36, F + "moss")
    # In front: a target to look at and room to walk
    stool(r.at(70, -190), 62, F + "wine"); stool(r.at(70, 190), 62, F + "wine")
    rug(r.at(-130, 0, 0, 90), 320, 230, F + "wine", F + "ink", bands=3)
    drum(r.at(-440, -410)); r.at(-440, -410, 89).cyl(OAK, 0, 0, 0, 4, 34, n=14); plant(r.at(-440, 405), 100, F + "shade", seed=2); mat(r.at(-440, 0, 0, 0), F + "moss", 260, 60)


def cars(m):
    r = Room(m, 1000, 1000, 400, 2, 600)
    r.shell("Wall:cloud", "Wall:azure", 120, cornice=F + "azul", rail=F + "paper", skirt=F + "azul", frame=F + "azul")
    r.checks(F + "paper", F + "ink", 80)
    px, back, mx, front = r.s
    car_picture(back, back.U(-240), 215, 190, 104, "tomato", "pearl"); car_picture(front, front.U(-240), 235, 200, 110, "mustard", "sky"); car_picture(front, front.U(-420), 235, 96, 60, "mint", "pearl"); car_picture(front, front.U(-60), 235, 96, 60, "azul", "oat")
    # Desk: papers, model car, keys
    d = r.at(-240, -444, 76, 90); monitor(d.to(-10, -34)); papers(d.to(8, 14), 3); mug(d.to(14, 38), "Gloss:mustard")
    c = d.to(2, 52, 0, 90)
    c.box("Gloss:tomato", -13, -6, 2, 13, 6, 6, c=1); c.box("Gloss:ink", -6, -5, 6, 5, 5, 9.4, c=1)
    for x in (-8, 8):
        for y in (-6, 6):
            c.box(DARK, x - 2.4, y - .8, 0, x + 2.4, y + .8, 4.8)
    for x in (-290, -190):
        chair(r.at(x, -345, 0, -90), F + "steel", F + "azul")
    hangers(front, front.U(-420), 166, 90, ["key:tomato", "key:azul", "key:mustard", "key:mint", "key:paper", "key:salmon"])
    # Tyres and rims
    for i in range(4):
        tyre(r.at(-430, 405, 2 + i * 20.6, i * 17), 38, 20)
    r.at(-430, 405).solid(-38, -38, 0, 38, 38, 84)
    for x in (-60, 10):
        q = r.at(x, 440, 2); tyre(q, 34, 20); tyre(q.to(0, 0, 20.6), 34, 20); tyre(q.to(0, 0, 41.2), 34, 20)
    r.at(-25, 440).solid(-70, -34, 0, 70, 34, 64)
    # Sofa corner and stage with an engine
    cushion(r.at(-290, 452, 43, -90), F + "tomato"); cushion(r.at(-196, 452, 43, -82), F + "paper"); rug(r.at(-240, 330, 0, 90), 260, 170, F + "azul", F + "ink")
    t = r.at(-240, 330); t.box(F + "paper", -36, -24, 36, 36, 24, 40, True, 1); t.box("Gloss:steel", -3, -3, 2, 3, 3, 36); t.box("Gloss:steel", -18, -14, 2, 18, 14, 4); t.solid(-36, -24, 0, 36, 24, 40); pile(t.to(-14, 0, 40), 3, 4, 26); mug(t.to(18, 6, 40), "Gloss:tomato")
    turntable(r)
    e = r.at(415, -395, 0, 90)
    e.box(F + "azul", -44, -56, 2, 44, 56, 17, True, 2); e.solid(-46, -58, 0, 46, 58, 92)
    e.box("Gloss:steel", -20, -34, 34, 20, 34, 60, True, 2); e.box("Gloss:steel", -14, -30, 26, 14, 30, 34, True)
    for q in (-1, 1):
        e.box("Gloss:tomato", q * 24 - 9, -32, 58, q * 24 + 9, 32, 74, True, 3)
        for i in range(4):
            e.rod("Gloss:steel", (q * 20, -24 + i * 16, 54), (q * 34, -24 + i * 16, 40), 2.4)
        for y in (-26, 26):
            e.rod(DARK, (q * 18, y, 34), (q * 30, y, 17), 2)
    e.turn("Gloss:steel", 0, 0, [(16, 74), (16, 80), (20, 81), (20, 90), (6, 92)], 14); e.to(0, 36, 47).box(DARK, -13, 0, -13, 13, 5, 13, True, 4)
    pendant(r.at(-250, 340, r.h - 1), 90, 80, F + "steel", 2); pendant(r.at(-250, -340, r.h - 1), 90, 80, F + "steel", 2)
    plant(r.at(-440, -410), 120, F + "azul", seed=4); mat(r.at(-440, 0, 0, 0), F + "azul", 260, 60)
    w = r.at(0, 0); bunting(w, (-478, -478, 380), (-20, 478, 380), 385, 34); bunting(w, (-478, 478, 380), (-20, -478, 380), 385, 34)


def warehouse(m):
    r = Room(m, 1400, 1000, 450, 0, 380)
    px, back, mx, front = r.s
    for s in r.s:
        gap = 380 if s.name == 0 else 0
        runs = [(0, s.half - gap / 2), (s.half + gap / 2, s.width)] if gap else [(0, s.width)]
        for a, b in runs:
            s.quad(F + "mustard", a, 0, b, 18, .4); s.quad(F + "garage", a, 18, b, 92 if not gap else 92, .4)
    if m.level < 2:
        for x in (-560, -280, 0, 280, 560):
            m.box(F + "azul", x - 9, -479, 416, x + 9, 479, 440, True)
            for y in (-471, 471):
                m.box(F + "azul", x - 9, y - 8, 0, x + 9, y + 8, 440)
    # Lane for the car, with hazard edges
    z = 2.4
    for y in (-190, 190):
        for i in range(24 if m.level == 0 else 1):
            x0, x1 = (-20 + i * 29, -20 + i * 29 + 29) if m.level == 0 else (-20, 679)
            m.poly(F + ("mustard" if i % 2 == 0 else "black"), (x0, y - 7, z), (x1, y - 7, z), (x1, y + 7, z), (x0, y + 7, z))
    # High racks at the back, tools and bench beside the entrance
    rack(back.put(-330, 0), 250, 260, 62, 4, F + "orange", "carton", 5); rack(mx.put(-60, 0), 220, 260, 62, 4, F + "orange", "carton", 6)
    b = back.put(470, 0)
    b.box(OAK, 0, -110, 78, 62, 110, 86, True); b.solid(0, -110, 0, 62, 110, 86)
    for y in (-100, 90):
        for x in (4, 48):
            b.box(DARK, x, y, 0, x + 10, y + 10, 78)
    b.box(F + "tomato", 8, -84, 12, 52, -6, 74, True, 2); tools(back, back.U(470), 130, 190, 100)
    if b.near:
        for i in range(4):
            b.box("Gloss:steel", 52, -78, 22 + i * 13, 54, -12, 24 + i * 13)
    v = b.to(40, 70, 86); v.box(F + "azul", -10, -8, 0, 10, 8, 10, c=1); v.box("Gloss:steel", -12, -9, 10, -3, 9, 18); v.box("Gloss:steel", 3, -9, 10, 12, 9, 18); v.rod("Gloss:steel", (12, 0, 7), (26, 0, 7), 1.2)
    radio(b.to(20, 20, 86), F + "tomato"); mug(b.to(44, 0, 86), "Gloss:paper"); lamp(b.to(14, -96, 86), 46, F + "steel", DARK, 13)
    # Goods on pallets, clear of the lane
    p = r.at(330, -350); pallet(p); p.solid(-45, -55, 0, 45, 55, 92)
    for i, (x, y, z0) in enumerate(((-22, -28, 13), (-22, 26, 13), (22, -28, 13), (22, 26, 13), (-18, -18, 51), (14, 20, 51))):
        carton(p.to(x, y, z0, i * 3 - 6), 50, 42, 38 if z0 < 20 else 34, F + ("kraft" if i % 3 else "oat"), False)
    p = r.at(140, -370, 0, 90); pallet(p); sacks(p.to(-22, 0), F + "linen", 4); sacks(p.to(24, 0), F + "oat", 3); p.solid(-46, -56, 0, 46, 56, 74)
    drum(r.at(520, -420), F + "tomato"); drum(r.at(584, -430), F + "azul"); drum(r.at(556, -366), F + "mustard"); cone(r.at(450, -240)); cone(r.at(630, -240)); cone(r.at(630, 240)); cone(r.at(-60, 220))
    for x in (-420, -60, 300, 560):
        pendant(r.at(x, 0, 416), 26, 38, F + "petrol")
    for i in range(3):
        tyre(r.at(-120, 440, 2 + i * 20.6, i * 21), 36, 20)
    r.at(-120, 440).solid(-36, -36, 0, 36, 36, 64)


def pharmacy(m):
    r = Room(m, 900, 900, 320, 3, 200)
    r.shell("Wall:cloud", "Wall:mint", 104, cornice=F + "mint", rail=F + "pine", frame=F + "pine", skirt=F + "pine")
    r.checks(F + "paper", F + "mint", 50)
    px, back, mx, front = r.s
    rack(back.put(270, 0), 270, 220, 40, 5, F + "paper", "med", 7); rack(px.put(130, 0), 200, 220, 40, 5, F + "paper", "med", 8)
    cross(back, back.U(-70), 262, 26); cross(mx, mx.U(-60), 210, 30)
    c = r.at(180, -10, 105, 90)
    s = c.to(0, -52); s.box("Gloss:steel", -12, -12, 0, 12, 12, 8, c=1); s.cyl("Gloss:steel", 0, 0, 8, 11, 13, n=14)
    q = c.to(4, 8); q.cyl("Gloss:paper", 0, 0, 0, 12, 6, 9, 12, inside=True, cap=False); q.rod(OAK, (0, 0, 4), (6, 9, 22), 1.4); flowers(c.to(-8, 58), "Gloss:mint", h=18)
    for i, tone in enumerate(("tomato", "azul", "paper")):
        c.to(12, -24 + i * 9).box(F + tone, -4, -3.6, 0, 4, 3.6, 10)
    # Waiting corner
    for x in (-360, -300, -240):
        p = r.at(x, -395, 0, 90)
        p.box("Gloss:mint", -20, -26, 42, 22, 26, 46, True, 2); p.box("Gloss:mint", -22, -26, 50, -16, 26, 88, True, 2); p.box(F + "steel", -16, -3, 2, 14, 3, 42)
    r.at(-300, -395).solid(-88, -24, 0, 88, 24, 46)
    plant(r.at(-395, -390), 110, F + "pine", seed=3); t = r.at(-185, -390); t.cyl(F + "paper", 0, 0, 44, 47, 22, n=14, bottom=True); t.cyl(F + "steel", 0, 0, 2, 44, 2.4, n=8); pile(t.to(0, 0, 47), 3, 5, 24)
    # Eye chart, posters, scale, water
    s, u = mx, mx.U(-230)
    s.block(F + "paper", u - 32, 130, u + 32, 222, 0, 2)
    for i in range(6 if m.level == 0 else 0):
        k, size = i + 1, 13 - i * 2
        for j in range(k):
            a = u + (j - (k - 1) / 2) * (size + 3.4); b = 206 - i * 13
            s.quad(DARK, a - size / 2, b - size / 2, a + size / 2, b + size / 2, 2.2); s.quad(F + "paper", a - size / 4, b - size / 4, a + size / 2, b + size / 8, 2.4)
    picture(mx, mx.U(180), 186, 74, 96, 2, F + "pine"); picture(px, px.U(-120), 180, 90, 66, 0, F + "pine"); picture(px, px.U(-260), 180, 60, 82, 1, F + "pine"); clock(front, front.U(150), 252, 17, F + "pine")
    w = px.put(-20, 26); w.box(F + "paper", -16, -16, 2, 16, 16, 96, c=2); w.turn("Gloss:sky", 0, 0, [(6, 96), (14, 104), (14, 132), (5, 136)], 12); w.solid(-16, -16, 0, 16, 16, 134); w.box("Gloss:azul", 16, -7, 74, 20, -3, 80, True); w.box("Gloss:tomato", 16, 3, 74, 20, 7, 80, True)
    s = px.put(-330, 30); s.box(F + "steel", -22, -18, 2, 22, 18, 8, c=2); s.box(F + "paper", -24, -4, 8, -18, 4, 130); s.box("Gloss:mint", -24, -14, 126, -14, 14, 150, True, 2); s.solid(-24, -18, 0, 22, 18, 140)
    rug(r.at(180, -100, 0, 90), 220, 90, F + "pine", F + "ink"); mat(r.at(0, -370, 0, 90), F + "pine", 180, 70)
    for x, y in ((-200, -150), (200, -150), (-200, 220), (200, 220)):
        pendant(r.at(x, y, r.h - 1), 12, 60, F + "paper", 2)


def jewelry(m):
    r = Room(m, 900, 900, 320, 3, 200)
    r.shell("Wall:pearl", "Wall:garage", 110, rail="Gloss:brass", cornice="Gloss:brass", frame="Gloss:brass", skirt=F + "ink", cloth=F + "wine")
    r.checks(F + "paper", F + "ink", 90)
    px, back, mx, front = r.s
    rug(r.at(0, -110, 0, 90), 330, 250, F + "wine", F + "ink", "Gloss:brass", bands=3); chandelier(r.at(0, 0, r.h - 1), 60)
    # Lit niches with busts
    for i, x in enumerate((-300, -190, -80)):
        s, u = back, back.U(x)
        s.block("Gloss:brass", u - 40, 128, u + 40, 232, 0, 4); s.quad(F + "ink", u - 36, 132, u + 36, 228, 4.2); s.block("Glow:warm", u - 34, 222, u + 34, 226, 4.2, 9)
        s.block("Gloss:brass", u - 36, 130, u + 36, 134, 4, 28); bust(s.put(x, 17, 134), F + ("wine", "petrol", "pine")[i])
        for k in (-22, 22):
            q = s.put(x + k, 18, 134); q.box(F + "paper", -4, -4, 0, 4, 4, 5); ball(q.to(0, 0, 7), "Gloss:" + ("sky", "tomato", "mint")[i], 2.2, 6)
    for y in (-250, -100, 50, 200):
        for s in (mx, px):
            u = s.U(y); s.block("Gloss:brass", u - 3, 182, u + 3, 206, 0, 5); s.put(y, 12, 200).cyl("Glow:warm", 0, 0, 0, 18, 7, 10, 10, cap=False, inside=True)
    picture(mx, mx.U(-175), 196, 92, 120, 4, "Gloss:brass"); picture(px, px.U(-175), 196, 92, 120, 4, "Gloss:brass"); picture(mx, mx.U(125), 196, 96, 70, 0, "Gloss:brass"); picture(px, px.U(125), 196, 96, 70, 2, "Gloss:brass")
    # Round plinths with single pieces under glass
    for x, y, c in ((-330, -120, "wine"), (330, -120, "petrol")):
        p = r.at(x, y); p.turn(F + "ink", 0, 0, [(30, 0), (30, 6), (24, 9), (24, 88), (30, 92), (30, 96)], 16); p.solid(-26, -26, 0, 26, 26, 130); bust(p.to(0, 0, 96, -90), F + c)
        p.cyl("Gloss:brass", 0, 0, 96, 98, 27, 26, 16)
        for k in range(4):
            a = math.radians(45 + 90 * k); p.rod("Gloss:brass", (math.cos(a) * 24, math.sin(a) * 24, 98), (math.cos(a) * 24, math.sin(a) * 24, 136), .5)
        p.cyl("Gloss:brass", 0, 0, 136, 137.5, 26, n=16, bottom=True)
    b = r.at(-220, 150, 95, -90); bust(b.to(-14, -52), F + "petrol"); bust(b.to(-14, 52), F + "wine"); flowers(b.to(-12, 0), "Gloss:brass", ("paper", "salmon", "paper"), 18)
    for x in (-60, 60):
        q = r.at(x, -40); q.turn(F + "wine", 0, 0, [(20, 34), (24, 38), (24, 46), (20, 50)], 14, bottom=True); q.cyl("Gloss:brass", 0, 0, 2, 34, 3, n=8); q.cyl("Gloss:brass", 0, 0, 2, 4, 17, n=12); q.solid(-20, -20, 0, 20, 20, 50)
    for x in (-385, 385):
        plant(r.at(x, -385), 120, "Gloss:brass", seed=6)
    mat(r.at(0, -375, 0, 90), F + "wine", 180, 70)


TYPES = {
    "HouseA": lambda m: house_ad(m, "Wall:cloud", "Wall:mint", F + "pine", F + "salmon", 0, 1),
    "HouseB": lambda m: house_bc(m, "Wall:oat", "Wall:garage", F + "petrol", F + "tomato", 3, 11),
    "HouseC": lambda m: house_bc(m, "Wall:sky", "Wall:cloud", F + "wine", F + "mustard", 0, 24),
    "HouseD": lambda m: house_ad(m, "Wall:pearl", "Wall:shade", F + "navy", F + "azul", 3, 6),
    "Terrace": flat, "Guns": guns, "Cars": cars, "Market": market, "Warehouse": warehouse, "Pharmacy": pharmacy, "Jewelry": jewelry,
}
# Centre of each room in the plan, the lamp that lights it (x, y, z, strength) and where it stands.
LIGHTS = {"HouseA": [(300, -100, 200), (-300, -60, 210)], "HouseD": [(300, -100, 200), (-300, -60, 210)], "HouseB": [(-60, -120, 200), (340, 200, 200)],
          "HouseC": [(-60, -120, 200), (340, 200, 200)], "Terrace": [(-330, 60, 210), (330, -60, 200)], "Guns": [(190, 0, 235), (-250, 0, 330)], "Cars": [(130, 0, 330), (-280, 200, 300)],
          "Market": [(-90, 20, 210), (330, 100, 250)], "Warehouse": [(-240, 0, 360), (420, 0, 360)], "Pharmacy": [(0, 40, 225)], "Jewelry": [(0, 0, 230)]}


ROWS = {f"{kind}{i}": (lambda m, make=make, i=i: make(m, i)) for kind, make in (("Books", books_row), ("Goods", goods_row)) for i in range(4)}
PARTS = {"Disc": disc, **ROWS}


def build(name):
    levels = []
    for level in range(3):
        mesh = Mesh(level)
        (TYPES.get(name) or PARTS[name])(mesh)
        levels.append(mesh.faces)
    return levels


def solids(name):
    mesh = Mesh(0)
    (TYPES.get(name) or PARTS[name])(mesh)
    return mesh.boxes


if __name__ == "__main__":
    made = {name: build(name) for name in TYPES}
    for name, levels in made.items():
        print(f"{name:10} triangles {[sum(map(len, level.values())) // 18 for level in levels]}  collision boxes {len(solids(name))}")
    if len(sys.argv) > 1:
        Path(sys.argv[1]).write_text(json.dumps({"rooms": {k: v[0] for k, v in made.items()}, "lights": LIGHTS, "colours": COLOURS, "guns": GUNS, "spin": SPIN}), encoding="utf-8")
