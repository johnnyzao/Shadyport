"""Make the light car the game draws from the full undressed one: hidden faces out, shared simplification, four levels.

Step 1 of 3, see game_car.py. Everything here works in car space, in game centimetres. A mesh is a dict of arrays:
p (n,3,3) corners, n (n,3,3) normals, uv (n,3,2), slot and part (n) as indices of the lists slots and parts.
"""
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
GLASS = ("window", "glass")


def join(meshes):
    return {k: np.concatenate([m[k] for m in meshes]) for k in meshes[0]}


def take(m, keep):
    return {k: v[keep] for k, v in m.items()}


def normals(p):
    n = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    return n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)


def outward(m):
    """Turn every face by its stored normal, as the game does when it loads, and drop faces without area."""
    f = np.cross(m["p"][:, 2] - m["p"][:, 0], m["p"][:, 1] - m["p"][:, 0])
    m = take(m, (f ** 2).sum(1) > 1e-6)
    f = np.cross(m["p"][:, 2] - m["p"][:, 0], m["p"][:, 1] - m["p"][:, 0])
    turn = (f * m["n"].sum(1)).sum(1) < 0
    for k in ("p", "n", "uv"):
        m[k][turn] = m[k][turn][:, [0, 2, 1]]
    return m


def mirrored(m):
    m = {k: v.copy() for k, v in m.items()}
    for k in ("p", "n"):
        m[k][..., 1] *= -1
        m[k] = m[k][:, [0, 2, 1]]
    m["uv"] = m["uv"][:, [0, 2, 1]]
    return m


def sphere(count):
    k = np.arange(count) + .5
    z, a = 1 - 2 * k / count, np.pi * (1 + 5 ** .5) * k
    return np.c_[np.cos(a) * np.sqrt(1 - z * z), np.sin(a) * np.sqrt(1 - z * z), z]


