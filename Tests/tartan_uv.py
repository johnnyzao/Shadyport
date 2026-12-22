"""Validate the FVC2 files of the hatchback that the Unreal fleet loader reads. Shares the readers and the tyre test of the SUV."""
import argparse
import subprocess
import sys
from pathlib import Path

import numpy as np

import auroch_uv as shared

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools/Atelier/CarBody"))
from fvc import plain  # noqa: E402

WHEELS, DOORS = shared.WHEELS, shared.DOORS
PIVOTS = {"Body": (0, 0, 0), "Roda_DE": (127.9, -76.9, 32), "Roda_DD": (127.9, 76.9, 32), "Roda_TE": (-134.6, -75.8, 32), "Roda_TD": (-134.6, 75.8, 32),
          "Hood": (103, 0, 93), "Front-1": (82, -84, 70), "Front1": (82, 84, 70), "Rear-1": (-27, -86, 70), "Rear1": (-27, 86, 70), "Boot": (-152, 0, 133)}


def level(folder, lod):
    suffix = f"LOD{lod}" if lod else ""
    main, bay = (shared.read_fvc(folder / f"{name}{suffix}.fvc") for name in ("tartan", "tartanBay"))
    assert tuple(main) == shared.MAIN, tuple(main)
    assert tuple(bay) == shared.BAY, tuple(bay)
    for name, pivot in PIVOTS.items():
        np.testing.assert_allclose(main[name].pivot, pivot, atol=.01, err_msg=name)
    points = np.vstack([rows[:, :3] + part.pivot for part in main.values() for rows in part.sections.values()])
    size = np.ptp(points, axis=0)
    assert abs(size[0] - 426.8) < 3 and abs(size[1] - 202.7) < 3 and abs(size[2] - 145) < 6, size
    assert abs(points[:, 2].min()) < .3, points[:, 2].min()
    for name in WHEELS:
        sections = main[name].sections
        radius = lambda key: np.hypot(sections[key][:, 0], sections[key][:, 2]).max()
        assert abs(radius("rubber") - 32) < .3 and radius("rim") + .5 < radius("rubber"), name
        ring = np.hypot(sections["rubber"][:, 0], sections["rubber"][:, 2])
        assert np.ptp(ring[ring > 31.9]) < .1, (name, "tyre is not round")
    for name in ("Body", *DOORS, "Boot"):
        assert "window" in main[name].sections, (name, "missing glass")
        assert len(main[name].sections) <= 40, name
    wheel = main["Body"].sections["Bay272A30"]
    assert wheel[:, 1].max() < -14, "steering wheel is not on the driver side"
    np.testing.assert_allclose((wheel[:, 1:3].min(0) + wheel[:, 1:3].max(0)) / 2, (-35, 97), atol=2.5)
    count = sum(part.count() for part in (*main.values(), *bay.values()))
    print(f"LOD{lod}: {count} triangles, size {size.round(1)}")
    shared.check_tyre_clearance(main, bay, lod)
    return count, {(g, k): p for g, group in (("main", main), ("bay", bay)) for k, p in group.items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fleet", type=Path, default=plain("tartan"), help="undressed files; the game files are checked against the installed ones")
    folder = parser.parse_args().fleet
    count, parts = level(folder, 0)
    assert 35_000 <= count <= 75_000, count
    for lod in (1, 2):
        fewer, lower = level(folder, lod)
        assert 0 < fewer < count, (lod, fewer, count)
        for key, part in parts.items():
            np.testing.assert_allclose(lower[key].pivot, part.pivot, atol=.01, err_msg=str(key))
            assert not lower[key].sections.keys() - part.sections.keys(), (lod, key)
        count = fewer
    if folder == plain("tartan"):  # the installed game files are these with shared surfaces
        subprocess.run([sys.executable, "-B", str(ROOT / "Assets/Vehicles/Surface/dress.py"), "tartan", "--check"], check=True)
    print("TARTAN_FVC PASS")


if __name__ == "__main__":
    main()
