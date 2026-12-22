"""Make the far level (LOD3) of drawn cars from their LOD2 files.

python -B Tools/Atelier/CarBody/far.py [car ...] [--fleet FOLDER] [--out FOLDER]

Keeps only what can be seen from outside, through the glass included, then simplifies each colour on its own.
Run it again after any change to a car's LOD2. Needs NumPy, Node and meshoptimizer in output/<car>-body.
"""
import argparse
from concurrent.futures import ProcessPoolExecutor
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE))
from fvc import read, write

CARS = "auroch tartan stern nightline kouki sopra rennard proxity ironhorn".split()
CELL, SEEN = 2., 4  # visibility grid in cm, and cells a face must win
ERROR = 1.2  # cm a simplified surface may move. Above this the panel gaps open and thin wings vanish.
SMALL = 12  # faces: loose pieces up to this, such as plates and letters, stay as they are. The simplifier would erase them.
LOOSE = 5.  # cm: separate pieces smaller than this are dropped
SHARE = {"wheel": .1, "bay": .12, "part": .12}


def directions():
    out = [(0, 0, 1)]
    for lift, count in ((8, 24), (30, 16), (60, 8)):
        for k in range(count):
            a, e = 2 * np.pi * (k + .5) / count, np.radians(lift)
            out.append((np.cos(a) * np.cos(e), np.sin(a) * np.cos(e), np.sin(e)))
    return np.array(out)


def seen(tri, normal, solid):
    """Count of grid cells each triangle wins from any side. Glass hides nothing."""
    size = np.linalg.norm(tri - np.roll(tri, 1, 1), axis=2).max(1)
    steps = np.clip(np.ceil(size / (CELL * .7)), 1, 60).astype(int)
    points, owner = [], []
    for n in np.unique(steps):
        i, j = np.array([(i, j) for i in range(n + 1) for j in range(n + 1 - i)]).T / n
        pick = np.flatnonzero(steps == n)
        t = tri[pick]
        # Pull samples slightly inside, so a neighbour's edge is not credited to this face.
        i, j = i * .94 + .02, j * .94 + .02
        q = t[:, None, 0] + i[None, :, None] * (t[:, 1] - t[:, 0])[:, None] + j[None, :, None] * (t[:, 2] - t[:, 0])[:, None]
        points.append(q.reshape(-1, 3))
        owner.append(np.repeat(pick, len(i)))
    points, owner = np.vstack(points), np.concatenate(owner)
    wins = np.zeros(len(tri), int)
    for d in directions():
        front = (normal @ d > .02)[owner]
        p, o = points[front], owner[front]
        u = np.cross((0, 0, 1.) if abs(d[2]) < .9 else (1., 0, 0), d)
        u /= np.linalg.norm(u)
        cell = np.floor(np.stack((p @ u, p @ np.cross(d, u)), 1) / CELL).astype(int)
        cell -= cell.min(0)
        key, depth = cell[:, 0] * (cell[:, 1].max() + 1) + cell[:, 1], p @ d
        top = np.full(key.max() + 1, -1e9)
        blocks = solid[o]
        np.maximum.at(top, key[blocks], depth[blocks])
        hit = depth > top[key] - .8
        pairs = np.unique(np.stack((o[hit], key[hit]), 1), axis=0)
        wins += np.bincount(pairs[:, 0], minlength=len(tri))
    return wins