def visible(m, solid, cell, count=96, near=.35):
    """Grid cells each face wins, seen from count directions all round. Glass hides nothing."""
    p, nf = m["p"], normals(m["p"])
    size = np.linalg.norm(p - np.roll(p, 1, 1), axis=2).max(1)
    steps = np.clip(np.ceil(size / (cell * .7)), 1, 80).astype(int)
    points, owner = [], []
    for s in np.unique(steps):
        i, j = np.array([(i, j) for i in range(s + 1) for j in range(s + 1 - i)]).T / s
        i, j = i * .94 + .02, j * .94 + .02
        pick = np.flatnonzero(steps == s)
        t = p[pick]
        q = t[:, None, 0] + i[None, :, None] * (t[:, 1] - t[:, 0])[:, None] + j[None, :, None] * (t[:, 2] - t[:, 0])[:, None]
        points.append(q.reshape(-1, 3))
        owner.append(np.repeat(pick, len(i)))
    points, owner = np.vstack(points).astype("f4"), np.concatenate(owner)

    def look(d):
        front = (nf @ d > .02)[owner]
        q, o = points[front], owner[front]
        u = np.cross((0, 0, 1.) if abs(d[2]) < .9 else (1., 0, 0), d)
        u /= np.linalg.norm(u)
        c = np.floor(np.stack((q @ u, q @ np.cross(d, u)), 1) / cell).astype(int)
        c -= c.min(0)
        key, depth = c[:, 0] * (c[:, 1].max() + 1) + c[:, 1], q @ d
        top, block = np.full(key.max() + 1, -1e9), solid[o]
        np.maximum.at(top, key[block], depth[block])
        hit = depth > top[key] - near
        pair = np.unique(o[hit].astype(np.int64) * len(top) + key[hit])
        return np.bincount(pair // len(top), minlength=len(p))
    with ThreadPoolExecutor(6) as pool:
        return sum(pool.map(look, sphere(count).astype("f4")))


def seen(m, slots, parts, cell, moving, count=96):
    """How well each face can be seen, in grid cells over all directions: what stays with every moving part away, which shows all that is seen closed, and each moving part on its own."""
    solid = ~np.isin(m["slot"], [slots.index(s) for s in GLASS if s in slots])
    groups = [np.isin(m["part"], [parts.index(g) for g in group if g in parts]) for group in moving]
    wins = np.zeros(len(m["p"]), int)
    for side in (~np.any(groups, 0), *groups) if groups else (np.ones(len(wins), bool),):
        if side.any():
            wins[side] = visible(take(m, side), solid[side], cell, count)
    return wins


def cull(m, slots, parts, cell, least, moving, count=96):
    return seen(m, slots, parts, cell, moving, count) >= least


def beside(m, keep):
    """The faces that are kept and those that share an edge with one of them, in the same sheet and finish."""
    ids = np.unique(m["p"].reshape(-1, 3).round(1), axis=0, return_inverse=True)[1].reshape(-1, 3)
    edges = np.stack([ids, np.roll(ids, -1, 1)], 2).reshape(-1, 2)
    edges = np.c_[np.sort(edges, 1), np.repeat(m["slot"], 3)]
    key = np.unique(edges, axis=0, return_inverse=True)[1].ravel()
    seen = np.zeros(key.max() + 1, bool)
    seen[key[np.repeat(keep, 3)]] = True
    return keep | seen[key].reshape(-1, 3).any(1)


def sheets(ids, f):
    """Number of the sheet each face belongs to. The two sides of a plate share their edges but are two sheets."""
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    n, big = len(ids), int(ids.max()) + 1
    a, b = ids[:, [0, 1, 2]].ravel().astype(np.int64), ids[:, [1, 2, 0]].ravel().astype(np.int64)
    own, order = np.repeat(np.arange(n), 3), np.argsort(b * big + a, kind="stable")
    back = (b * big + a)[order]
    at = np.searchsorted(back, a * big + b)
    ok = (at < len(back)) & (back[np.minimum(at, len(back) - 1)] == a * big + b)
    i, j = own[ok], own[order[at[ok]]]
    keep = (f[i] * f[j]).sum(1) > -.6
    return connected_components(coo_matrix((np.ones(keep.sum()), (i[keep], j[keep])), shape=(n, n)), directed=False)[1]


def crease(p, degrees):
    """Soft normals inside each sheet, hard where faces meet at more than the angle."""
    f = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])  # its length is the weight by area
    u = f / np.maximum(np.linalg.norm(f, axis=1, keepdims=True), 1e-12)
    ids = np.unique(p.reshape(-1, 3).round(2), axis=0, return_inverse=True)[1].ravel()
    order = np.argsort(ids, kind="stable")
    n, limit = np.zeros((len(ids), 3)), np.cos(np.radians(degrees))
    for c in np.split(order, np.flatnonzero(np.diff(ids[order])) + 1):
        near = u[c // 3] @ u[c // 3].T > limit
        n[c] = near @ f[c // 3]
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
    return n.reshape(-1, 3, 3)


def sink(m, pick, skin, depth):
    """Move a sheet that lies against the back of the skin away from it, so a coarser one cannot come through.
    Only corners with the skin right behind them move: rims and channels that show in the gaps stay."""
    from scipy.spatial import cKDTree
    p, q = m["p"][pick], m["p"][skin]
    f = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    ids = np.unique(p.reshape(-1, 3).round(2), axis=0, return_inverse=True)[1].reshape(-1, 3)
    key = np.unique(np.c_[ids.ravel(), np.repeat(sheets(ids, normals(p)), 3)], axis=0, return_inverse=True)[1].ravel()
    n = np.stack([np.bincount(key, np.repeat(f[:, k], 3)) for k in range(3)], 1)
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    at = np.zeros((len(n), 3))
    at[key] = p.reshape(-1, 3)
    k = 8
    i, j = np.array([(i, j) for i in range(k + 1) for j in range(k + 1 - i)]).T / k
    dots = (q[:, None, 0] + i[None, :, None] * (q[:, 1] - q[:, 0])[:, None] + j[None, :, None] * (q[:, 2] - q[:, 0])[:, None]).reshape(-1, 3)
    face = np.repeat(normals(q), len(i), 0)
    far, near = cKDTree(dots).query(at, distance_upper_bound=2.5)
    ok = np.isfinite(far)
    gap = np.where(ok, ((at - dots[np.minimum(near, len(dots) - 1)]) * n).sum(1), 9)
    ok &= (abs(gap) < 1.) & ((n * face[np.minimum(near, len(dots) - 1)]).sum(1) < -.8)
    move = np.maximum(0, depth - gap) * ok
    # in a thin plate the other side is close: stop before it, or the sheet comes out there
    far, near = cKDTree(dots).query(at, k=48, distance_upper_bound=2., workers=6)
    near = np.minimum(near, len(dots) - 1)
    away = dots[near] - at[:, None]
    ahead = (away * n[:, None]).sum(2)
    wall = np.isfinite(far) & (ahead > -.2) & (np.linalg.norm(away - ahead[..., None] * n[:, None], axis=2) < 1.) & ((face[near] * n[:, None]).sum(2) > .5)
    move = np.minimum(move, np.maximum(0, np.where(wall, ahead, 9).min(1) - .15))
    m["p"][pick] = p + move[key].reshape(-1, 3, 1) * n[key].reshape(-1, 3, 3)


def spread(p):
    """Points every 3 cm on the faces and whose they are: four of them say nothing about a long face that sticks out of a sheet."""
    steps = np.clip(np.ceil(np.linalg.norm(p - np.roll(p, 1, 1), axis=2).max(1) / 3), 3, 40).astype(int)
    at, owner = [], []
    for s in np.unique(steps):
        i, j = np.array([(i, j) for i in range(s + 1) for j in range(s + 1 - i)]).T / s
        i, j = i * .9 + .033, j * .9 + .033
        pick = np.flatnonzero(steps == s)
        t = p[pick]
        at.append((t[:, None, 0] + i[None, :, None] * (t[:, 1] - t[:, 0])[:, None] + j[None, :, None] * (t[:, 2] - t[:, 0])[:, None]).reshape(-1, 3))
        owner.append(np.repeat(pick, len(i)))
    if not len(at):
        return np.zeros((0, 3)), np.zeros(0, int)
    return np.vstack(at), np.concatenate(owner)


def boxed_in(p, q, room=6.):
    """Faces p shut inside a thin sheet: the back of a face of the skin q stands close in front of them. Nobody can see those."""
    from scipy.spatial import cKDTree
    k = 8
    i, j = np.array([(i, j) for i in range(k + 1) for j in range(k + 1 - i)]).T / k
    dots = (q[:, None, 0] + i[None, :, None] * (q[:, 1] - q[:, 0])[:, None] + j[None, :, None] * (q[:, 2] - q[:, 0])[:, None]).reshape(-1, 3)
    face = np.repeat(normals(q), len(i), 0)
    n = normals(p)
    at, owner = spread(p)
    far, near = cKDTree(dots).query(at, k=64, distance_upper_bound=room, workers=6)
    ok = np.isfinite(far)
    near = np.minimum(near, len(dots) - 1)
    way = n[owner][:, None]
    away = dots[near] - at[:, None]
    ahead = (away * way).sum(2)
    ok &= (ahead > -.3) & (np.linalg.norm(away - ahead[..., None] * way, axis=2) < 1.2) & ((face[near] * way).sum(2) > .8)
    return np.bincount(owner, ok.any(1), len(p)) >= .5 * np.bincount(owner, minlength=len(p))


def lies_on(p, q, room=1.2):
    """Faces p that lie on some face of q, looking the same way."""
    from scipy.spatial import cKDTree
    k = 12
    i, j = np.array([(i, j) for i in range(k + 1) for j in range(k + 1 - i)]).T / k
    dots = (q[:, None, 0] + i[None, :, None] * (q[:, 1] - q[:, 0])[:, None] + j[None, :, None] * (q[:, 2] - q[:, 0])[:, None]).reshape(-1, 3)
    far, near = cKDTree(dots).query(p.mean(1), k=16, distance_upper_bound=room * 3)
    near = np.minimum(near, len(dots) - 1)
    n = normals(q)[near // len(i)]
    flat = abs(((p.mean(1)[:, None] - dots[near]) * n).sum(2)) < room
    return (np.isfinite(far) & flat & ((n * normals(p)[:, None]).sum(2) > .8)).any(1)


def simplify(m, jobs, weights=(.5, .5, .5, 1.5, 1.5), loose=False):
    """Collapse edges with meshoptimizer. jobs: (mask, share of faces, error in cm, lock border, crease in degrees or None).
    Without a crease the normals stay: colour borders, UV seams and creases collapse on both sides at once, so nothing opens.
    With a crease the corners are welded first and get new normals, which goes much lower.
    loose lets it cross the borders of the texture pieces where that costs little, for the far levels."""
    ranges, index, points, place, base, first, kept, angles = [], [], [], [], 0, 0, [], []
    done = np.zeros(len(m["p"]), bool)
    for mask, share, error, lock, angle in jobs:
        ids = np.flatnonzero(mask & ~done)
        done[ids] = True
        if not len(ids) or share >= 1:
            kept.append(ids)
            continue
        p = m["p"][ids].round(2)
        extra = m["n"][ids].round(2).reshape(-1, 3)
        if angle:
            weld = np.unique(p.reshape(-1, 3), axis=0, return_inverse=True)[1].reshape(-1, 3)
            extra = np.zeros((len(ids) * 3, 3))
            extra[:, 0] = np.repeat(sheets(weld, normals(p)), 3)
        rows = np.concatenate([p.reshape(-1, 3), extra, m["uv"][ids].round(6).reshape(-1, 2),
                               np.repeat(m["slot"][ids], 3)[:, None], np.repeat(m["part"][ids], 3)[:, None]], 1)
        unique, back = np.unique(rows, axis=0, return_inverse=True)
        index.append(back.ravel() + base)
        points.append(unique)
        # sheets that touch stand a hair apart for the simplifier, or it would lock them together
        place.append(unique[:, :3] + (unique[:, 3:4] * .002 if angle else 0))
        ranges.append(dict(first=first, count=len(ids) * 3, target=max(1, int(len(ids) * share)), error=error, lock=bool(lock), soft=bool(angle), loose=loose))
        angles.append(angle)
        base += len(unique)
        first += len(ids) * 3
    kept.append(np.flatnonzero(~done))
    out = [take(m, np.concatenate(kept))]
    if ranges:
        rows = np.vstack(points)
        modules = next(p for p in (ROOT / "output").glob("*-body/node_modules/meshoptimizer"))
        with tempfile.TemporaryDirectory() as temp:
            np.concatenate(index).astype("<u4").tofile(f"{temp}/i.bin")
            np.vstack(place).astype("<f4").tofile(f"{temp}/p.bin")
            rows[:, 3:8].astype("<f4").tofile(f"{temp}/a.bin")
            Path(temp, "jobs.json").write_text(json.dumps(dict(jobs=ranges, weights=weights)))
            subprocess.run([shutil.which("node"), str(Path(__file__).with_name("simplify_light.mjs")), temp, str(modules.parent.parent)], check=True)
            f = np.fromfile(f"{temp}/o.bin", "<u4").reshape(-1, 3)
            sizes = json.loads(Path(temp, "sizes.json").read_text())
        at = 0
        for size, angle in zip(sizes, angles):
            r = rows[f[at:at + size // 3]]
            at += size // 3
            if len(r):
                out.append(dict(p=r[..., :3], n=crease(r[..., :3], angle) if angle else r[..., 3:6], uv=r[..., 6:8], slot=r[:, 0, 8].astype(int), part=r[:, 0, 9].astype(int)))
    m = join([{k: o[k] for k in ("p", "n", "uv", "slot", "part")} for o in out])
    f = normals(m["p"])
    bad = (m["n"] * f[:, None]).sum(2) < .05  # a collapse may leave a corner facing away: it takes the normal of its face
    m["n"][bad] = np.repeat(f[:, None], 3, 1)[bad]
    m["n"] /= np.maximum(np.linalg.norm(m["n"], axis=2, keepdims=True), 1e-9)
    return outward(m)


def twins(m, slots, parts):
    """Faces with a mirror image. Returns the ones on y<0, and the ones without an image."""
    other = np.array([parts.index(p.replace("-1", "1")) if p.endswith("-1") else i for i, p in enumerate(parts)])
    c = m["p"].mean(1).round(1)
    kind = np.minimum(m["part"], 1000)
    kind = np.array([min(i, other[i]) if other[i] != i else next((j for j in range(len(parts)) if other[j] == i), i) for i in range(len(parts))])[kind]
    side = lambda y: np.c_[c[:, 0] * 10, y * 10, c[:, 2] * 10, m["slot"], kind].round().astype(np.int64)
    pack = lambda a: a @ np.array([1, 10 ** 4, 10 ** 8, 10 ** 12, 10 ** 14], np.int64)
    a, b = pack(side(c[:, 1])), pack(side(-c[:, 1]))
    pair = np.isin(a, b) & (abs(c[:, 1]) > .05)
    return pair & (c[:, 1] < 0), ~pair
