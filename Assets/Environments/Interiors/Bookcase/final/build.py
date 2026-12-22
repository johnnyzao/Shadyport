"""Open bookcase with four fixed shelves. See CONTROL.md."""
import os
import sys
sys.path.append(os.path.dirname(os.path.abspath(__file__)) + '/../../../Shared/HouseKit')
from house_kit import House
kit = House(__file__)
W, D, H = (v/100 for v in kit.spec['size_cm'])
F, B, T, PL, RAIL, BACK = -D/2, D/2, .032, .070, .030, D/2 - .014
SHELVES = (.445, .790, 1.135, 1.480)       # top of each shelf


def build(lod):
    m = kit.mesh()
    IN, Z0, ZT = kit.case(m, lod, W, F, B, PL, H, T, RAIL, 'board', inner_back=False, back_edges=lod == 0)
    c = .003 if lod == 0 else 0
    for z in SHELVES:
        faces = {'-x': ('edge', dict(flip=(-1, 1))), '+z': 'board'}
        if lod < 2: faces['-z'] = 'board'
        kit.panel(m, (F + .008, -IN - c, z - .028), (BACK, IN + c, z), c, faces, 'worn')
    floors = (Z0, *SHELVES)
    tops = (*(z - .028 for z in SHELVES), ZT)
    if lod == 2: floors, tops = (Z0,), (ZT,)
    for i, (a, b) in enumerate(zip(floors, tops)): kit.slats(m, 2, BACK, -IN, IN, a, b, 12, False, seed=i)     # painted slats, one quad each
    return {'Case': (m, (0, 0, 0))}


kit.finish(build)
