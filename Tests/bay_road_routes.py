"""Emit ASCII centreline segments in world metres for Shadyport's Bahia traffic tests."""
from collections import defaultdict
from math import cos, dist, hypot, isfinite, radians, sin
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))

from foz_circuito import foz, marginal, route
from foz_ring import stretches, return_road
from foz_douro import margin
from foz_marina import marina

ROOT = Path(__file__).resolve().parents[1]


def marina_roads():
    """Recover the nodes used by spans(), removing the mesh seam overlap."""
    roads = defaultdict(list)
    names = {
        "Alameda": ("Alameda", 4),
        "Rua poente": ("Poente", 4),
        "Rua do cais": ("Cais", 4),
        "Caminho da península": ("Peninsula", 1.3),
        "Via da encosta": ("Encosta", 1.3),
        "Rua curva da colina": ("Colina", 1.3),
        "Rua alta": ("Alta", 1.3),
    }

    def capture(label, x, y, z, dx, dy, dz, color, yaw=0, pitch=0, **kwargs):
        if label not in names or (label == "Alameda" and x < 0):
            return
        name, overlap = names[label]
        theta, slope = radians(yaw), radians(pitch)
        r = (dx - overlap) / 2
        h = z + dz * (.5 + .5 * cos(slope))
        points = roads[name]
        for t in (-r, r):
            local = x + t*cos(theta)*cos(slope), y + t*sin(theta)*cos(slope)
            node = (*foz.port(*local), h + t*sin(slope))
            if t < 0 and points:
                assert dist(points[-1], node) < .001, (name, node)
            else:
                points.append(node)

    marina(capture)
    assert len(roads) == len(names)
    for name, points in roads.items():
        # A straight line in plan can cross a grade change. Keep the local
        # elevation samples, even if several have the same heading.
        yield "Marina" + name, points


def roads():
    # The validated ring includes the lower deck, riversides and roundabout.
    legs = route(return_road(foz.port))
    for name, (_, points) in zip(("Porto", "FerroBaixa", "Gaia", "GaiaSaida",
                                 "Luz", "MarinaRotunda"), legs):
        if name == "MarinaRotunda":
            points = [points[0], *points[1:20:3], *points[20:]]
        yield name, points
    yield from zip(("PontePorto", "Ilha", "PonteMarina", "MarinaAcesso"), stretches(foz.port))
    yield "PortoEste", marginal(80, 313, 1)
    yield "GaiaEste", marginal(80, 313, 2)
    yield "GaiaOeste", marginal(-101, -345, 2)
    yield "PortoEntrada", [(-101,185,0), (-101,225,4), (-101,margin(-101,1)-14,4)]
    yield "GaiaTransversal", [(-212,754,4), (203,754,4)]
    yield "FerroAlta", [(80,285,48), (80,705,48)]
    for name, bank, sign, start, end in (("Porto",1,-1,272,285), ("Gaia",2,1,720,705)):
        yield name+"Eixo", [(-210,margin(-210,bank)+sign*14,4), (-210,start,4)]
        yield name+"Subida", [(-210,start,4),(-161,start,10),(-117,start+sign*9,17),
                             (-83,start+sign*9,23),(-28,start,32),(13,end,39),
                             (73,end,48),(80,end,48)]
    yield "PortoRibeira", [(45,389,4),(36,380,4),(1,343,15.7),(-35,309,27.7)]
    yield "GaiaMorro", [(23,612,4),(28,622,5.75),(62,694,46.15)]
    yield from marina_roads()
    # Core avenues have lampposts on the painted centreline, so exercise
    # each side separately. Stop before the rise at the southern gate.
    for x in (-101,36,125):
        for lane in (-4,4):
            yield f"BaixaX{x+lane}", [(x+lane,-203,0),(x+lane,185 if x==-101 else 204,0)]
    # Stay clear of the steps by the exchange, the NW building and the
    # southern ramp. Its centreline has a separate PortoEntrada test.
    for y in (-206,-18.7,18.7,206):
        x = -88 if y == 206 else -107
        yield f"BaixaY{int(y)}", [(x,y,0),(134,y,0)]


def main():
    destination = ROOT / "output" / sys.argv[1] / "routes.txt"
    if not destination.resolve().is_relative_to((ROOT / "output").resolve()):
        raise ValueError("Choose a run directory under output")
    destination.parent.mkdir(parents=True, exist_ok=True)
    lines = []
    total = 0.
    for name, nodes in roads():
        for i, (a, b) in enumerate(zip(nodes, nodes[1:])):
            assert all(map(isfinite, (*a, *b))) and hypot(b[0]-a[0], b[1]-a[1]) > .1
            total += dist(a,b)
            lines.append(f"{name}_{i:03d} " + " ".join(f"{p:.4f}" for p in (*a,*b)))
    assert len(set(line.split()[0] for line in lines)) == len(lines)
    destination.write_text("\n".join(lines)+"\n", encoding="ascii")
    print(len(lines), round(total, 1), destination)


if __name__ == "__main__":
    main()
