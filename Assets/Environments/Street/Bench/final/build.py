"""Street bench: two flat iron frames, four seat slats, three back slats that lean with the posts."""
import math
import os
import random
import sys
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../StreetLamp/final'))
from street_kit import Street  # noqa: E402
random.seed(2)
kit = Street(__file__)
FOOT, HIP, TOP = (-21.5, .1), (-20.5, 36), [-28.5, 83.5]      # back post, side view
for _ in range(20):     # the rear corner of the post ends exactly at the drawn size
    lean = math.atan2(HIP[0] - TOP[0], TOP[1] - HIP[1])
    TOP = [-31 + 2.5*math.cos(lean), 84 - 2.5*math.sin(lean)]
fwd = (math.cos(lean), 0, math.sin(lean))


def build(lod):
    m, c = kit.mesh(), .7 if lod == 0 else 0
    for s in (1, -1):
        y = 69*s
        kit.bar(m, (24.5, y, 0), (24.5, y, 62.2), (6, 5), 'iron', up=(1, 0, 0), caps=(0, 0))
        kit.bar(m, (FOOT[0], y, FOOT[1]), (HIP[0], y, HIP[1] + 3), (6, 5), 'iron', up=(1, 0, 0), caps=(0, 0))
        a, b = (HIP[0], y, HIP[1]), (TOP[0], y, TOP[1])
        kit.bar(m, a, b, (5.8, 5), 'iron', up=(1, 0, 0), caps=(0, 1), sides='tfk')
        kit.bar(m, a, b, (5.8, 5), 'boltbar', up=(1, 0, 0), caps=(0, 0), sides='b')
        if lod < 2: kit.bar(m, (-21, y, 38.7), (24, y, 38.7), (5.2, 5), 'iron', caps=(0, 0), sides='bfk')
        kit.bar(m, (-24, y, 63.4), (31, y, 63.4), (7, 2.8), 'ironbar', .5 if lod == 0 else 0, 'wiron', 'iron', caps=(0, 1), sides='tbfk' if lod < 2 else 'tfk')
    if lod < 2: kit.bar(m, (-16, -66, 38.4), (-16, 66, 38.4), (4, 4), 'iron', caps=(0, 0), sides='bfk')
    faces = 'tbfk' if lod < 2 else 'tb'
    for i in range(4):
        x = 24.75 - i*12.1
        kit.bar(m, (x, -90, 43.05), (x, 90, 43.05), (10.6, 3.5), f'plank{i}', c, 'wwood', 'end', caps=(lod < 2,)*2, sides=faces if i else faces + ('f' if lod == 2 else ''), flank=(.5, 0))
    for i in range(3):
        k = 17.3 + i*12.3
        p = (HIP[0] - math.sin(lean)*k + fwd[0]*4.25, HIP[1] + math.cos(lean)*k + fwd[2]*4.25)
        kit.bar(m, (p[0], -90, p[1]), (p[0], 90, p[1]), (10.6, 3.5), f'plank{(i + 1) % 4}', c, 'wwood', 'end', caps=(lod < 2,)*2, sides=faces, up=fwd, flank=(.5, 0))
    return {'Body': (m, (0, 0, 0))}


kit.finish(build)
