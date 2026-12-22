"""Pine crate, 115 x 90 x 90 cm. Boards, proud battens and a lid on a rear hinge."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/"Shared/YardProps"))
from yard import Yard
kit = Yard(__file__, 'wbevel')
F, W, H, TOP, SKIN, WALL = .444, .575, .90, .858, .012, .036


def build(lod):
    b, l = kit.mesh(), kit.mesh(); c = .003 if lod == 0 else 0; e = 'worn'
    if lod == 2:
        kit.patch(b, (-.45, -W, 0), (.45, W, TOP), {'-x': 'planks', '+x': 'planks', '-y': ('planks', (0, 0, .78, 1)), '+y': ('planks', (.22, 0, 1, 1))})
        kit.patch(l, (-.45, -W, TOP + .002), (.45, W, H), {'-x': 'batten', '+x': 'batten', '-y': 'batten', '+y': 'batten', '+z': ('planks', (0, 0, 1, .8))})
        return {'Body': (b, (0, 0, 0)), 'Lid': (l, (.444, 0, .86))}
    x, y = F - SKIN, W - SKIN; ix, iy = F - WALL, W - WALL
    kit.patch(b, (-x, -y, 0), (x, y, TOP), {'-x': 'planks', '+x': 'planks', '-y': ('planks', (0, 0, .78, 1)), '+y': ('planks', (.22, 0, 1, 1))})
    # inside: four walls and the floor
    kit.quad(b, [(-ix, -iy, .04), (-ix, iy, .04), (-ix, iy, TOP), (-ix, -iy, TOP)], (1, 0, 0), kit.to('planks', (1, -iy, iy), (2, TOP, .04), (0, 0, 1, .8)))
    kit.quad(b, [(ix, -iy, .04), (ix, iy, .04), (ix, iy, TOP), (ix, -iy, TOP)], (-1, 0, 0), kit.to('planks', (1, iy, -iy), (2, TOP, .04), (0, 0, 1, .8)))
    for s in (1, -1): kit.quad(b, [(-ix, s*iy, .04), (ix, s*iy, .04), (ix, s*iy, TOP), (-ix, s*iy, TOP)], (0, -s, 0), kit.to('planks', (0, -ix, ix), (2, TOP, .04), (.1, 0, .85, .8)))
    kit.quad(b, [(-ix, -iy, .04), (ix, -iy, .04), (ix, iy, .04), (-ix, iy, .04)], (0, 0, 1), kit.to('planks', (1, iy, -iy), (0, ix, -ix), (0, .2, 1, 1)))
    # top of the boards
    for s in (1, -1):
        kit.quad(b, [(s*ix, -iy, TOP), (s*ix, iy, TOP), (s*x, y, TOP), (s*x, -y, TOP)], (0, 0, 1), kit.to('batten', (1, -y, y), (0, s*x, s*ix)))
        kit.quad(b, [(-ix, s*iy, TOP), (ix, s*iy, TOP), (x, s*y, TOP), (-x, s*y, TOP)], (0, 0, 1), kit.to('batten', (0, -x, x), (1, s*y, s*iy)))
    # battens, 12 mm proud
    for fx in (-1, 1):
        xa, xb = sorted((fx*F, fx*x)); inside = '+x' if fx < 0 else '-x'
        for s in (1, -1):
            ya, yb = sorted((s*W, s*(W - .08))); kit.bar(b, (xa, ya, 0), (xb, yb, TOP), 'batten', c, inside + ' -z', (0, 0, .75, 1) if s > 0 else (.25, 0, 1, 1), e)
            sa, sb = sorted((fx*x, fx*(x - .045))); ya, yb = sorted((s*W, s*y))
            kit.bar(b, (sa, ya, 0), (sb, yb, TOP), 'batten', 0, ('+y' if s < 0 else '-y') + ' -z ' + ('-x' if fx < 0 else '+x'), (0, 0, .75, 1))
        kit.bar(b, (xa, -W + .08, 0), (xb, W - .08, .075), 'batten', c, inside + ' -z -y +y', (0, 0, 1, 1), e)
    for s in (1, -1):
        ya, yb = sorted((s*W, s*y)); kit.bar(b, (-x + .045, ya, 0), (x - .045, yb, .06), 'batten', 0, ('+y' if s < 0 else '-y') + ' -z -x +x', (.1, 0, .85, 1))
    kit.bar(b, (-F, -.04, .075), (-x, .04, TOP), 'batten', c, '+x -z', (0, 0, .7, 1), e)
    # lid: boards, two flush end battens on top, two battens under it
    lo, zt = TOP + .002, H - .005
    kit.patch(l, (-F, -W, lo), (F, W, zt), {'-x': 'batten', '+x': 'batten', '-y': 'batten', '+y': 'batten', '+z': 'planks', '-z': ('planks', (1, .8, 0, 0))}, c, e)
    for s in (1, -1):
        ya, yb = sorted((s*(W - .004), s*(W - .09))); kit.bar(l, (-F + .004, ya, zt), (F - .004, yb, H), 'batten', .002 if c else 0, '-z', (0, 0, .78, 1), e)
        if lod == 0:
            ya, yb = sorted((s*.29, s*.37)); kit.bar(l, (-.36, ya, lo - .02), (.36, yb, lo), 'batten', c, '+z', (.2, 0, .85, 1), e)
    # steel: catch and strap, corner brackets, two hinges. They reach the full 90 cm
    p = lambda m, a, z, skip='+x', f='plate': kit.bar(m, a, z, f, .0012 if c else 0, skip)
    p(l, (-.45, -.021, .772), (-F, .021, .888))
    p(b, (-.45, -.026, .700), (-F, .026, .768))
    for s in (1, -1):
        ya, yb = sorted((s*(W - .002), s*(W - .125))); p(b, (-.45, ya, .002), (-F, yb, .04))
        if lod == 0: ya, yb = sorted((s*(W - .002), s*(W - .042))); p(b, (-.45, ya, .04), (-F, yb, .125), '+x -z')
        ya, yb = sorted((s*.30, s*.40)); p(b, (F, ya, .775), (.45, yb, TOP - .002), '-x')
    return {'Body': (b, (0, 0, 0)), 'Lid': (l, (.444, 0, .86))}


kit.finish(build)
