"""Check the Stern files: parts, slots, pivots, panes, symmetry, budget, floor height and tyre clearance.

python -B Tests/stern_uv.py [--fleet FOLDER]
"""
import argparse
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = next(p for p in Path(__file__).resolve().parents if (p / "Tools/Atelier/CarBody").is_dir())
sys.path.insert(0, str(ROOT / "Tools/Atelier/CarBody"))
from fvc import plain, read

WHEELS = {"Roda_DE": (168.3, -81), "Roda_DD": (168.3, 81), "Roda_TE": (-142.3, -81), "Roda_TD": (-142.3, 81)}
MAIN = ["Body", *WHEELS, "Hood", "Front-1", "Front1", "Rear-1", "Rear1", "Boot"]
BAY = ["Body", "base-1", "rod-1", "base1", "rod1"]
RADIUS, HALF = 35.6, 12.3
BUDGET = {"": (35000, 75000), "LOD1": (20000, 45000), "LOD2": (10000, 30000)}


def samples(t, step):
    """Points no further than step apart over every triangle."""
    n = np.maximum(1, np.ceil(np.linalg.norm(t - np.roll(t, 1, 1), axis=2).max(1) / step)).astype(int)
    out = []
    for k in np.unique(n):
        i, j = np.array([(i, j) for i in range(k + 1) for j in range(k + 1 - i)]).T / k
        q = t[n == k]
        out.append((q[:, None, 0] + i[None, :, None] * (q[:, 1] - q[:, 0])[:, None] + j[None, :, None] * (q[:, 2] - q[:, 0])[:, None]).reshape(-1, 3))
    return np.vstack(out)


def level(fleet, lod):
    main, bay = ({k: (np.array(p, float), {s: np.asarray(v, float).reshape(-1, 3, 8) for s, v in q}) for k, (p, q) in read(fleet / f"{n}{lod}.fvc").items()} for n in ("stern", "sternBay"))
    assert list(main) == MAIN and list(bay) == BAY, (list(main), list(bay))
    total = sum(len(v) for f in (main, bay) for _, q in f.values() for v in q.values())
    assert BUDGET[lod][0] <= total <= BUDGET[lod][1], total
    for f in (main, bay):
        for name, (_, q) in f.items():
            for slot, v in q.items():
                assert np.isfinite(v).all(), (name, slot)
                g = np.cross(v[:, 2, :3] - v[:, 0, :3], v[:, 1, :3] - v[:, 0, :3])
                assert (np.linalg.norm(g, axis=1) > 0).all(), (name, slot, "empty triangle")
                assert ((g * v[:, :, 3:6].sum(1)).sum(1) >= 0).mean() > .995, (name, slot, "faces against their normals")
                assert (v[:, :, 6:] == -1).all(), (name, slot, "unexpected UV")
    for name, (x, y) in WHEELS.items():
        pivot, q = main[name]
        assert np.allclose(pivot, (x, y, RADIUS), atol=.01), (name, pivot)
        p = q["rubber"][:, :, :3].reshape(-1, 3)
        r = np.hypot(p[:, 0], p[:, 2])
        assert abs(r.max() - RADIUS) < .05 and abs(abs(p[:, 1]).max() - HALF) < .05, name
        assert all(np.hypot(v[:, :, 0], v[:, :, 2]).max() < 27 for s, v in q.items() if s != "rubber"), (name, "metal in the tyre")
    for a, b in (("Front-1", "Front1"), ("Rear-1", "Rear1")):  # both sides are the same door
        assert "window" in main[a][1] and "window" in main[b][1]
        left, right = (main[k][1]["paint"][:, :, :3].reshape(-1, 3) + main[k][0] for k in (a, b))
        assert np.allclose(np.sort(left @ [1, -7, 13]), np.sort(right @ [1, 7, 13]), atol=.05), (a, "is not the mirror of", b)
    pane = main["Body"][1]["window"][:, :, 0].mean(1)
    assert (pane > 40).any() and (pane < -120).any(), "windscreen or rear window missing"
    solid = [v[:, :, :3] + p for f in (main, bay) for n, (p, q) in f.items() if n not in WHEELS for v in q.values()]
    t = np.vstack(solid)
    assert t[:, :, 2].min() > 14, ("ground clearance", t[:, :, 2].min())
    worst = []
    for name, (x, y) in WHEELS.items():
        near = t[(t[:, :, 0].max(1) > x - 48) & (t[:, :, 0].min(1) < x + 48) & (t[:, :, 1].max(1) > y - 48) & (t[:, :, 1].min(1) < y + 48) & (t[:, :, 2].min(1) < 80)]
        p = samples(near, 1.2) - (x, y, RADIUS)
        for turn in ((-32, -16, 0, 16, 32) if name.startswith("Roda_D") else (0,)):
            c, s = np.cos(np.radians(turn)), np.sin(np.radians(turn))
            u, w = c * p[:, 0] + s * p[:, 1], -s * p[:, 0] + c * p[:, 1]
            gap = np.maximum(np.hypot(u, p[:, 2]) - RADIUS, abs(w) - HALF)
            worst.append((round(float(gap.min()), 2), name, turn, (p[gap.argmin()] + (x, y, RADIUS)).round(1).tolist()))
    worst.sort(key=lambda k: k[0])
    assert worst[0][0] > .4, worst[:4]
    print(f"stern{lod}: {total} triangles, smallest tyre gap {worst[0]}")


if __name__ == "__main__":
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("--fleet", type=Path, default=plain("stern"), help="undressed files; the game files are checked against the installed ones")
    folder = a.parse_args().fleet
    for lod in BUDGET:
        level(folder, lod)
    if folder == plain("stern"):  # the installed game files are these with shared surfaces
        subprocess.run([sys.executable, "-B", str(ROOT / "Assets/Vehicles/Surface/dress.py"), "stern", "--check"], check=True)
