"""Validate the nine-part FVC2 files of the Rennard: parts, pivots, round tyres, panes, tyre and boot clearance.

python -B Tests/rennard_uv.py [--fleet FOLDER]
"""
import argparse
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = next(p for p in Path(__file__).resolve().parents if (p / "Tests/auroch_uv.py").exists())
sys.path.insert(0, str(ROOT / "Tests"))
sys.path.insert(0, str(ROOT / "Tools/Atelier/CarBody"))
import auroch_uv as shared  # noqa: E402
from fvc import plain, read  # noqa: E402

DOORS = ("Front-1", "Front1")
MAIN = ("Body", *shared.WHEELS, "Hood", *DOORS, "Boot")
PIVOTS = {"Body": (0, 0, 0), "Roda_DE": (122.2, -76.8, 34.35), "Roda_DD": (122.2, 76.8, 34.35), "Roda_TE": (-122.8, -77.2, 36.1), "Roda_TD": (-122.8, 77.2, 36.1),
          "Hood": (94, 0, 87), "Front-1": (69.6, -86, 56), "Front1": (69.6, 86, 56), "Boot": (-173.4, 0, 98.6)}


def triangles(part, keep=lambda slot: True):
    return np.vstack([r[:, :3].reshape(-1, 3, 3) + part.pivot for k, r in part.sections.items() if keep(k)]).astype(float)


def roof_map(main):
    """Highest point of the fixed skin over each centimetre, behind the doors."""
    p = np.vstack(list(shared.triangle_samples(triangles(main["Body"]), spacing=.7)))
    p = p[p[:, 2] > 60]
    top = np.full((480, 220), -1e9)
    i, j = np.floor(p[:, 0] + 230).astype(int), np.floor(p[:, 1] + 110).astype(int)
    np.maximum.at(top, (i, j), p[:, 2])
    return top


def boot_clearance(main):
    """The lid carries the wing: it must swing up without going through the rear window or the roof."""
    top = roof_map(main)
    lid = np.vstack(list(shared.triangle_samples(triangles(main["Boot"]), spacing=2.)))
    pivot = main["Boot"].pivot.astype(float)
    worst, where = 1e9, "any angle: nothing passes the hinge line"
    for angle in range(5, 71, 5):
        a = np.deg2rad(angle)
        d = lid - pivot
        q = np.c_[d[:, 0] * np.cos(a) + d[:, 2] * np.sin(a), d[:, 1], d[:, 2] * np.cos(a) - d[:, 0] * np.sin(a)] + pivot
        q = q[(q[:, 0] > -172.4) & (q[:, 0] < 40)]  # past the hinge line, where the front edge of the lid only dips into its own gap
        if len(q):
            i, j = np.floor(q[:, 0] + 230).astype(int), np.floor(q[:, 1] + 110).astype(int)
            gap = q[:, 2] - top[i, j]
            if gap.min() < worst:
                worst, where = gap.min(), (angle, q[gap.argmin()].round(1).tolist())
    print("boot clearance", "none needed," if worst == 1e9 else f"{worst:.1f} cm at", where)
    return worst


QUARTER = 109.4  # the limit of DrawnCar in ShadyportFleetMeshes.cpp


