"""Geometry test of the van: same parts in every level, tyre room, and doors that slide and swing without crossing the body.

python -B Tests/proxity_uv.py [--fleet FOLDER]      about half a minute, reads only
"""
import argparse
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path[:0] = [str(HERE), str(ROOT / "Tools/Atelier/CarBody/cars/proxity"), str(ROOT / "Tools/Atelier/CarBody")]
from fvc import plain  # noqa: E402
import motion  # noqa: E402
import auroch_uv as shared  # noqa: E402

MAIN = {"Body", *shared.WHEELS, "Hood", "Front-1", "Front1", "Rear-1", "Rear1", "Porta_TE", "Porta_TD"}
REACH = {"Front-1": (32, 1), "Porta_TE": (26, .3), "Porta_TD": (26, .3)}
STEPS = np.linspace(0, 1, 26)


def soup(part, skip=()):
    return np.vstack([v[:, :3].reshape(-1, 3, 3) for k, v in part.sections.items() if k not in skip]) + part.pivot


def moved(p, part, name, t):
    d, yaw = motion.at(name, t)
    a = np.radians(yaw)
    q = p - part.pivot
    # positive yaw turns +x towards +y
    return np.stack([q[..., 0] * np.cos(a) - q[..., 1] * np.sin(a), q[..., 0] * np.sin(a) + q[..., 1] * np.cos(a), q[..., 2]], -1) + part.pivot + d


def crossings(tri, seg, chunk=400):
    """How many segments (n,2,3) pass through triangles (m,3,3). Returns the points."""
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
    e = np.vstack([t[:, [0, 1]], t[:, [1, 2]], t[:, [2, 0]]])
    return e


def sweep(job):
    fleet, name, others, start = job
    parts = shared.read_fvc(Path(fleet) / "proxity.fvc")
    part = parts[name]
    mine = soup(part)
    still = np.vstack([soup(parts[n]) for n in others])
    worst = []
    for t in STEPS[STEPS >= start]:
        m = moved(mine, part, name, t)
        lo, hi = m.min((0, 1)) - .1, m.max((0, 1)) + .1
        near = still[((still.max(1) > lo) & (still.min(1) < hi)).all(1)]
        if len(near):
            c = np.vstack([crossings(near, edges(m)), crossings(m, edges(near))])
            if len(c):
                worst.append((round(float(t), 2), len(c), c.mean(0).round(0).tolist(), c.min(0).round(0).tolist(), c.max(0).round(0).tolist()))
    return name, worst


def level(job):
    fleet, n = job
    tail = f"LOD{n}" if n else ""
    main, bay = (shared.read_fvc(Path(fleet) / f"proxity{x}{tail}.fvc") for x in ("", "Bay"))
    return n, {k: p.pivot.tolist() for k, p in main.items()}, tuple(bay), sum(p.count() for p in (*main.values(), *bay.values())), max(len(p.sections) for p in main.values()), tyres(main, bay, n)


def tyres(main, bay, n):
    try:
        shared.check_tyre_clearance(main, bay, n)
    except AssertionError as e:
        return str(e)
    return ""


if __name__ == "__main__":
    a = argparse.ArgumentParser(description=__doc__)
    a.add_argument("--fleet", type=Path, default=plain("proxity"), help="undressed files; the game files are checked against the installed ones")
    fleet = str(a.parse_args().fleet)
    # The installed game files are the undressed ones with shared surfaces.
    dressed = subprocess.Popen([sys.executable, "-B", str(ROOT / "Assets/Vehicles/Surface/dress.py"), "proxity", "--check"]) if Path(fleet).resolve() == plain("proxity") else None
    rest = ["Body", *shared.WHEELS, "Hood"]
    jobs = [(fleet, "Rear-1", rest + ["Front-1", "Porta_TE"], .12), (fleet, "Rear1", rest + ["Front1", "Porta_TD"], .12), (fleet, "Porta_TE", rest, .1),
            (fleet, "Porta_TD", rest, .1), (fleet, "Front-1", rest + ["Rear-1"], .28)]
    failed = []
    with ProcessPoolExecutor(6) as pool:
        levels, doors = pool.map(level, [(fleet, n) for n in range(3)]), pool.map(sweep, jobs)
        first = None
        for n, pivots, bay, count, sections, tyre in levels:
            print(f"LOD{n}: {count} triangles, {len(pivots)} parts, most sections in a part {sections}")
            first = first or pivots
            if set(pivots) != MAIN or list(pivots) != list(first) or any(not np.allclose(pivots[k], first[k]) for k in first) or set(bay) != set(shared.BAY) or sections > 40 or count > 75000:
                failed.append(f"LOD{n} parts {pivots} {bay} against {first}")
            if tyre:
                failed.append(tyre)
        for name, worst in doors:
            # A hinged door turns its own edge inside the jamb beside the hinge, as on the accepted cars. Elsewhere it must be free.
            # REACH: how far from the hinge that may be, and the travel after which nothing may touch at all.
            if name in REACH:
                reach, end = REACH[name]
                x = first[name][0]
                worst = [w for w in worst if w[0] > end or max(abs(w[3][0] - x), abs(w[4][0] - x)) > reach or abs(w[2][1] - first[name][1]) > 24]
            print(name, "clear" if not worst else "TOUCHES")
            for w in worst:
                print("   travel, crossings, middle, from, to", *w)
            if worst:
                failed.append(name)
    if dressed and dressed.wait():
        failed.append("dress.py proxity --check")
    print("\n".join(["FAILED", *failed]) if failed else "all passed")
    sys.exit(bool(failed))
