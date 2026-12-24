"""Hush, Swept back from locks: long top combed back over the painted fade.
python hush_swept.py <head.npz> <out prefix>"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "scripts"))
import numpy as np
from locks import Head, Cut, WIDE, MID, THIN

head = Head(sys.argv[1])
cut = Cut(head, seed=21, smooth=4, pinch=.02)
J, E, top = cut.jitter, head.E, head.crown
LINE = ([0, 18, 34, 44, 52, 57, 61, 64, 72, 75, 80, 96, 110, 116, 124, 150, 180],
        [177.6, 177.5, 177.7, 177.6, 176.0, 174.6, 172.6, 168.9, 168.7, 170.4, 172.2, 172.5, 171.2, 168.0, 164.6, 163.4, 163.0])   # line() of HushHair.py
RIDGE = 176.1   # where the long top ends and the clipped side begins


def at(phi, z):
    """Skin at the angle HushHair uses, measured from (0, -2.5)."""
    a = phi
    for _ in range(12):
        p = head.side(a, z)
        a += phi - np.degrees(np.arctan2(p[0], -(p[1] + 2.5)))
    return head.side(a, z)


def hairline(phi, rise=.35):
    return at(phi, np.interp(abs(phi), *LINE) + rise)


def half(y, z=RIDGE):
    lo, hi = 0., 12.
    for _ in range(18):
        x = (lo + hi) / 2
        q = np.array([x, y, z]) - E
        lo, hi = (x, hi) if np.linalg.norm(q) < head.skin(q)[0] else (lo, x)
    return lo


Y = np.linspace(-7, 6, 14)
W = [half(y) for y in Y]


def lane(s, y):
    """Scalp under lane s (-1 to 1 across the top) at depth y."""
    x = s * np.interp(y, Y, W)
    q = np.array([x, y, RIDGE + (top - RIDGE) * np.sqrt(max(0., 1 - s * s))]) - E
    return E + q / np.linalg.norm(q) * head.skin(q)[0]


def comb(s, h, width, kind, y0=None, end=0., seg=13, rw=.6, **k):
    """One lock of the top, combed straight back. y0: root further back than the hairline."""
    s = np.clip(s, -1, 1)
    f, t, s = abs(s), s, np.sin(s * np.pi / 2)                     # even spacing round the skull, not in plan
    low = 1 - .80 * f ** 2.4                                      # the sides lie flatter than the middle
    g = np.sign(s or 1)
    last = head.side(g * (180 - 45 * f), 177.4 - 1.5 * f + end * .3)
    stop = head.side(g * (180 - 21 * f), 173.2 + 1.3 * f + end)   # the sides go on round the back before they drop
    if y0 is None:
        p = hairline(np.sign(t) * 53 * f ** .95)
        pts = [p, lane(s, p[1] + 1.9), lane(s, -3.6), lane(s, -.4), lane(s, 2.3), last, stop]
        off = [.12, h * .95 * low + .1 * (1 - f), h * low + .35 * (1 - f), h * .84 * low, h * .68 * low, min(h * .5, .78) * (1 - .4 * f), .12]
    else:
        ys = np.linspace(y0, 2.3, 4)
        pts = [lane(s, y) for y in ys] + [last, stop]
        m = np.interp(ys, [-6, -3.6, .8, 4.6], [1.05, 1.05, .84, .66])
        off = [max(.3, h * m[0] * low - .75), h * m[1] * low, h * m[2] * low, h * m[3] * low, min(h * .5, .84) * (1 - .4 * f), .15]
    return cut.draw(pts, off, width, kind, seg=seg, rw=rw, **k)


# 1 the sides are only the shade painted on the skin: short locks there looked like loose tufts in Unreal
# 2 closed layers of the top
for i, s in enumerate(np.linspace(-1, 1, 21)):
    comb(s, .65 + .10 * (i % 2), 2.5, WIDE, ar=.05, tw=.7, end=0., vf=.93)
for i, s in enumerate(np.linspace(-.96, .96, 25)):
    comb(s, 1.25 + .10 * (i % 2), 2.5, WIDE, ar=.07, tw=.6, vf=.95, end=J(.12))
# 3 body
for i, s in enumerate(np.linspace(-.93, .93, 27)):
    comb(s + J(.010), 1.62 + .13 * (i % 2) + J(.03), 1.6 if i % 2 else 2.3, MID if i % 2 else WIDE, end=J(.15), tw=.65, ar=.15)
# 4 finer locks, some rooted behind the hairline, so the surface has depth
for i, s in enumerate(np.linspace(-.84, .84, 14)):
    comb(s + J(.02), 1.74 + .06 * (i % 3) + J(.03), 1.2 + J(.1), MID, y0=[-5.2, -2.6, -4.0][i % 3] + J(.3), end=.35 + J(.25), seg=11, rw=.35, tw=.4, ar=.15)
for i, s in enumerate(np.linspace(-.78, .72, 11)):
    comb(s + J(.02), 1.76 + .07 * (i % 2), 1.3 + J(.1), MID, end=.3 + J(.25), tw=.4, ar=.15)
cut.save(sys.argv[2])
