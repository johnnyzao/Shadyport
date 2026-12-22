"""Two-door wardrobe. Case, two slatted doors on side hinges, plywood inside. See CONTROL.md."""
import os
import sys
sys.path.append(os.path.dirname(os.path.abspath(__file__)) + '/../../../Shared/HouseKit')
from house_kit import House
kit = House(__file__)
W, D, H = (v/100 for v in kit.spec['size_cm'])
F, B, T, PL, RAIL = -D/2 + .036, D/2, .032, .08, .030
SF, DOOR, GAP, N, LONG, WIDE = F + .012, .022, .0035, 8, .27, .042
SHELVES, HINGES = (1.78,), (.40, 1.05, 1.80)


def build(lod):
    body = kit.mesh()
    IN, Z0, ZT = kit.case(body, lod, W, F, B, PL, H, T, RAIL, 'ply', reveal=.012 + DOOR + .001)
    fit, x = kit.mesh(), SF + DOOR + .002
    for z in SHELVES:
        faces = {'+z': ('ply', dict(ppm=880, turn=True)), '-x': 'plyedge'}
        if lod < 2: faces['-z'] = ('ply', dict(ppm=880, turn=True))
        kit.panel(fit, (x + .035, -IN + .0005, z - .018), (B - .0125, IN - .0005, z), 0, faces)
    if lod < 2: kit.tube(fit, -IN + .0005, IN - .0005, .02, 1.66, .0125, 8 if lod == 0 else 4)
    if lod == 0:
        for s in (1, -1):
            a, b = sorted((s*(IN - .0005), s*(IN - .008)))
            kit.panel(fit, (-.012, a, 1.628), (.052, b, 1.692), 0, {k: 'metal' for k in ('-x', '+x', '-z', '+z', '-y' if s > 0 else '+y')})
    if lod == 0:
        for z in HINGES:
            for s in (1, -1):
                a, b = sorted((s*(IN - .0005), s*(IN - .009)))
                kit.panel(fit, (x, a, z - .03), (x + .028, b, z + .03), 0, {'-x': 'metal', '+x': 'metal', '-y' if s > 0 else '+y': 'metal', '+z': 'metal'})
    out = {'Body': (body, (0, 0, 0)), 'Fittings': (fit, (0, 0, 0))}
    y, z0, z1 = IN - GAP, Z0 + GAP, ZT - GAP
    for s, name in ((1, 'DoorLeft'), (-1, 'DoorRight')):
        door = kit.mesh()
        a, b = sorted((s*y, s*.0015))
        kit.front(door, lod, SF, a, b, z0, z1, DOOR, N, True, seed=0 if s > 0 else 1)
        kit.handle(door, lod, s*.055, 1.05, LONG, WIDE, -D/2, SF, True)
        out[name] = (door, (SF, s*y, (z0 + z1)/2))
    return out


kit.finish(build)
