"""Smallest complete cut, for a new head. A technical example, not an approved hairstyle.
python example_cut.py <head.npz> <out prefix>"""
import sys
import numpy as np
from locks import Head, Cut, WIDE, MID

head = Head(sys.argv[1])
cut = Cut(head, seed=11, smooth=4)
J, top = cut.jitter, head.crown
# The hairline is measured on each head: angle from the front, height in cm. Never reuse the line of another head.
line = lambda a: float(np.interp(abs(a), [0, 40, 60, 75, 95, 115, 135, 180], top - np.array([4.7, 5.2, 7.2, 10.2, 10.4, 12.4, 16.5, 18.0])))


def back(a, h, width, kind, rise=0.):
    """From the hairline over the head and down to the nape. The further to the side, the lower it runs."""
    s, f = np.sign(a) or 1, abs(a) / 90
    p = head.side(a, line(a) + rise)
    crest = np.array([s * 7.6 * f ** .95, head.E[1], top + .6 - 5.8 * f ** 2])
    behind = head.side(180 - 50 * f if s > 0 else -180 + 50 * f, top - 6 - 3 * f)
    end = head.side(180 - 34 * f if s > 0 else -180 + 34 * f, line(170) + 2.2 + J(.4))
    cut.draw([p, p * [.97, 1, 1] + (crest - p) * .45 + [0, 0, 1 - f], crest, behind, end], [.12, h + .2, h + .1, h, h * .6], width, kind, rw=.6, seg=12)


for a in np.linspace(-88, 88, 25):
    back(a + J(1), .45 + J(.04), 2.8, WIDE)                      # closed layer over the scalp
for i, a in enumerate(np.linspace(-80, 80, 21)):
    back(a + J(2), .85 + .3 * (i % 2), 1.6 if i % 2 else 2.4, MID if i % 2 else WIDE, .2)   # strands on top, two heights
for a in np.linspace(96, 264, 17):                               # short nape
    a = a if a <= 180 else a - 360
    z = line(a)
    s = np.sign(a)
    cut.draw([head.side(a, z + 5.5), head.side(a + 2 * s, z + 3), head.side(a + 3 * s, z + .4 + J(.2))], [.3, .4, .25], 2.8, WIDE, seg=6, rw=.7, ar=.07)
cut.save(sys.argv[2])
