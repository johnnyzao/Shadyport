"""Generate road centrelines from the same plan used by build_porto_gaia.py."""
import argparse
import json
from math import hypot, isfinite
from pathlib import Path
from unicodedata import normalize

ROOT = Path(__file__).resolve().parents[1]
FIVE = {"Marginal do Porto", "Marginal de Gaia", "Rua dos Tanoeiros",
        "Subida da Ponte", "Rua das Caves"}


def segments(five=False, network=False, kerb=False):
    if kerb:
        # Extend both waterfront segments past the 12 cm pavement edge.
        rows = "PortoKerb 80 391 4.02 120.8 382.4090909 4.14\n"
        rows += "GaiaKerb 137 592 4.02 192.5 572.47222 4.14\n"
        if network:
            rows += "PortoKerb_back 120.8 382.4090909 4.14 80 391 4.02\n"
            rows += "GaiaKerb_back 192.5 572.47222 4.14 137 592 4.02\n"
        return rows
    plan = ROOT / "Assets/Mapas/PortoGaia/planta.json"
    streets = json.loads(plan.read_text(encoding="utf-8"))["ruas"]
    missing = FIVE - {r["nome"] for r in streets}
    if five and missing:
        raise ValueError(f"Missing regression streets: {missing}")
    rows = []
    for street in streets:
        if five and street["nome"] not in FIVE:
            continue
        name = normalize("NFKD", street["nome"]).encode("ascii", "ignore").decode().replace(" ", "_")
        points = street["pontos"]
        if len(points) < 2:
            raise ValueError(f"No segments for {name}")
        for i, (a, b) in enumerate(zip(points, points[1:])):
            if not all(map(isfinite, (*a, *b))) or hypot(b[0]-a[0], b[1]-a[1]) <= .1:
                raise ValueError(f"Invalid segment {name}_{i}")
            rows.append(f"{name}_{i} {a[0]} {a[1]} 4.02 {b[0]} {b[1]} 4.02")
    if network:
        # Solo reverses every segment in C++. Network drives each row once.
        for line in rows.copy():
            name, *coords = line.split()
            rows.append(" ".join([name+"_back", *coords[3:], *coords[:3]]))
    if not rows or len({row.split()[0] for row in rows}) != len(rows):
        raise ValueError("Empty route list or duplicate segment names")
    return "\n".join(rows)+"\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("folder")
    parser.add_argument("--five", action="store_true")
    parser.add_argument("--network", action="store_true")
    args = parser.parse_args()
    destination = ROOT / "output" / args.folder / "routes.txt"
    if not destination.resolve().is_relative_to((ROOT / "output").resolve()):
        raise ValueError("Choose a run directory under output")
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(segments(args.five, args.network), encoding="ascii")
