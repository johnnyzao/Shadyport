"""Offline floor and headroom checks for Porto–Gaia–Marina–Porto."""

from collections import defaultdict
from math import ceil, cos, dist, hypot, pi, radians, sin, sqrt
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
import foz
from foz_douro import MARGENS, margem

FLOOR_TOLERANCE = .20
HEADROOM = 3.50
SURFACE_DETAIL = .08
MAX_STEP = .28
WIDTH = 10
SAMPLE_STEP = .8


def interpolate(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))


def samples(nodes, offsets=(0,)):
    """Sample each joint, including the two different normals at each bend."""
    for a, b in zip(nodes, nodes[1:]):
        dx, dy = b[0] - a[0], b[1] - a[1]
        run = hypot(dx, dy)
        if not run:
            raise ValueError(f"Repeated or vertical waypoint: {a} -> {b}")
        steps = ceil(dist(a, b) / SAMPLE_STEP)
        for i in range(steps + 1):
            x, y, z = interpolate(a, b, i / steps)
            yield [(x - offset * dy / run, y + offset * dx / run, z)
                   for offset in offsets]


def marginal(a, b, bank):
    offset = -14 if bank == 1 else 14
    knots = [x for x, *_ in MARGENS if min(a, b) < x < max(a, b)]
    if a > b:
        knots.reverse()
    return [(x, margem(x, bank) + offset, 4) for x in (a, *knots, b)]


def route(return_nodes):
    porto = marginal(-345, 80, 1)
    gaia = marginal(80, -101, 2)
    luz_start = (-115, 830)
    luz_end = foz.port(0, 0)
    luz = [(*interpolate(luz_start, luz_end, i / 10), 4 + 6 * sin(i * pi / 10))
           for i in range(11)]
    square = [(*foz.port(11 * cos(radians(a)), 87 + 11 * sin(radians(a))), 4)
              for a in range(270, 179, -5)]
    square[0] = (*foz.port(0, 76), 4)
    marina = [(*foz.port(0, 0), 4), *square,
              (*foz.port(-14, 87), 4), (*foz.port(-78, 89), 4), (*foz.port(-225, 85), 4)]
    return [
        ("Porto", porto),
        ("Ponte de ferro", [porto[-1], (80, 405, 4), (80, 585, 4), gaia[0]]),
        ("Gaia", gaia),
        ("Saída de Gaia", [gaia[-1], (-101, 797, 4), luz[0]]),
        ("Ponte da Luz", luz),
        ("Marina e rotunda", marina),
        ("Retorno", list(reversed(return_nodes))),
    ]


def length(nodes):
    return sum(dist(a, b) for a, b in zip(nodes, nodes[1:]))


def ground_height(triangles, x, y):
    tops = []
    for a, b, c in triangles:
        u, v, w = (j - i for i, j in zip(a, b))
        p, q, r = (j - i for i, j in zip(a, c))
        determinant = u*q - p*v
        if abs(determinant) < 1e-8:
            continue
        t = ((x-a[0])*q - (y-a[1])*p) / determinant
        s = ((y-a[1])*u - (x-a[0])*v) / determinant
        if min(t, s, 1-t-s) >= -1e-7:
            tops.append(a[2] + t*w + s*r)
    return max(tops, default=None)


def clip_linear(lo, hi, intercept, slope):
    # Intersect a z interval with -1 <= intercept + slope*z <= 1.
    if abs(slope) < 1e-12:
        return (lo, hi) if abs(intercept) <= 1.00000001 else None
    a, b = sorted(((-1 - intercept) / slope, (1 - intercept) / slope))
    lo, hi = max(lo, a), min(hi, b)
    return (lo, hi) if lo <= hi + 1e-9 else None


def clip_radial(lo, hi, coordinates):
    # Cylinder and sphere reduce to a quadratic along the vertical ray.
    a = sum(slope**2 for _, slope in coordinates)
    b = 2 * sum(base * slope for base, slope in coordinates)
    c = sum(base**2 for base, _ in coordinates) - 1
    if a < 1e-16:
        return (lo, hi) if c <= 1e-9 else None
    discriminant = b*b - 4*a*c
    if discriminant < 0:
        return None
    root = sqrt(discriminant)
    lo, hi = max(lo, (-b-root)/(2*a)), min(hi, (-b+root)/(2*a))
    return (lo, hi) if lo <= hi + 1e-9 else None


