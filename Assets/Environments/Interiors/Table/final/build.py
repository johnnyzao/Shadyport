"""Dining table: four planks on a blackened steel frame. See CONTROL.md."""
import os
import sys
sys.path.append(os.path.dirname(os.path.abspath(__file__)) + '/../../../Shared/HouseKit')
from house_kit import House
kit = House(__file__)
W, D, H = (v/100 for v in kit.spec['size_cm'])
TOP, BAR, LEG, IX, IY = .032, .030, .060, D/2 - .033, W/2 - .033


def build(lod):
    m = kit.mesh()
    c, z = (.003 if lod == 0 else 0), H - TOP
    lo, hi = (-D/2, -W/2, z), (D/2, W/2, H)
    faces = {'+z': 'board', '-x': ('rail', dict(flip=(-1, 1), at=1.)), '+x': 'edge', '-y': 'edge', '+y': 'edge'}
    if lod < 2: faces['-z'] = 'board'
    kit.panel(m, lo, hi, c, faces, 'worn')
    del m.faces[0]                                      # the planks take the place of the flat top
    kit.turned(m, lambda t: kit.slats(t, lod, -H, -D/2 + c, D/2 - c, -W/2 + c, W/2 - c, 4, True, windows=2, groove=.0045, deep=.0015),
               lambda q: (q.y, q.z, -q.x), lambda q: (q.y, q.z, -q.x))
    bars = lambda a, s: {k: 'plinth' for k in (('-' + a, '+' + a, '-z') if lod < 2 else (('+' if s > 0 else '-') + a,))}
    for s in (1, -1):
        for y in (IY, -IY): kit.leg(m, lod, s*IX, y, z, LEG)
        a, b = IX - .012, IX + .012
        kit.panel(m, (min(s*a, s*b), -IY + LEG/2, z - BAR), (max(s*a, s*b), IY - LEG/2, z), 0, bars('x', s))
        a, b = IY - .012, IY + .012
        kit.panel(m, (-IX + LEG/2, min(s*a, s*b), z - BAR), (IX - LEG/2, max(s*a, s*b), z), 0, bars('y', s))
    return {'Body': (m, (0, 0, 0))}


kit.finish(build)
