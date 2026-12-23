"""Validate the nine-part FVC2 files of the Kouki: parts, pivots, round tyres, panes, tyre and boot clearance.

python -B Tests/kouki_uv.py [--fleet FOLDER]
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
PIVOTS = {"Body": (0, 0, 0), "Roda_DE": (129.2, -73.4, 31.6), "Roda_DD": (129.2, 73.4, 31.6), "Roda_TE": (-123.3, -73.4, 31.6), "Roda_TD": (-123.3, 73.4, 31.6),
          "Hood": (90.6, 0, 87), "Front-1": (74, -82.5, 60), "Front1": (74, 82.5, 60), "Boot": (-151.5, 0, 92.6)}


def triangles(part, keep=lambda slot: True):
    return np.vstack([r[:, :3].reshape(-1, 3, 3) + part.pivot for k, r in part.sections.items() if keep(k)]).astype(float)


def roof_map(main):
    """Highest point of the fixed skin over each centimetre, behind the doors."""
    p = np.vstack(list(shared.triangle_samples(triangles(main["Body"]), spacing=.7)))
    p = p[(p[:, 0] < -40) & (p[:, 2] > 60)]
    top = np.full((200, 200), -1e9)
    i, j = np.floor(p[:, 0] + 240).astype(int), np.floor(p[:, 1] + 100).astype(int)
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
        q = q[(q[:, 0] > -152.5) & (q[:, 0] < -41)]  # past the hinge line, where the front edge of the lid only dips into its own gap
        if len(q):
            i, j = np.floor(q[:, 0] + 240).astype(int), np.floor(q[:, 1] + 100).astype(int)
            gap = q[:, 2] - top[i, j]
            if gap.min() < worst:
                worst, where = gap.min(), (angle, q[gap.argmin()].round(1).tolist())
    print("boot clearance", "none needed," if worst == 1e9 else f"{worst:.1f} cm at", where)
    return worst


def level(folder, lod):
    suffix = f"LOD{lod}" if lod else ""
    main, bay = (shared.read_fvc(folder / f"{name}{suffix}.fvc") for name in ("kouki", "koukiBay"))
    assert tuple(main) == MAIN, tuple(main)
    assert tuple(bay) == shared.BAY, tuple(bay)
    for name, pivot in PIVOTS.items():
        np.testing.assert_allclose(main[name].pivot, pivot, atol=.06, err_msg=name)
    points = np.vstack([triangles(p).reshape(-1, 3) for p in main.values()])
    assert abs(points[:, 2].min()) < .3, points[:, 2].min()
    for name in shared.WHEELS:
        rows = main[name].sections["rubber"]
        ring = np.hypot(rows[:, 0], rows[:, 2])
        assert abs(ring.max() - 31.6) < .3 and np.ptp(ring[ring > 31.45]) < .15, (name, "tyre is not round")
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
    """The game tells the glass beside the back seat from the rear window by |y| + z / 2 (FleetPane, 117 cm). Every pane must fall whole on its side, in every level."""
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    for lod in ("", "LOD1", "LOD2", "LOD3"):
        p = next(v for k, v in read(folder / f"kouki{lod}.fvc")["Body"][1] if k == "window")[:, :3].reshape(-1, 3, 3).astype(float)
        ids = np.unique(p.reshape(-1, 3).round(1), axis=0, return_inverse=True)[1].ravel()
        k, size = np.repeat(np.arange(len(p)), 3), len(p) + ids.max() + 1
        pane = connected_components(coo_matrix((np.ones(len(ids)), (k, ids + len(p))), shape=(size, size)), directed=False)[1][:len(p)]
        c = p.mean(1)
        side = np.where(c[:, 0] > 0, 0, np.where(abs(c[:, 1]) + c[:, 2] / 2 > 117, np.sign(c[:, 1]) * 2, 1)).astype(int)  # screen 0, rear 1, quarters -2 and 2
        found, room = set(), 1e9
        for i in np.unique(pane):
            own = pane == i
            assert len(set(side[own])) == 1, (lod, "a pane on both sides of the limit", p[own].min((0, 1)), p[own].max((0, 1)))
            q = c[own]
            real = 0 if q[:, 0].min() > 0 else 1 if np.ptp(p[own][..., 1]) > 80 else int(np.sign(q[0, 1]) * 2)
            assert side[own][0] == real, (lod, "pane taken for another one", q.mean(0))
            found.add(real)
            if real:
                room = min(room, abs(abs(q[:, 1]) + q[:, 2] / 2 - 117).min())
        assert found == {-2, 0, 1, 2}, (lod, found)
        print(f"{lod or 'LOD0'}: four panes in the body, {room:.1f} cm from the limit")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fleet", type=Path, default=plain("kouki"), help="undressed files; the game files are checked against them")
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
    if folder == plain("kouki"):  # the installed game files are a light version of these with their own texture
        subprocess.run([sys.executable, "-B", str(ROOT / "Tests/car_light.py"), "kouki"], check=True)
        check_panes(ROOT / "Content/Shadyport/Fleet")
    print("KOUKI_FVC PASS")


if __name__ == "__main__":
    main()
