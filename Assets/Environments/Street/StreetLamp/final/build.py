"""Street lamp: origin at the pole, the arm reaches 128 cm forward."""
import sys
import os
sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from street_kit import Street  # noqa: E402
kit = Street(__file__)


def build(lod):
    m = kit.mesh()
    s = 12
    for a, b, c, d in ([(s, -s), (s, s), (-s, s), (-s, -s)][k:] + [(s, -s), (s, s), (-s, s), (-s, -s)][:k] for k in range(4)):
        kit.quad(m, (*a, 2.5), (*b, 2.5), (*b, 0), (*a, 0), 'iron')
    kit.quad(m, (-s, -s, 2.5), (-s, s, 2.5), (s, s, 2.5), (s, -s, 2.5), 'flange', 541)
    pole = [[(9, 2.4), (8.6, 86), (10, 87.5), (10, 90), (7, 91.5), (4.6, 512), (7.5, 513), (7.5, 519), (6.5, 520), (0, 520)],
            [(9, 2.4), (8.8, 90), (6.9, 91.5), (4.6, 512), (7.5, 513), (7.5, 520), (0, 520)],
            [(9, 2.4), (8.8, 91), (5.6, 92), (5, 520), (0, 520)]][lod]
    kit.lathe(m, (0, 0), pole, (8, 6, 4)[lod], 'iron')
    kit.pipe(m, (0, 0, 498), (98, 0, 486), 3.1, 2.6, (6, 4, 4)[lod], 'iron')
    kit.pipe(m, (98, 0, 476), (98, 0, 488.6), 2.5, 2.5, (6, 4, 4)[lod], 'iron')
    if lod == 0: kit.lathe(m, (98, 0), [(2.5, 488.6), (0, 489.4)], 6, 'iron')
    if lod < 2: kit.pipe(m, (3, 0, 470), (31, 0, 493), 1.4, 1.4, (5, 3)[lod], 'iron')
    shade = [([(0, 453.6), (17, 457), (30, 453), (30, 455.5), (24, 463), (12, 468.5), (8, 475), (2, 478.5)], ['glow', 'cream'] + ['iron']*5),
             ([(0, 453.6), (17, 457), (30, 453), (29, 457.5), (12, 468.5), (6.5, 477)], ['glow', 'cream'] + ['iron']*3),
             ([(0, 455.5), (30, 453), (28, 458.5), (7, 475)], ['glow'] + ['iron']*2)][lod]
    kit.lathe(m, (98, 0), shade[0], (12, 8, 8)[lod], shade[1])
    return {'Body': (m, (0, 0, 0))}


kit.finish(build)
