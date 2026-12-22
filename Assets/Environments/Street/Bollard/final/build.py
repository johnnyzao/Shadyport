"""Cast iron bollard in one turned piece."""
import os
import sys
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../StreetLamp/final'))
from street_kit import Street  # noqa: E402
kit = Street(__file__)


def build(lod):
    m = kit.mesh()
    rings, regions = [([(8, 0), (8, 9.2), (6.3, 10.6), (5.1, 76.4), (5.1, 79.8), (7.2, 82.4), (7.5, 88.4), (6.3, 91.9), (3.6, 94.3), (0, 95)],
                       ['ironbar', 'iron', 'iron', 'cream', 'iron', 'ironbar', 'iron', 'iron', 'iron']),
                      ([(8, 0), (8, 9.6), (6.2, 10.6), (5.1, 76.4), (5.1, 79.8), (7.4, 82.6), (7.5, 88.5), (5.4, 93.2), (0, 95)],
                       ['ironbar', 'iron', 'iron', 'cream', 'iron', 'iron', 'iron', 'iron']),
                      ([(8, 0), (5.2, 76), (5.2, 80), (7.5, 86), (4.2, 95), (0, 95)], ['iron', 'cream', 'iron', 'iron', 'iron'])][lod]
    kit.lathe(m, (0, 0), rings, (12, 8, 8)[lod], regions)
    return {'Body': (m, (0, 0, 0))}


kit.finish(build)
