"""Hush: the other nine cuts from locks. python hush_cuts.py <Cut> <head.npz> <out prefix>. hush_swept.py is approved and stays apart."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "scripts"))
import numpy as np
from locks import Head, Cut, WIDE, MID, THIN, unit, ease

NAME = sys.argv[1]
head = Head(sys.argv[2])
cut = Cut(head, seed=21, smooth=4, pinch=.02)
J, E, top, rng = cut.jitter, head.E, head.crown, cut.rng
LINE = ([0, 18, 34, 44, 52, 57, 61, 64, 72, 75, 80, 96, 110, 116, 124, 150, 180],
        [177.6, 177.5, 177.7, 177.6, 176.0, 174.6, 172.6, 168.9, 168.7, 170.4, 172.2, 172.5, 171.2, 168.0, 164.6, 163.4, 163.0])   # line() of HushHair.py
S, T = head.side, head.top
I = lambda a, x, y: float(np.interp(a, x, y))


def at(phi, z):
    """Skin at the angle HushHair uses, measured from (0, -2.5)."""
    a = phi
    for _ in range(8):
        p = S(a, z)
        a += phi - np.degrees(np.arctan2(p[0], -(p[1] + 2.5)))
    return S(a, z)


def hairline(phi, rise=.35):
    return at(phi, max(I(abs(phi), *LINE), 172.4) + rise)


def temple(phi):
    return hairline(phi, .30 + 2.2 * float(ease((abs(phi) - 56) / 36)) + J(.05 + .08 * float(ease((abs(phi) - 46) / 14))))


def ray(a, z, u0=0., u1=1., crown=(.4, 3.0), n=6, swirl=0., bend=0.):
    """Skin points from the crown to the angle a at height z. swirl turns the start, like a whorl."""
    c, e = unit(T(*crown) - E), unit(S(a, z) - E)
    w = np.arccos(np.clip(c @ e, -1, 1))
    out = []
    for u in np.linspace(u0, u1, n):
        d = unit((np.sin((1 - u) * w) * c + np.sin(u * w) * e) / np.sin(w))
        side = unit(np.cross(c, e))
        d = unit(d + side * (swirl * np.sin(np.pi * u) * (1 - u) + bend * (u - u0)))
        out.append(E + d * head.skin(d)[0])
    return out


def ring(n, a0=-180, a1=180):
    return np.linspace(a0, a1, n, endpoint=a1 - a0 < 360)


def wrap(a):
    return (a + 180) % 360 - 180


def arc(p, q, u0=0., u1=1., n=6, bend=0.):
    """Skin points along the shortest way from p to q. bend bows the way to one side."""
    a, b = unit(np.asarray(p) - E), unit(np.asarray(q) - E)
    w = np.arccos(np.clip(a @ b, -1, 1))
    side, out = unit(np.cross(a, b)), []
    for u in np.linspace(u0, u1, n):
        d = unit((np.sin((1 - u) * w) * a + np.sin(u * w) * b) / np.sin(w) + side * bend * np.sin(np.pi * u))
        out.append(E + d * head.skin(d)[0])
    return out


def whorl(h, crown=(.4, 3.0), r=2.6, n=5, w=2.4):
    """Closes the point where all locks meet: wide ones laid across it."""
    c = T(*crown)
    for i in range(n):
        a = np.radians(200 + 180 / n * i)
        d = np.array([np.cos(a), np.sin(a)]) * r
        cut.draw([T(c[0] - d[0], c[1] - d[1]), c, T(c[0] + d[0], c[1] + d[1])], [h - .35, h + .06 * i, h - .30], w, WIDE, seg=6, rw=.6, ar=.05, tw=.6, always=1)


def ball(c, ax, a0, turn, l0, l1, R, w, kind, seg=14, ar=.1, tw=.7, m=3):
    s1 = unit(np.cross(ax, [1., 0, 0]))
    s2 = np.cross(ax, s1)
    v = np.linspace(0, 1, 40)
    a, la = a0 + turn * v, l0 + (l1 - l0) * v
    P = c + R * (np.cos(la)[:, None] * (np.cos(a)[:, None] * s1 + np.sin(a)[:, None] * s2) * 1.08 + np.sin(la)[:, None] * ax * .88)
    cut.locks.append(dict(P=P, w=w, c=int(rng.choice(kind)), roll=0., seg=seg, flip=rng.random() < .5, rw=.7, m=m, tw=tw, centre=c, ar=ar))


# ------------------------------------------------------------------ forward and round cuts, all falling from the crown
if NAME == 'Crop':
    edge = lambda a: I(abs(a), [0, 30, 46, 56, 70, 110, 180], [176.4, 176.4, 176.4, 175.9, 175.9, 175.9, 175.3])
    f = lambda a: .58 + .42 * max(0, np.cos(np.radians(a)))
    for r, (n, h, w, v) in enumerate(((46, .40, 2.9, .62), (44, .80, 2.8, .72))):
        for i, a in enumerate(list(ring(n)) + [x + 3 for x in np.linspace(-56, 50, 15)]):
            cut.draw(ray(a, edge(a) + .45 - .3 * r + J(.06) + .75 * float(ease((abs(a) - 46) / 14)), -.10 - .03 * (i % 3), swirl=.3), [.3, h + .08 * (i % 2), h * f(a) + .1, h * f(a), h * f(a), .16 + .2 * (abs(a) < 48)], w, WIDE, seg=8, m=2 + r, rw=.5, ar=.04 * r, tw=1.05, vf=v)
    for r, (u0, n, L) in enumerate(((-.12, 15, .66), (.24, 22, .50), (.44, 27, .56))):
        for i, a in enumerate(ring(n)):
            a = wrap(a + r * 7 + J(2))
            h = (1.12 + .13 * (i % 2) + J(.03)) * f(a)
            cut.draw(ray(a, edge(a) + J(.15), u0, min(1., u0 + L), swirl=.3, bend=J(.10), n=5), [max(.35, h - .45), h, h, h * .85, h * .5 if abs(a) < 50 else .18], 2.0 + J(.12), WIDE + MID, seg=7, rw=.6, tw=.62 if abs(a) < 50 else .4, ar=.09)
    for r, (dz, h) in enumerate(((.35, .42), (-.15, .30), (-.65, .17))):
        for a in np.linspace(52, 308, 50) + 2.6 * r:
            a = wrap(a + J(.8))
            cut.draw(ray(a, edge(a) + dz + J(.16), .52 + .06 * r, 1., swirl=.3, bend=J(.12), n=4), [.30, h + .10, h, .05], 1.45 + J(.1), MID, seg=5, m=2, rw=.6, tw=.22, ar=0, always=1)

if NAME == 'Mop':
    edge = lambda a: I(abs(a), [0, 30, 55, 80, 100, 115, 135, 180], [173.0, 172.9, 172.6, 172.9, 172.7, 170.2, 166.2, 164.6])
    out = lambda a: I(abs(a), [0, 60, 100, 130, 180], [1.0, .9, .9, .55, .45])
    front = [a + 3 for a in np.linspace(-62, 56, 16)]      # the way to the forehead is longer, so it needs more locks
    for r, (n, h, w, dz, v) in enumerate(((42, .65, 3.4, .35, .72), (42, 1.15, 3.2, .12, .86))):
        for i, a in enumerate(list(ring(n)) + front):
            h_ = h + .10 * (i % 2)
            cut.draw(ray(a, edge(a) + dz, -.08 - .02 * (i % 3), swirl=.35), [.35, h_, h_, h_, h_, out(a) * (.75 + .2 * r)], w, WIDE, seg=9, m=2 + r, rw=.4, ar=.045 * r, tw=1.0, vf=v)
    for i, a in enumerate(list(ring(44)) + front[::2]):
        h_ = 1.55 + .12 * (i % 2) + J(.03)
        cut.draw(ray(a + J(.8), edge(a) + J(.10), -.05 - .035 * (i % 4), swirl=.35), [1.15 + .1 * (i % 4), h_, h_, h_ * .98, h_ * .92, out(a) + .15], 2.7 if i % 2 else 2.0, WIDE, seg=11, rw=.4, tw=.88 if abs(a) < 95 else .65, ar=.08, vf=.95)
    for i, a in enumerate(ring(19)):
        h_ = 1.72 + .07 * (i % 3)
        cut.draw(ray(a + J(3), edge(a) + .2 + J(.2), .10 + .06 * (i % 3), swirl=.35), [1.3, h_, h_, h_, h_ * .95, out(a) + .25], 1.4, MID, seg=11, rw=.4, tw=.6, ar=.10)

if NAME == 'Buzz':
    # Clipped to a millimetre: the painted shade is the whole cut. Any lock on top read as scales or as a fringe.
    # The game needs a mesh with this name, so a few triangles stay out of sight inside the head.
    for a in ring(8):
        cut.draw(ray(a, 178, .2, .5, n=3), [-1.2, -1.2, -1.2], 1., MID, seg=1, m=2, rw=1., ar=0)

# ------------------------------------------------------------------ long hair combed back
if NAME == 'Classic':
    def comb(phi, h, w, kind, end=0., seg=13, u0=0, **k):
        g, f = np.sign(phi) or 1, abs(phi) / 92
        p = temple(phi)
        q = np.sin(f * np.pi / 2)
        low = 1 - .62 * f ** 2
        m = float(ease((f - .28) / .55))
        c1 = S(g * (6 + 92 * f), 183 - 1.2 * f - 6.6 * f ** 2.2) * m + T(g * 9.6 * q * .92, -4.2) * (1 - m)
        c2 = S(g * (180 - 66 * f), 181.0 - 5.2 * f ** 1.5)
        c3 = S(g * (180 - 65 * f), 175.4 - 2.4 * f)
        c4 = S(g * (180 - 56 * f), 168.6 - .4 * f)
        c5 = S(g * (180 - 47 * f), 163.2 + .4 * f + end)
        cut.draw([p, p * .62 + c1 * .38, c1, c2, c3, c4, c5], [.12, h * .95 * low + .1 * (1 - f), h * low + .3 * (1 - f), h * .88 * low, h * .72, h * .60, .35], w, kind, seg=seg, rw=.7 - .42 * float(ease((abs(phi) - 44) / 18)), v0=.0, quick=.16, soon=.065, **k)
    for i, a in enumerate(np.linspace(-92, 92, 27)):
        comb(a, .60 + .10 * (i % 2), 2.9, WIDE, ar=.05, tw=.85, vf=.96)
    for i, a in enumerate(np.linspace(-89, 89, 28)):
        comb(a, 1.18 + .10 * (i % 2), 2.7, WIDE, ar=.07, tw=.75, end=J(.15))
    for i, a in enumerate(np.linspace(-86, 86, 28)):
        comb(a + J(.8), 1.60 + .13 * (i % 2) + J(.03), 1.6 if i % 2 else 2.4, MID if i % 2 else WIDE, end=J(.25), tw=.6, ar=.14)
    for i, a in enumerate(np.linspace(-76, 76, 17)):
        comb(a + J(1.5), 1.80 + .08 * (i % 2), 1.25, MID, end=.2 + J(.35), tw=.45, ar=.14)

if NAME == 'Middle':
    def back(s, phi, h, w, kind, end=0., seg=13, **k):
        """From the hairline sideways out of the part, over the ear and down behind it. phi 1.5 to 92."""
        f = phi / 92
        p, low = temple(s * phi), 1 - .5 * f ** 2
        m = float(ease((f - .28) / .55))
        c1 = S(s * (6 + 92 * f), 183 - 1.2 * f - 6.6 * f ** 2.2) * m + T(s * (1.7 + 7.4 * np.sin(f * np.pi / 2)), -6.9 + 2.9 * f) * (1 - m)
        c2, c3, c4, c5 = S(s * (112 - 2 * f), 179.2 - 4.4 * f ** 1.4), S(s * (128 - 11 * f), 174.0 - 1.8 * f), S(s * (140 - 15 * f), 168.2 - .4 * f), S(s * (147 - 13 * f), 161.8 + .8 * f + end)
        cut.draw([p, p * .6 + c1 * .4, c1, c2, c3, c4, c5], [.12, h * .8 * low, h * low, h * .9 * low, h * .85, h * .8, .5], w, kind, seg=seg, rw=.7 - .42 * float(ease((abs(phi) - 44) / 18)), v0=.0, quick=.16, soon=.065, **k)
    def part(s, t, h, w, kind, end=0., seg=13, **k):
        """From the part itself. t 0 at the forehead, 1 at the crown."""
        y = -9.7 + 12.5 * t
        a = 112 + 62 * t
        pts = arc(T(s * .03, y), S(s * a, 179.0 - .6 * t), n=4) + [S(s * (128 + 48 * t), 173.8), S(s * (140 + 37 * t), 168.0), S(s * (147 + 31 * t), 161.4 + end)]
        cut.draw(pts, [.10, h * .9, h, h, h * .88, h * .82, .55], w, kind, seg=seg, rw=.6, v0=.035, **k)
    for s in (1, -1):
        d = .05 if s > 0 else 0.
        for h, n, m, w, kd, o in ((.55, 15, 14, 2.9, WIDE, dict(ar=0, m=2, seg=11, tw=.92, vf=.9)), (1.0, 14, 15, 2.7, WIDE, dict(ar=.06, seg=11, tw=.8, vf=.96)), (1.32, 11, 14, 1.8, WIDE + MID, dict(ar=.09, seg=11, tw=.6))):
            for i, f in enumerate(np.linspace(1.5, 90, n)):
                back(s, f, h * .92 + .10 * (i % 2) + d, w, kd, end=J(.15), **o)
            for i, t in enumerate(np.linspace(0, 1, m)):
                part(s, t, h + .10 * (i % 2) + d, w, kd, end=J(.15), **o)
    for i, a in enumerate(np.linspace(168, 192, 4)):
        cut.draw(ray(wrap(a), 161.3 + J(.2), .02, crown=(0, 2.7)), [.4, 1.2, 1.25, 1.2, 1.1, .55], 2.4, WIDE, seg=11, rw=.4, ar=.06, tw=.8, always=1)

# ------------------------------------------------------------------ long top over shaved sides
RIDGE = {'Undercut': 177.0, 'Knot': 177.2, 'Parted': 176.1}.get(NAME, 177.)


def half(y, z):
    lo, hi = 0., 12.
    for _ in range(16):
        x = (lo + hi) / 2
        q = np.array([x, y, z]) - E
        lo, hi = (x, hi) if np.linalg.norm(q) < head.skin(q)[0] else (lo, x)
    return lo


Y = np.linspace(-8, 6, 15)
Wd = [half(y, RIDGE) for y in Y]


def lane(t, y):
    """Scalp across the top: t from -1 to 1 between the two ridges, evenly round the skull."""
    t = np.clip(t, -1, 1)
    s = np.sin(t * np.pi / 2)
    q = np.array([s * np.interp(y, Y, Wd), y, RIDGE + (top - RIDGE) * np.sqrt(max(0., 1 - s * s))]) - E
    return E + q / np.linalg.norm(q) * head.skin(q)[0]


if NAME == 'Undercut':
    def comb(t, h, w, kind, y0=None, drift=.16, end=0., seg=12, **k):
        """Back and across to his right, ending in separate points above the shaved back."""
        f = abs(t)
        lo = 1 - .80 * f ** 2.2
        g = lambda u: np.clip(t - drift * u, -1, 1)
        b = g(1.)
        q = np.sign(b or 1)
        last, stop = S(q * (180 - 45 * abs(b)), 178.4 - 1.2 * abs(b) + end * .3), S(q * (180 - 23 * abs(b)), 174.6 + 1.2 * abs(b) + end)
        if y0 is None:
            p = hairline(np.sign(t) * 50 * f ** .95)
            pts = [p, lane(g(.12), p[1] + 1.8), lane(g(.35), -4.2), lane(g(.6), -1.), lane(g(.85), 2.3), last, stop]
            off = [.12, h * lo, h * 1.05 * lo + .3 * (1 - f), h * .9 * lo, h * .74 * lo, min(h * .5, .9) * (1 - .4 * f), .15]
        else:
            ys = np.linspace(y0, 2.3, 4)
            pts = [lane(g((y + 8) / 12), y) for y in ys] + [last, stop]
            off = [max(.3, h * lo - .8), h * lo, h * .92 * lo, h * .76 * lo, min(h * .5, .95) * (1 - .4 * f), .18]
        cut.draw(pts, off, w, kind, seg=seg, rw=.55, **k)
    for i, t in enumerate(np.linspace(-1, 1, 20)):
        comb(t, .65 + .1 * (i % 2), 2.7, WIDE, drift=.08, ar=.05, tw=.85, vf=.95)
    for i, t in enumerate(np.linspace(-.96, 1, 21)):
        comb(t, 1.35 + .1 * (i % 2), 2.7, WIDE, drift=.12, ar=.07, tw=.75, end=J(.12))
    for i, t in enumerate(np.linspace(-.88, .98, 19)):
        comb(t + J(.012), 1.82 + .14 * (i % 2) + J(.03), 2.6 if i % 2 else 1.8, WIDE if i % 2 else MID, end=J(.2), ar=.13, tw=.5)
    for i, t in enumerate(np.linspace(-.7, .85, 13)):
        comb(t + J(.03), 2.0 + .08 * (i % 2), 1.7 + J(.12), MID, y0=[-6, -3.4, -4.8][i % 3], end=.3 + J(.4), ar=.17, tw=.35, seg=10)

if NAME == 'Knot':
    tie = T(0, 5.2)
    ax = unit(unit(tie - E) + [0, .25, 0])
    def pull(a, h, w, kind, inset=0., seg=10, **k):
        p = hairline(a * .98, .3) if abs(a) < 51 else S(a, RIDGE - .0 + I(abs(a), [51, 62, 180], [-.6, 0, .2]))
        d = unit((p - tie) - ax * ((p - tie) @ ax))
        e = tie + d * .55
        m1, m2 = p + (e - p) * (.35 + inset), p + (e - p) * .72
        cut.draw([p + (e - p) * inset, m1, m2, e], [.12 + inset, h * (1.25 if abs(a) < 60 else 1), h, h + .1], w, kind, seg=seg, rw=.6 - .2 * float(abs(a) > 46), v0=.004, quick=.14, soon=.075, **k)
    for i, a in enumerate(ring(42)):
        pull(a, .30 + .10 * (i % 2), 2.7, WIDE, ar=.045, tw=.40)
    for i, a in enumerate(ring(48)):
        if abs(a) > 118 and i % 2:
            continue
        pull(wrap(a + 3 + J(.6)), .50 + .08 * (i % 2), 1.9 + J(.1), WIDE, seg=12, ar=.05, tw=.40)
    for r, dz in enumerate((-.35, -.85)):
        for a in np.linspace(54, 306, 54) + 2.4 * r:
            a = wrap(a + J(.7))
            p = S(a, RIDGE + dz + J(.22))
            d = unit((p - tie) - ax * ((p - tie) @ ax))
            e = tie + d * .8
            cut.draw([p, p + (e - p) * .3, p + (e - p) * .62], [.03, .22, .46 + .04 * r], 1.25 + J(.1), MID, seg=5, m=2, rw=.35, ar=0, tw=.6, always=1)
    for i, a in enumerate(np.linspace(-84, 84, 15)):
        pull(a + J(2), .68, 1.3, MID, seg=12, ar=.06, tw=.45)
    C = tie + ax * 1.35
    for i in range(6):
        ball(C, ax, i * 1.1, 6.4, -1.0 + .36 * i, -1.0 + .36 * i, 1.45, 1.6, WIDE, 12, .14, 1.)
    for i in range(5):
        ball(C, ax, i * 1.26, 1.5, .75, 1.6, 1.50, 1.5, WIDE, 8, .13, .5)
    for i in range(3):
        ball(C, ax, i * 2.09, 7.6, -.95, 1.1, 1.64, 1.2, MID, 20, .12, .5)
    for i in range(3):
        ball(C, ax, i * 2.1, 3.2, -1.2, -1.15, 1.05, .9, MID, 9, .08, .8)

if NAME == 'Mohawk':
    # stations along the middle of the head, from the forehead to the nape
    line = [hairline(0, .1)] + [T(0, y) for y in np.linspace(-9.6, 4.4, 15)] + [S(180, z) for z in np.linspace(179.2, 166.2, 12)]
    line = np.array(line)
    run = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]
    total = run[-1]
    def spot(d, x):
        d = min(d, total + 3)
        q = np.array([np.interp(d, run, line[:, i]) for i in range(3)])
        if d > total:
            q = q + (line[-1] - line[-2]) / np.linalg.norm(line[-1] - line[-2]) * (d - total)
        q = q + [x, 0, 0] - E
        return E + unit(q) * head.skin(q)[0]
    wide = lambda d: I(d / total, [0, .15, .45, .8, 1.], [1.05, 1.75, 2.3, 2.0, 1.1])
    tall = lambda d: I(d / total, [0, .12, .35, .6, .8, 1.], [1.5, 2.9, 3.5, 2.9, 1.9, .8])
    def spike(d, x, H, w, kind, roll=0., lean=3.0, top=.58, **k):
        X = x * wide(d)
        q = [spot(d, X), spot(d + lean * .22, X * .90), spot(d + lean * .60, X * .80), spot(d + lean * 1.15, X * top)]
        l = cut.draw(q, [.05, H * .50, H * .88, H * 1.02], w, kind, seg=6, rw=.8, free=.1, **k)
        l['roll'] = J(.05)
        if roll:
            l['centre'] = spot(d, 0) - [roll * 14, 0, 0]
    for i, d in enumerate(np.arange(0, total - .4, 1.0)):
        H = tall(d)
        for s in (1, -1):                                        # the two walls, facing sideways
            spike(d + .2 * (s > 0), s * 1.0, H * .62, 2.6, WIDE, roll=s * .62, ar=.08, tw=.6, top=.30)
            spike(d + .5, s * .80, H * .82 + J(.10), 2.2, WIDE, roll=s * .55, ar=.10, tw=.45, top=.22)
            spike(d + .1, s * .62, H * .74, 3.0, WIDE, roll=s * .6, m=2, ar=0, tw=.9, vf=.85, top=.28)
        near = 1 - ease(d / total / .40)                        # wide at the forehead, then between the walls
        for j, x in enumerate(np.linspace(-1, 1, 5 if near > .3 else 3) * (.50 + .08 * near)):        # the middle, facing forward and up, closes the inside of the walls
            spike(d + .45 * (j % 2), x + J(.04), H * (1.05 - .70 * x * x) + J(.10), 2.1 - .5 * abs(x), WIDE, m=2, ar=0, tw=.55, top=.42, lean=3. + 2.6 * d / total)

if NAME == 'Parted':
    PX = 4.3   # the part, on his left
    def over(t, h, w, kind, end=0., seg=12, **k):
        """From the part across the top to his right side. t 0 at the forehead, 1 at the crown, on to the back."""
        r = T(PX - .02 - 1.6 * max(0, t - .7), min(-8.7 + 12.1 * t, 3.4))
        a = -(74 + 82 * t)
        cut.draw(arc(r, S(a, 175.7 + end + 1.5 * max(0, 1 - t / .3)), bend=-.05 * (1 - t)), [.12, h * .9, h * 1.05, h, h * .75, .16], w, kind, seg=seg, rw=.6, v0=.04, **k)
    def front(phi, h, w, kind, **k):
        """The front hairline, lying under the first locks from the part."""
        p, u = hairline(phi), (40 - phi) / 92
        cut.draw(arc(p, S(-(82 + 14 * u), 176.6 - .7 * u), bend=-.10 * (1 - u)), [.12, h * (1 - .5 * u), h * (1.15 - .7 * u), h * (1. - .6 * u), h * (.7 - .3 * u), .12], w, kind, seg=11, rw=.6, **k)
    for h, n, m, w, o in ((.50, 17, 19, 2.9, dict(ar=.05, tw=.9, vf=.92)), (1.0, 17, 19, 2.7, dict(ar=.06, tw=.85, vf=.96))):
        for i, a in enumerate(np.linspace(39, -45, n)):
            front(a, h * .85 + .1 * (i % 2), w, WIDE, **o)
        for i, t in enumerate(np.linspace(0, 1.25, m)):
            over(t, h + .1 * (i % 2), w, WIDE, end=J(.08), **o)
    for i, a in enumerate(np.linspace(37, -42, 15)):
        front(a + J(.6), 1.22 + .10 * (i % 2), 2.0, WIDE + MID, ar=.09, tw=.6)
    for i, t in enumerate(np.linspace(.02, 1.22, 22)):
        over(t + J(.008), 1.42 + .13 * (i % 2), 1.7 if i % 2 else 2.4, MID if i % 2 else WIDE, end=J(.15), ar=.10, tw=.6)
    for h, w, v in ((.16, 2.7, .85), (.30, 2.4, .95)):           # his left of the part: short, combed down and back
        for i, t in enumerate(np.linspace(0, 1, 22)):
            r = T(PX + .02 - 1.6 * max(0, t - .8), -8.6 + 12 * t)
            cut.draw(arc(r, S(54 + 98 * t, 176.4 + J(.12)), n=4, bend=.05), [.10, h + .07 * (i % 2), h * .9, .06], w, WIDE, seg=7, rw=.7, v0=.05, ar=.025, tw=.9, vf=v)
    for r, h in enumerate((.5, .95, 1.25)):                      # the back closes the ring between the two sides
        for i, a in enumerate(np.linspace(140, 192, 9)):
            cut.draw(arc(T(PX - .8, 3.3), S(wrap(a + 2 * r), 175.6 + J(.08)), .02), [.35, h * .8 + .1 * (i % 2), h, h, h * .75, .14], [2.8, 2.6, 2.0][r], WIDE, seg=9, rw=.45, ar=.06, tw=.8)
    for i in range(4):
        cut.draw([T(PX - .2, 1.6 + .5 * i), T(PX - 1.9, 3.2 + .3 * i), S(-168 + 12 * i, 180.0)], [.35, 1.05 + .06 * i, 1.2], 2.4, WIDE, seg=6, rw=.5, ar=.05, tw=.5, always=1)

if NAME == 'Parted':
    for r, (h, dz) in enumerate(((.36, .15), (.44, -.25), (.50, .45))):      # his left: narrow pointed locks from the part to the clipped hair
        for t in np.linspace(0, 1, 26) + .012 * r:
            q = T(PX + .02 - 1.6 * max(0, t - .8), -8.6 + 12 * t)
            cut.draw(arc(q, S(54 + 98 * t + J(.8), 175.7 + dz + J(.18)), n=4, bend=.05 + J(.02)), [.10, h * .9, h, .05], 1.5 + J(.1), MID, seg=6, m=2, rw=.8, v0=.05, tw=.22, ar=0, always=1)
    for r, dz in enumerate((-.15, -.5)):                                    # his right and the back: the long locks end in points at uneven heights
        for t in np.linspace(.10, 1.25, 30) + .018 * r:
            over(t, .80 - .1 * r, 1.5 + J(.1), MID, end=dz + J(.16), m=2, ar=0, tw=.2)

cut.save(sys.argv[3])
