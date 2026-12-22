"""One-drawer bedside table. See CONTROL.md."""
import os
import sys
sys.path.append(os.path.dirname(os.path.abspath(__file__)) + '/../../../Shared/HouseKit')
from house_kit import House
kit = House(__file__)
W, D, H = (v/100 for v in kit.spec['size_cm'])
F, B, T, PL, RAIL = -D/2 + .028, D/2, .028, .055, .026
SF, FRONT, GAP = F + .010, .020, .0025


def build(lod):
    body = kit.mesh()
    IN, Z0, ZT = kit.case(body, lod, W, F, B, PL, H, T, RAIL, 'board', low_front='edge')
    drawer = kit.mesh()
    z0, z1, zr, hw = Z0 + GAP, ZT - GAP, .27, IN - .014
    kit.front(drawer, lod, SF, -IN + GAP, IN - GAP, z0, z1, FRONT, 9, False)
    kit.handle(drawer, lod, 0, (z0 + z1)/2, .19, .024, -D/2, SF, False)
    kit.tray(drawer, lod, SF + FRONT, .165, hw, z0 + .03, z0 + .345, .272)
    if lod == 0:
        for s in (1, -1):
            kit.runner(drawer, SF + FRONT, .16, s*hw, s, zr)
            kit.runner(body, SF + FRONT + .02, .17, s*(IN - .0002), -s, zr)
    return {'Body': (body, (0, 0, 0)), 'Drawer': (drawer, (SF, 0, (z0 + z1)/2))}


kit.finish(build)