class Volume:
    """Intersect the actual oriented primitive used by the Foz generator."""

    def __init__(self, shape, color, part):
        self.shape, self.color = shape, color
        x, y, z, w, d, h, yaw, pitch, roll = part
        self.center = (x, y, z)
        self.w, self.d, self.h = w/2, d/2, h/2
        self.ca, self.sa = cos(radians(yaw)), sin(radians(yaw))
        self.cb, self.sb = cos(radians(pitch)), sin(radians(pitch))
        self.cr, self.sr = cos(radians(roll)), sin(radians(roll))
        # Bounding radius encloses the part for both the spatial index and z culling.
        self.radius = hypot(w, d, h) / 2

    def vertical_interval(self, x, y):
        cx, cy, cz = self.center
        dx, dy = x-cx, y-cy
        u = dx*self.ca + dy*self.sa
        v = dy*self.ca - dx*self.sa
        w = -u*self.sb
        axis_x = (u*self.cb/self.w, self.sb/self.w)
        axis_y = ((v*self.cr-w*self.sr)/self.d, -self.cb*self.sr/self.d)
        axis_z = ((v*self.sr+w*self.cr)/self.h, self.cb*self.cr/self.h)
        lo, hi = -self.radius, self.radius
        if self.shape == "Sphere":
            result = clip_radial(lo, hi, (axis_x, axis_y, axis_z))
        elif self.shape == "Cylinder":
            height = clip_linear(lo, hi, *axis_z)
            result = clip_radial(*height, (axis_x, axis_y)) if height else None
        else:
            assert self.shape == "Box", self.shape
            result = (lo, hi)
            for coordinate in (axis_x, axis_y, axis_z):
                result = clip_linear(*result, *coordinate)
                if result is None:
                    return None
        return (result[0] + cz, result[1] + cz) if result is not None else None


