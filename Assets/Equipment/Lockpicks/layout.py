"""Shared measurements of the lockpicks, in centimetres, and the places of the texture atlas."""
# The tool axis is Z, from the lock towards the hand. The blades are flat in YZ. The fingers hold z 6 to 9.
Z0, Z1, HALF, THICK, CORNER, BEVEL = 4.2, 11.2, .75, .325, .42, .09
PANEL = (5.75, 9.65, .42, .10, .035)   # z from, z to, half width, corner, depth
RIVETS, RIVET_R, RIVET_H = (5.0, 10.4), .24, .09
BLADE = .075                            # half thickness
SIZE, PPC = 1024, 120                   # pixels, and pixels per centimetre
# name: left and top in pixels, z and y that fall there (u grows with z, v up with y)
AREAS = dict(front=(16, 16, 4.1, .85), back=(16, 236, 4.1, .85), pick=(16, 456, -3.1, .45), hook=(16, 580, -3.1, .4))
STRIP = (16, 800, 992, 78)              # side of the handle: left, top, width, height
EDGE = (16, 890, 992, 24)               # thin side of the blades
RIVET = (930, 60, 34)                   # centre and radius in pixels


def uv(area, z, y):
    left, top, z0, y0 = AREAS[area]
    return (left + (z - z0) * PPC) / SIZE, 1 - (top + (y0 - y) * PPC) / SIZE
