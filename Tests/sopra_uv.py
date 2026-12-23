"""Validate the nine-part FVC2 files of the Sopra: parts, pivots, round tyres, panes, tyre and boot clearance.

python -B Tests/sopra_uv.py [--fleet FOLDER]
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = next(p for p in Path(__file__).resolve().parents if (p / "Tests/auroch_uv.py").exists())
sys.path.insert(0, str(ROOT / "Tests"))
sys.path.insert(0, str(ROOT / "Tools/Atelier/CarBody"))
import auroch_uv as shared  # noqa: E402
from fvc import plain as undressed, read  # noqa: E402

DOORS = ("Front-1", "Front1")
MAIN = ("Body", *shared.WHEELS, "Hood", *DOORS, "Boot")
PIVOTS = {"Body": (0, 0, 0), "Roda_DE": (130.5, -76, 31.8), "Roda_DD": (130.5, 76, 31.8), "Roda_TE": (-124.5, -76, 31.8), "Roda_TD": (-124.5, 76, 31.8),
          "Hood": (83.6, 0, 87), "Front-1": (66.2, -85.5, 58), "Front1": (66.2, 85.5, 58), "Boot": (-79, 0, 122)}


def triangles(part, keep=lambda slot: True):
    return np.vstack([r[:, :3].reshape(-1, 3, 3) + part.pivot for k, r in part.sections.items() if keep(k)]).astype(float)


def roof_map(main):
    """Highest point of the fixed skin over each centimetre, behind the doors."""
    p = np.vstack(list(shared.triangle_samples(triangles(main["Body"]), spacing=.7)))
    p = p[p[:, 2] > 60]
    top = np.full((420, 200), -1e9)
    i, j = np.floor(p[:, 0] + 160).astype(int), np.floor(p[:, 1] + 100).astype(int)
    np.maximum.at(top, (i, j), p[:, 2])
    return top


def boot_clearance(main):
    """The lid carries the wing: it must swing up without going through the rear window or the roof."""
    top = roof_map(main)
    lid = np.vstack(list(shared.triangle_samples(triangles(main["Boot"]), spacing=2.)))
    pivot = main["Boot"].pivot.astype(float)
    worst, where = 1e9, "any angle: nothing passes the hinge line"
    for angle in range(5, 56, 5):
        a = np.deg2rad(angle)
        d = lid - pivot
        q = np.c_[d[:, 0] * np.cos(a) + d[:, 2] * np.sin(a), d[:, 1], d[:, 2] * np.cos(a) - d[:, 0] * np.sin(a)] + pivot
        q = q[(q[:, 0] > -80.2) & (q[:, 0] < 40)]  # past the hinge line, where the front edge of the lid only dips into its own gap
        if len(q):
            i, j = np.floor(q[:, 0] + 160).astype(int), np.floor(q[:, 1] + 100).astype(int)
            gap = q[:, 2] - top[i, j]
            if gap.min() < worst:
                worst, where = gap.min(), (angle, q[gap.argmin()].round(1).tolist())
    print("boot clearance", "none needed," if worst == 1e9 else f"{worst:.1f} cm at", where)
    return worst


def level(folder, lod):
    suffix = f"LOD{lod}" if lod else ""
    main, bay = (shared.read_fvc(folder / f"{name}{suffix}.fvc") for name in ("sopra", "sopraBay"))
    assert tuple(main) == MAIN, tuple(main)
    assert tuple(bay) == shared.BAY, tuple(bay)
    for name, pivot in PIVOTS.items():
        np.testing.assert_allclose(main[name].pivot, pivot, atol=.06, err_msg=name)
    points = np.vstack([triangles(p).reshape(-1, 3) for p in main.values()])
    assert abs(points[:, 2].min()) < .3, points[:, 2].min()
    for name in shared.WHEELS:
        rows = main[name].sections["rubber"]
        ring = np.hypot(rows[:, 0], rows[:, 2])
        assert abs(ring.max() - 31.8) < .3 and np.ptp(ring[ring > 31.65]) < .15, (name, "tyre is not round")
    for name in ("Body", *DOORS):
        assert "window" in main[name].sections, (name, "missing glass")
    for name, part in main.items():
        assert len(part.sections) <= 40, name
    wheel = main["Body"].sections["Bay272A30"]
    assert wheel[:, 1].max() < -14, "steering wheel is not on the driver side"
    np.testing.assert_allclose((wheel[:, 1:3].min(0) + wheel[:, 1:3].max(0)) / 2, (-34.5, 84.5), atol=2.5)
    count = sum(p.count() for p in (*main.values(), *bay.values()))
    print(f"LOD{lod}: {count} triangles, size {np.ptp(points, axis=0).round(1)}")
    shared.check_tyre_clearance(main, bay, lod)
    return count, main, {(g, k): p for g, group in (("main", main), ("bay", bay)) for k, p in group.items()}


def check_panes(folder):
    """The game tells the glass beside the back seat from the rear window and the windscreen by where each face lies (FleetPane): every level must agree."""
    source = (ROOT / "Source/Shadyport/Visuals/Vehicles/ShadyportFleetMeshes.cpp").read_text(encoding="utf-8")
    limit = float(re.search(r'{"sopra",2,([\d.]+)f}', source)[1])
    for level_ in ("", "LOD1", "LOD2", "LOD3"):
        main_ = read(folder / f"sopra{level_}.fvc")
        pivot, sections = main_["Body"]
        c = np.vstack([v[:, :3].reshape(-1, 3, 3) + pivot for slot, v in sections if slot == "window"]).mean(1)
        front, side = c[c[:, 0] > 0], c[c[:, 0] <= 0]
        reach = abs(side[:, 1]) + side[:, 2] / 2
        assert len(front) and front[:, 0].min() > 5, (level_, "windscreen")
        assert {-1, 1} == set(np.sign(side[:, 1])) and reach.min() > limit + .3, (level_, "glass beside the back seat", reach.min(), limit)
        for name in ("Boot", *DOORS):
            assert "window" in dict(main_[name][1]), (level_, name)
        print(f"{level_ or 'LOD0'}: {len(front)} faces of windscreen, {len(side)} beside the back seat, {reach.min() - limit:.2f} cm clear of the limit")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fleet", type=Path, default=undressed("sopra"), help="undressed files; the game files are checked against the installed ones")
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
    check_panes(folder)
    if folder == undressed("sopra"):  # the installed game files are a light version of these with their own texture
        check_panes(ROOT / "Content/Shadyport/Fleet")
        subprocess.run([sys.executable, "-B", str(ROOT / "Tests/car_light.py"), "sopra"], check=True)
    print("SOPRA_FVC PASS")


if __name__ == "__main__":
    main()
