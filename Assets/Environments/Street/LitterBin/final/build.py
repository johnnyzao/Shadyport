"""Street litter bin: four posts, slatted panels in the sheet, open mouth with a real liner, folded roof."""
import os
import random
import sys
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../StreetLamp/final'))
from street_kit import Street  # noqa: E402
random.seed(3)
kit = Street(__file__)


def build(lod):
    m, c = kit.mesh(), .5 if lod == 0 else 0
    for x in (21, -21):
        for y in (21, -21):
            kit.bar(m, (x, y, 0), (x, y, 94.5), (4, 4), 'iron', c, 'wiron', up=(1, 0, 0), caps=(0, 0), sides='tbfk' if lod < 2 else ('t' if x > 0 else 'b') + ('f' if y > 0 else 'k'))
    p = 21.6
    for a, b in (((p, -p), (p, p)), ((p, p), (-p, p)), ((-p, p), (-p, -p)), ((-p, -p), (p, -p))):
        kit.quad(m, (*a, 73), (*b, 73), (*b, 7), (*a, 7), 'slats', 621)
    if lod == 0: kit.ring(m, 22.4, 22.4, 3, 3, 5, 8.6, 'iron', 'iron')
    if lod < 2: kit.ring(m, 23.6, 23.6, 5, 5, 72, 76.5, 'iron', 'ironbar', inner='dark', under='iron' if lod == 0 else None, edge='wiron', chamfer=c, deep=44 if lod == 0 else 60)
    else:
        for a, b in (((1, -1), (1, 1)), ((1, 1), (-1, 1)), ((-1, 1), (-1, -1)), ((-1, -1), (1, -1))):
            kit.quad(m, *[(23.6*q[0], 23.6*q[1], z) for q, z in ((a, 76.5), (b, 76.5), (b, 72), (a, 72))], 'iron')
    q, z = (18.6, 44) if lod == 0 else (18.6, 60) if lod == 1 else (23.6, 76.5)
    kit.quad(m, (-q, -q, z), (-q, q, z), (q, q, z), (q, -q, z), 'dark')
    if lod == 0: kit.quad(m, (22, -22, 5), (22, 22, 5), (-22, 22, 5), (-22, -22, 5), 'dark')
    kit.bar(m, (-24, 0, 97), (24, 0, 97), (48, 6), 'iron', 0, caps=(1, 1), sides='tbfk') if lod else roof(m)
    return {'Body': (m, (0, 0, 0))}


def roof(m):
    """Folded lid: flat top, worn soft edge on the four sides, underside."""
    h, c, t = 24, .8, 100
    kit.quad(m, (h, -h, 94), (h, h, 94), (-h, h, 94), (-h, -h, 94), 'iron')
    kit.quad(m, (c - h, c - h, t), (c - h, h - c, t), (h - c, h - c, t), (h - c, c - h, t), 'iron')
    s, up = [(h, -h), (h, h), (-h, h), (-h, -h)], (0, 0, 1)
    k = (h - c)/h
    for i, n in enumerate(((1, 0, 0), (0, 1, 0), (-1, 0, 0), (0, -1, 0))):
        a, b = s[i], s[(i + 1) % 4]
        kit.quad(m, (*a, t - c), (*b, t - c), (*b, 94), (*a, 94), 'iron')
        f = kit.patch('wiron', 48, 1.2, 562, (i/3, .5))
        kit.add(m, ((*a, t - c), (*b, t - c), (b[0]*k, b[1]*k, t), (a[0]*k, a[1]*k, t)), [f(0, 1.2), f(48, 1.2), f(47, 0), f(1, 0)], (n, n, up, up))


kit.finish(build)
