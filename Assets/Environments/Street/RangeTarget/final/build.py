"""Range target on a steel stand, 60 x 50 x 180 cm. Flat board with an abstract outline and rings."""
import sys; from pathlib import Path; sys.path.append(str(Path(__file__).resolve().parents[3]/"Shared/YardProps"))
from yard import Yard
kit = Yard(__file__, 'wbevel')
X0, X1 = -.036, -.020  # front and back of the board
WIDE = [(-.30, .71), (-.29, .70), (.29, .70), (.30, .71), (.30, 1.45), (.25, 1.50), (.125, 1.50), (-.125, 1.50), (-.25, 1.50), (-.30, 1.45)]
HEAD = [(-.125, 1.50), (.125, 1.50), (.125, 1.77), (.095, 1.80), (-.095, 1.80), (-.125, 1.77)]


def build(lod):
    m = kit.mesh(); c = .003 if lod == 0 else 0
    wide = WIDE if lod < 2 else [(-.30, .70), (.30, .70)] + WIDE[4:6] + WIDE[8:]
    front, back = kit.to('target', (1, .30, -.30), (2, 1.80, .70)), kit.to('ply', (1, -.30, .30), (2, 1.80, .70))
    for loop in (wide, HEAD):
        kit.quad(m, [(X0, y, z) for y, z in loop], (-1, 0, 0), front); kit.quad(m, [(X1, y, z) for y, z in loop], (1, 0, 0), back)
        for (ya, za), (yb, zb) in zip(loop, loop[1:] + loop[:1]):
            if za == zb == 1.50 and (abs(ya) < .2 or loop is HEAD) and abs(yb) < .2: continue  # neck, inside the board
            n = (0, zb - za, ya - yb); n = tuple(v/((n[1]**2 + n[2]**2)**.5) for v in n); length = ((yb - ya)**2 + (zb - za)**2)**.5
            x, y, w, h = kit.regions['wbevel']; u = max(8, min(1, length/.83)*w)
            m.poly([(X0, ya, za), (X0, yb, zb), (X1, yb, zb), (X1, ya, za)], [n]*4, [(x, y + 1), (x + u, y + 1), (x + u, y + h - 1), (x, y + h - 1)])
    for s in (1, -1):
        y = s*.22
        kit.bar(m, (-.25, y - .025, 0), (.25, y + .025, .05), 'black', c, '-z')
        kit.bar(m, (-.02, y - .02, .05), (.02, y + .02, .86), 'black', c, '-z')
        if lod == 0:
            kit.bar(m, (-.026, y - .055, .775), (.026, y + .055, .815), 'plate', .002, '-x')
    kit.bar(m, (-.018, -.20, .06), (.018, .20, .10), 'black', c, '-y +y')
    return {'Body': (m, (0, 0, 0))}


kit.finish(build)