def panes(folder):
    """The game tells the glass beside the back seat from the rear window by |Y| + Z/2 of each face. A coarser level may not move a face across, or half a window breaks alone."""
    for lod in range(4):
        body = dict(read(folder / f"rennard{f'LOD{lod}' if lod else ''}.fvc")["Body"][1])
        p = body["window"][:, :3].reshape(-1, 3, 3).astype(float)
        c = p.mean(1)
        reach = abs(c[:, 1]) + c[:, 2] / 2
        behind = c[:, 0] <= 0
        # where each pane really is, without the limit: the rear window lies on the roof, the others stand on the flank
        flank = behind & (abs(p[..., 1]).min(1) > 52.5)
        rear = behind & ~flank
        assert (~behind).any() and rear.any() and all((flank & (np.sign(c[:, 1]) == s)).any() for s in (-1, 1)), (lod, "a pane is missing")
        # no face may join two panes, and every pane keeps its size. In LOD3, used from about 70 m, the frame covers part of the small window
        assert p[~behind][..., 0].min() > 0 and abs(p[rear][..., 1]).max() < 52.5, (lod, "a face joins two panes")
        assert reach[flank].min() > QUARTER > reach[rear].max(), (lod, reach[flank].min(), reach[rear].max())
        area = [np.linalg.norm(np.cross(p[k][:, 1] - p[k][:, 0], p[k][:, 2] - p[k][:, 0]), axis=1).sum() / 2 for k in (~behind, rear, flank)]
        whole = area if not lod else whole
        assert all(abs(a / b - 1) < (.06, .06, .15, .5)[lod] for a, b in zip(area, whole)), (lod, area, whole)
        print(f"panes LOD{lod}: rear window up to {reach[rear].max():.1f}, side glass from {reach[flank].min():.1f} cm, limit {QUARTER}")


def level(folder, lod):
    suffix = f"LOD{lod}" if lod else ""
    main, bay = (shared.read_fvc(folder / f"{name}{suffix}.fvc") for name in ("rennard", "rennardBay"))
    assert tuple(main) == MAIN, tuple(main)
    assert tuple(bay) == shared.BAY, tuple(bay)
    for name, pivot in PIVOTS.items():
        np.testing.assert_allclose(main[name].pivot, pivot, atol=.06, err_msg=name)
    points = np.vstack([triangles(p).reshape(-1, 3) for p in main.values()])
    assert abs(points[:, 2].min()) < .3, points[:, 2].min()
    for name in shared.WHEELS:
        rows = main[name].sections["rubber"]
        ring = np.hypot(rows[:, 0], rows[:, 2])
        radius = PIVOTS[name][2]
        assert abs(ring.max() - radius) < .3 and np.ptp(ring[ring > radius - .15]) < .15, (name, "tyre is not round")
    for name in ("Body", *DOORS):
        assert "window" in main[name].sections, (name, "missing glass")
    for name, part in main.items():
        assert len(part.sections) <= 40, name
    wheel = main["Body"].sections["Bay272A30"]
    assert wheel[:, 1].max() < -14, "steering wheel is not on the driver side"
    np.testing.assert_allclose((wheel[:, 1:3].min(0) + wheel[:, 1:3].max(0)) / 2, (-34.5, 84.0), atol=2.5)
    count = sum(p.count() for p in (*main.values(), *bay.values()))
    print(f"LOD{lod}: {count} triangles, size {np.ptp(points, axis=0).round(1)}")
    shared.check_tyre_clearance(main, bay, lod)
    return count, main, {(g, k): p for g, group in (("main", main), ("bay", bay)) for k, p in group.items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fleet", type=Path, default=plain("rennard"), help="undressed files; the game files are checked against the installed ones")
    folder = parser.parse_args().fleet
    count, near, parts = level(folder, 0)
    assert 35_000 <= count <= 75_000, count
    clearance = boot_clearance(near)
    for lod, (low, high) in ((1, (20_000, 45_000)), (2, (10_000, 30_000))):
        fewer, _, lower = level(folder, lod)
        assert low <= fewer <= high and fewer < count, (lod, fewer, count)
        for key, part in parts.items():
            np.testing.assert_allclose(lower[key].pivot, part.pivot, atol=.01, err_msg=str(key))
            assert not lower[key].sections.keys() - part.sections.keys(), (lod, key)
        count = fewer
    assert clearance > .5, "the boot lid or its wing goes through the fixed skin"
    panes(folder)
    if folder == plain("rennard"):  # the installed game files are a light version of these with their own texture
        panes(ROOT / "Content/Shadyport/Fleet")
        subprocess.run([sys.executable, "-B", str(ROOT / "Tests/car_light.py"), "rennard"], check=True)
    print("RENNARD_FVC PASS")


if __name__ == "__main__":
    main()