class Geometry:
    CELL = 30

    def __init__(self, groups):
        self.cells = defaultdict(list)
        for (shape, color), parts in groups.items():
            for part in parts:
                # The water plane is scenery and cannot support an empty bridge.
                if color == "wave":
                    continue
                volume = Volume(shape, color, part)
                x, y, _ = volume.center
                r = volume.radius
                for i in range(int((x-r)//self.CELL), int((x+r)//self.CELL)+1):
                    for j in range(int((y-r)//self.CELL), int((y+r)//self.CELL)+1):
                        self.cells[i, j].append(volume)

    def passage(self, point, required_color=None):
        x, y, expected = point
        intervals = []
        for volume in self.cells[x//self.CELL, y//self.CELL]:
            if abs(expected-volume.center[2]) > volume.radius + HEADROOM + FLOOR_TOLERANCE:
                continue
            interval = volume.vertical_interval(x, y)
            if interval:
                intervals.append((*interval, volume))
        floors = [hi for _, hi, vol in intervals if abs(hi-expected) <= FLOOR_TOLERANCE
                  and (required_color is None or vol.color == required_color)]
        if not floors:
            return None, "sem piso à cota prevista"
        floor = max(floors)
        for lo, hi, vol in intervals:
            if hi > floor + SURFACE_DETAIL and lo < floor + HEADROOM:
                return None, f"obstáculo {vol.shape}/{vol.color} em {tuple(round(v, 2) for v in vol.center)}"
        return floor, None


def examine(geometry, legs, offsets=(0,), required_color=None):
    problems = {}
    previous = [None] * len(offsets)
    for name, nodes in legs:
        for section in samples(nodes, offsets):
            for i, point in enumerate(section):
                floor, problem = geometry.passage(point, required_color)
                if floor is not None and previous[i] is not None:
                    if abs(floor - previous[i]) > MAX_STEP:
                        problem = f"degrau de {abs(floor - previous[i]):.2f} m"
                previous[i] = floor
                if problem:
                    key = (name, problem)
                    place = tuple(round(v, 2) for v in point)
                    count, first, _ = problems.get(key, (0, place, place))
                    problems[key] = (count + 1, first, place)
    return [f"{name}, {problem} ({count} amostras de {first} a {last})"
            for (name, problem), (count, first, last) in problems.items()]


class FozCircuitoTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        from foz_anel import ilha, retorno, trocos

        cls.geometry = Geometry(foz.build())
        cls.return_nodes = retorno(foz.port)
        cls.legs = route(cls.return_nodes)
        cls.trocos = list(zip(("Ponte norte", "Estrada da ilha", "Ponte sul", "Acesso à marina"),
                              trocos(foz.port), strict=True))
        cls.terrain = [face for faces in ilha().values() for face in faces]

    def test_return_spans_and_closed_circuit_lengths(self):
        north, island_road, _, access = (nodes for _, nodes in self.trocos)
        self.assertLess(dist(north[0], self.return_nodes[0]), .03)
        self.assertLess(dist(access[-1], self.return_nodes[-1]), .03)
        self.assertAlmostEqual(dist((-115, 830), foz.port(0, 0)),
                               .65 * hypot(100, 280), delta=.05)
        for (_, nodes), (_, following) in zip(self.trocos, self.trocos[1:]):
            self.assertLess(dist(nodes[-1], following[0]), .03,
                            f"Troços do retorno desligados: {nodes[-1]} -> {following[0]}")
        for name, nodes in (self.trocos[0], self.trocos[2]):
            self.assertGreater(length(nodes), 0)
            self.assertLessEqual(length(nodes), 500, f"{name}: {length(nodes):.2f} m")
            sections = list(samples(nodes))
            x, y, _ = sections[len(sections) // 2][0]
            self.assertIsNone(ground_height(self.terrain, x, y),
                              f"A malha da ilha prolonga-se até ao meio da {name}: {(x,y)}")
        self.assertLess(sum(length(nodes) for _, nodes in self.legs), 2400)
        self.assertAlmostEqual(sum(length(nodes) for _, nodes in self.trocos),
                               length(self.return_nodes), delta=.04)
        self.assertGreater(length(island_road), 0)

    def test_island_road_lies_on_continuous_terrain(self):
        _, nodes = self.trocos[1]
        for section in samples(nodes, (-3.5, 0, 3.5)):
            center = section[1]
            # At the skewed shoreline, the shoulder crosses the abutment
            # before the centreline. The separate pavement test covers it.
            if min(dist(center, nodes[0]), dist(center, nodes[-1])) < 2:
                section = [center]
            for point in section:
                x, y, _ = point
                floor, problem = self.geometry.passage(point, "shale")
                self.assertIsNone(problem, (point, problem))
                terrain = ground_height(self.terrain, x, y)
                self.assertIsNotNone(terrain, f"Sem terreno sob a estrada da ilha: {point}")
                self.assertAlmostEqual(terrain, 5.94, delta=.06, msg=str(point))
                self.assertGreaterEqual(floor + .01, terrain, point)
                self.assertLessEqual(floor - terrain, .15, point)

    def test_return_parts_floor_and_clearance(self):
        issues = examine(self.geometry, self.trocos, (-3.5, -2, 0, 2, 3.5), "shale")
        self.assertFalse(issues, "\n" + "\n".join(issues))

    def test_circuit_floor_and_clearance_both_directions(self):
        for (_, nodes), (_, following) in zip(self.legs, self.legs[1:] + self.legs[:1]):
            self.assertLess(dist(nodes[-1], following[0]), .03,
                            f"Troços desligados: {nodes[-1]} -> {following[0]}")
        backwards = [(name, list(reversed(nodes))) for name, nodes in reversed(self.legs)]
        for direction, legs in (("Porto–Gaia–Marina", self.legs),
                                ("Porto–Marina–Gaia", backwards)):
            with self.subTest(direction=direction):
                issues = examine(self.geometry, legs, (-3.5,-2,0,2,3.5), "shale")
                self.assertFalse(issues, "\n" + "\n".join(issues))

    def test_return_has_ten_metres_of_clear_road(self):
        offsets = tuple(range(-WIDTH//2, WIDTH//2+1))
        issues = examine(self.geometry, [("Retorno", self.return_nodes)], offsets, "shale")
        self.assertFalse(issues, "\n" + "\n".join(issues))


if __name__ == "__main__":
    unittest.main()

