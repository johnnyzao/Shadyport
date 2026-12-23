"""Geometry test of the pickup: same parts in every level, tyre room, and lids that move like in the game without crossing the body.

python -B Tests/ironhorn_uv.py [--fleet FOLDER]      about a minute, reads only
"""
import argparse
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "Tests"), str(ROOT / "Tools/Atelier/CarBody")]
import auroch_uv as shared  # noqa: E402
from fvc import plain  # noqa: E402

MAIN = ("Body", *shared.WHEELS, "Hood", "Front-1", "Front1", "Rear-1", "Rear1", "Boot")
STEPS = np.linspace(0, 1, 23)
# part: (axis, angle in degrees when open). Doors yaw 60, bonnet and tailgate pitch as in MoveFleetParts
MOVES = {"Front-1": ("yaw", 60), "Rear-1": ("yaw", 60), "Front1": ("yaw", -60), "Rear1": ("yaw", -60), "Hood": ("pitch", 55), "Boot": ("pitch", 89.4)}
# How far from its hinge a part may touch the body at each travel. The fold of a door turns inside the jamb beside the hinge:
# the distances are those of the accepted Tartan, measured the same way. Bonnet and tailgate may only touch at the hinge itself.
DOOR = ([0, .09, .14, .27, .45, .7, 1], [110, 110, 56, 31, 19, 14, 14])
REACH = {"Hood": ([0, .05, .14, 1], [60, 50, 25, 16]), "Boot": ([0, 1], [6.5, 6.5])}


def soup(part, skip=()):
    return np.vstack([v[:, :3].reshape(-1, 3, 3) for k, v in part.sections.items() if k not in skip]) + part.pivot


def turn(p, name, t):
    axis, full = MOVES[name]
    a = np.radians(full * t)
    x, y, z = p[..., 0], p[..., 1], p[..., 2]
    if axis == "yaw":  # left doors: the rear edge goes outwards, towards -y
        return np.stack([x * np.cos(a) - y * np.sin(a), x * np.sin(a) + y * np.cos(a), z], -1)
    return np.stack([x * np.cos(a) - z * np.sin(a), y, x * np.sin(a) + z * np.cos(a)], -1)


def crossings(tri, seg, chunk=400):
    """Points where segments (n,2,3) pass through triangles (m,3,3)."""
    o = []
    lo, hi = tri.min(1), tri.max(1)
    for i in range(0, len(seg), chunk):
        s = seg[i:i + chunk]
        a, b = np.nonzero((s.min(1)[:, None] <= hi[None]).all(2) & (s.max(1)[:, None] >= lo[None]).all(2))
        if not len(a):
            continue
        p, d = s[a, 0], s[a, 1] - s[a, 0]
        v0 = tri[b, 0]
        e1, e2 = tri[b, 1] - v0, tri[b, 2] - v0
        h = np.cross(d, e2)
        det = (e1 * h).sum(1)
        ok = abs(det) > 1e-9
        f = np.where(ok, 1 / np.where(ok, det, 1), 0)
        w = p - v0
        u = f * (w * h).sum(1)
        q = np.cross(w, e1)
        v = f * (d * q).sum(1)
        t = f * (e2 * q).sum(1)
        k = ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t >= 0) & (t <= 1)
        o.append(p[k] + d[k] * t[k, None])
    return np.vstack(o) if o else np.zeros((0, 3))


def edges(t):
    return np.vstack([t[:, [0, 1]], t[:, [1, 2]], t[:, [2, 0]]])


def sweep(job):
    fleet, name = job
    parts = shared.read_fvc(Path(fleet) / "ironhorn.fvc")
    bay = shared.read_fvc(Path(fleet) / "ironhornBay.fvc")
    part = parts[name]
    mine = soup(part, ("Bay6A6E74",)) - part.pivot  # the tailgate cables hang from the posts
    still = np.vstack([soup(parts[n]) for n in ("Body", *shared.WHEELS)] + [soup(bay["Body"])])
    out = []
    for t in STEPS[1:]:
        m = turn(mine, name, t) + part.pivot
        lo, hi = m.min((0, 1)) - .1, m.max((0, 1)) + .1
        near = still[((still.max(1) > lo) & (still.min(1) < hi)).all(1)]
        if not len(near):
            continue
        c = np.vstack([crossings(near, edges(m)), crossings(m, edges(near))])
        d = abs(c[:, 0] - part.pivot[0])
        c = c[d > np.interp(t, *REACH.get(name, DOOR))]
        if len(c):
            out.append((round(float(t), 2), len(c), c.mean(0).round(0).tolist(), c.min(0).round(0).tolist(), c.max(0).round(0).tolist()))
    return name, out


def level(job):
    fleet, n = job
    tail = f"LOD{n}" if n else ""
    main, bay = (shared.read_fvc(Path(fleet) / f"ironhorn{x}{tail}.fvc") for x in ("", "Bay"))
    try:
        shared.check_tyre_clearance(main, bay, n)
        tyre = ""
    except AssertionError as e:
        tyre = str(e)
    # ShadyportTyreMeshes::Shape: all but rubber and gasket is rim, and it has to end 1 cm under the tread or the car does not load.
    far = lambda v: float(np.hypot(v[:, 0], v[:, 2]).max())
    for k in shared.WHEELS:
        rim = max(far(v) for slot, v in main[k].sections.items() if slot not in ("rubber", "gasket"))
        if far(main[k].sections["rubber"]) <= rim + 1:
            tyre += f" {k} rim {rim:.1f} reaches the tread"
    glass = {k: "window" in p.sections for k, p in main.items()}
    return n, {k: p.pivot.tolist() for k, p in main.items()}, tuple(bay), sum(p.count() for p in (*main.values(), *bay.values())), max(len(p.sections) for p in main.values()), tyre, glass


if __name__ == "__main__":
    a = argparse.ArgumentParser(description=__doc__)
    a.add_argument("--fleet", type=Path, default=plain("ironhorn"), help="undressed files; the game files are then checked against them")
    fleet = str(a.parse_args().fleet)
    failed = []
    with ProcessPoolExecutor(6) as pool:
        levels, doors = pool.map(level, [(fleet, n) for n in range(3)]), pool.map(sweep, [(fleet, n) for n in MOVES])
        first = None
        for n, pivots, bay, count, sections, tyre, glass in levels:
            print(f"LOD{n}: {count} triangles, {len(pivots)} parts, most sections in a part {sections}, tyres {'free' if not tyre else 'TOUCH'}")
            first = first or pivots
            if tuple(pivots) != MAIN or any(not np.allclose(pivots[k], first[k]) for k in first) or bay != shared.BAY or sections > 40 or count > 75000:
                failed.append(f"LOD{n} parts {pivots} {bay}")
            if not all(glass[k] for k in ("Body", "Front-1", "Front1", "Rear-1", "Rear1")):
                failed.append(f"LOD{n} glass {glass}")
            if tyre:
                failed.append(tyre)
        for name, worst in doors:
            print(name, "clear" if not worst else "TOUCHES")
            for w in worst:
                print("   travel, crossings, middle, from, to", *w)
            if worst:
                failed.append(name)
    # The installed game files are a light version of these with their own texture.
    if Path(fleet) == plain("ironhorn") and subprocess.run([sys.executable, "-B", str(ROOT / "Tests/car_light.py"), "ironhorn"]).returncode:
        failed.append("the light game files")
    print("\n".join(["FAILED", *failed]) if failed else "all passed")
    sys.exit(bool(failed))
