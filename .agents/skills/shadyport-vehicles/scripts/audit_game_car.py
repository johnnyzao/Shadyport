"""Find the usual defects of a car the game already has, with their place on the car. Reads only.

python -B .agents/skills/shadyport-vehicles/scripts/audit_game_car.py <car> [--fleet FOLDER] [--paint paint]

Reads <car>.fvc, <car>Bay.fvc and their LOD1 and LOD2. Places are x, y, z in centimetres: +X nose, -Y driver, z up.
The share of edges with 3+ faces counts the deliberate inner copies of roof and glass, so compare it with duplicates.
It points at places to look at. It cannot see bad proportions or a dull reflection.
"""
import argparse
import sys
from collections import Counter
from pathlib import Path

import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.spatial import cKDTree

ROOT = Path(__file__).resolve().parents[4]
sys.path[:0] = [str(ROOT / "Tools/Atelier/CarBody"), str(Path(__file__).parent)]
from check_car import measure
from fvc import read


def load(folder, car, level):
    """Every triangle in vehicle space, with its part and section."""
    points, parts, slots = [], [], []
    for name in (car, car + "Bay"):
        path = folder / f"{name}{level}.fvc"
        if not path.exists():
            return None
        for part, (pivot, sections) in read(path).items():
            for slot, v in sections:
                t = v[:, :3].reshape(-1, 3, 3) + pivot
                points.append(t)
                parts += [name + "." + part] * len(t)
                slots += [slot] * len(t)
    return np.vstack(points), np.array(parts), np.array(slots)


def places(p, reach=12, most=8):
    """Groups of close points, largest first."""
    if not len(p):
        return "none"
    pairs = cKDTree(p).query_pairs(reach, output_type="ndarray")
    n, group = connected_components(coo_matrix((np.ones(len(pairs)), (pairs[:, 0], pairs[:, 1])), shape=(len(p),) * 2), directed=False)
    size = Counter(group).most_common(most)
    return "; ".join(f"{c} near ({', '.join(f'{x:.0f}' for x in p[group == g].mean(0))})" for g, c in size) + (f"; {n - most} more places" if n > most else "")


def shards(t, limit=6, reach=1.0):
    """Tiny pieces of skin joined to nothing."""
    _, w = np.unique((t.reshape(-1, 3) / .02).round().astype(int), axis=0, return_inverse=True)
    f = w.ravel().reshape(-1, 3)
    n = f.max() + 1
    _, group = connected_components(coo_matrix((np.ones(2 * len(f)), (f[:, [0, 1]].ravel(), f[:, [1, 2]].ravel())), shape=(n, n)), directed=False)
    g = group[f[:, 0]]
    count = np.bincount(g)
    return t[count[g] <= limit].mean(1)


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("car")
    a.add_argument("--fleet", type=Path, default=ROOT / "Content/Shadyport/Fleet")
    a.add_argument("--paint", default="paint", help="section that takes the colour of the player")
    a = a.parse_args()
    levels = {n: load(a.fleet, a.car, n) for n in ("", "LOD1", "LOD2")}
    if levels[""] is None:
        raise SystemExit(f"{a.car} is not a pair of FVC2 files in {a.fleet}")
    t, part, slot = levels[""]
    body = np.char.find(part, "Roda_") < 0
    print("triangles", {n or "LOD0": len(v[0]) if v else "missing" for n, v in levels.items()})
    area = np.linalg.norm(np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), axis=1) / 2
    c = t.mean(1)
    middle = c[body].mean(0) * [1, 0, 1]
    normal = np.cross(t[:, 2] - t[:, 0], t[:, 1] - t[:, 0])  # FVC winding
    outside = body & (((c - middle) * normal).sum(1) > 0)
    skin = {s: area[outside & (slot == s)].sum() for s in set(slot[outside])}
    print("largest outer sections, m2:", {str(k): round(float(v) / 1e4, 1) for k, v in sorted(skin.items(), key=lambda x: -x[1])[:7]})
    painted = body & (slot == a.paint)
    if not painted.any():
        painted = body & (slot == max(skin, key=skin.get))
        print(f"DEFECT fixed paint: no section '{a.paint}', so the chosen colour never shows. Largest section used below: {slot[painted][0]}")
    tag = {s: i for i, s in enumerate(sorted(set(slot)))}
    for name in sorted(set(part[body])):
        k = part == name
        if k.sum() < 200:
            continue
        r = measure(t[k].reshape(-1, 3), np.arange(3 * k.sum()).reshape(-1, 3), np.array([tag[s] for s in slot[k]]))
        print(f"{name}: {k.sum()} triangles, slivers {r['sliver_pct']}%, border teeth {r['boundary_teeth_pct']}% of {r['boundary_edges_tested']}, "
              f"duplicates {r['duplicate_faces']}, edges with 3+ faces {r['nonmanifold_pct']}%")
    print("loose painted shards:", places(shards(t[painted])))
    p = np.unique(t[painted].reshape(-1, 3).round(2), axis=0)
    far = cKDTree(p).query(p * [1, -1, 1])[0] > 1
    print(f"painted points without a mirror image: {100 * far.mean():.1f}%:", places(p[far]))


if __name__ == "__main__":
    main()