def make(job):
    car, fleet, out, error, enough = job
    modules = next((p for p in (ROOT / "output").glob("*-body/node_modules/meshoptimizer")), None)
    if not modules:
        raise SystemExit("meshoptimizer missing: run build.py for any car first")
    totals = []
    for name in (car, car + "Bay"):
        parts = read(fleet / f"{name}LOD2.fvc")
        tri, label = [], []
        for part, (pivot, sections) in parts.items():
            for slot, v in sections:
                tri.append(v.reshape(-1, 3, 8))
                label += [(part, slot)] * (len(v) // 3)
        tri = np.vstack(tri).astype(float)
        labels = list(dict.fromkeys(label))
        ids = np.array([labels.index(k) for k in label])
        pivots = np.array([parts[p][0] for p, _ in label])
        world = tri[:, :, :3] + pivots[:, None]
        normal = tri[:, :, 3:6].sum(1)
        normal /= np.maximum(np.linalg.norm(normal, axis=1, keepdims=True), 1e-9)
        solid = np.array([s not in ("window", "glass") for _, s in label])
        part_of = np.array([p for p, _ in label])
        keep = seen(world, normal, solid) >= enough
        for part in parts:  # doors, bonnet and boot are also seen open
            if part != "Body" and not part.startswith("Roda_"):
                own = part_of == part
                keep[own] |= seen(world[own], normal[own], solid[own]) >= enough
        for k in range(len(labels)):  # the game expects every part, and tyres need rim and rubber
            own = ids == k
            if not keep[own].any() and (labels[k][0].startswith("Roda_") or len(parts[labels[k][0]][1]) == 1):
                keep[own] = True
        jobs, index, points, corners, base, made = [], [], [], [], 0, {p: [] for p in parts}
        for k, (part, slot) in enumerate(labels):
            v = tri[(ids == k) & keep].reshape(-1, 8)
            if not len(v):
                continue
            unique, back = np.unique(np.round(v[:, :3], 2), axis=0, return_inverse=True)
            back = back.reshape(-1, 3)
            # Drop loose crumbs here. The simplifier would also prune thin blades.
            link = coo_matrix((np.ones(len(back) * 2), (back[:, [0, 1]].ravel(), back[:, [1, 2]].ravel())), shape=(len(unique),) * 2)
            _, piece = connected_components(link, directed=False)
            low, high = np.full((piece.max() + 1, 3), 1e9), np.full((piece.max() + 1, 3), -1e9)
            np.minimum.at(low, piece, unique)
            np.maximum.at(high, piece, unique)
            large = (np.linalg.norm(high - low, axis=1) >= LOOSE)[piece[back[:, 0]]]
            good = (back[:, 0] != back[:, 1]) & (back[:, 1] != back[:, 2]) & (back[:, 0] != back[:, 2]) & (large if large.any() else True)
            whole = (np.bincount(piece[back[:, 0]], minlength=len(low)) <= SMALL)[piece[back[:, 0]]]
            if (good & whole).any():
                made[part].append((slot, v.reshape(-1, 3, 8)[good & whole].astype("<f4").reshape(-1, 8)))
            good &= ~whole
            if not good.any():
                continue
            back, n = back[good], v[:, 3:6].reshape(-1, 3, 3)[good]
            kind = "wheel" if part.startswith("Roda_") else "bay" if name != car else "part"
            jobs.append(dict(first=sum(map(len, index)) * 3, count=len(back) * 3, target=max(2, int(len(back) * SHARE[kind])), error=error))
            index.append(back + base)
            corners.append((part, slot, back + base, n))
            points.append(unique)
            base += len(unique)
        if not jobs:
            index, points = [np.empty((0, 3))], [np.empty((0, 3))]
        with tempfile.TemporaryDirectory() as temp:
            np.vstack(index).astype("<u4").tofile(f"{temp}/i.bin")
            np.vstack(points).astype("<f4").tofile(f"{temp}/p.bin")
            Path(temp, "far.json").write_text(json.dumps(jobs))
            subprocess.run([shutil.which("node"), str(HERE / "simplify_far.mjs"), temp, str(modules.parent.parent)], check=True)
            result = np.fromfile(f"{temp}/o.bin", "<u4").reshape(-1, 3)
            sizes = json.loads(Path(temp, "sizes.json").read_text())
        cloud, at = np.vstack(points), 0
        for (part, slot, old, n), size in zip(corners, sizes):
            faces = result[at // 3:(at + size) // 3]
            at += size
            if not len(faces):
                if made[part] and slot != "rubber":
                    continue
                faces = old[:2]
            # Each corner takes the original normal that best suits its new face.
            order = np.argsort(old.ravel(), kind="stable")
            vertex, start = np.unique(old.ravel()[order], return_index=True)
            flat = n.reshape(-1, 3)[order]
            stop = np.append(start[1:], len(flat))
            p = cloud[faces]
            face = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
            face /= np.maximum(np.linalg.norm(face, axis=1, keepdims=True), 1e-9)
            data = np.full((len(faces), 3, 8), -1, "<f4")
            data[:, :, :3] = p
            for f in range(len(faces)):
                for c in range(3):
                    a = np.searchsorted(vertex, faces[f, c])
                    choice = flat[start[a]:stop[a]]
                    data[f, c, 3:6] = choice[(choice @ face[f]).argmax()]
            made[part].append((slot, data.reshape(-1, 8)))
        for part, rows in made.items():  # one section per colour
            made[part] = [(s, np.vstack([v for k, v in rows if k == s])) for s in dict.fromkeys(k for k, _ in rows)]
        final = {p: (parts[p][0], made[p]) for p in parts}
        assert all(q for _, q in final.values()), [p for p, (_, q) in final.items() if not q]
        write(out / f"{name}LOD3.fvc", final)
        totals.append(sum(len(v) // 3 for _, q in final.values() for _, v in q))
        totals.append({p: sum(len(v) // 3 for _, v in q) for p, (_, q) in final.items()})
    return car, totals


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("cars", nargs="*", default=CARS)
    a.add_argument("--fleet", type=Path, default=ROOT / "Content/Shadyport/Fleet")
    a.add_argument("--out", type=Path)
    a.add_argument("--error", type=float, default=ERROR)
    a.add_argument("--seen", type=int, default=SEEN)
    a = a.parse_args()
    out = a.out or a.fleet
    out.mkdir(parents=True, exist_ok=True)
    with ProcessPoolExecutor(6) as pool:
        for car, totals in pool.map(make, [(c, a.fleet, out, a.error, a.seen) for c in a.cars]):
            print(car, *totals)


if __name__ == "__main__":
    main()
