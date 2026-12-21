"""Check a car GLB before import. Usage: python check_car.py car.glb [--paint REGEX] [--json out.json]

Limits come from references/measurements.md. A pass does not certify the look: review it in Unreal.
"""
import argparse, json, re, sys
import numpy as np

LIMITS = {"duplicate_faces": 5, "nonmanifold_pct": 0.5, "sliver_pct": 10.0, "boundary_teeth_pct": 2.0, "triangles": 75000}


def measure(points, faces, material):
    """points (n,3), faces (m,3), material (m,) integer region per face. Scale independent."""
    points = np.asarray(points, float); faces = np.asarray(faces); material = np.asarray(material)
    size = np.ptp(points, axis=0).max()
    _, weld = np.unique(np.round(points / size / 2e-5).astype(np.int64), axis=0, return_inverse=True)
    w = weld.ravel()[faces]; t = points[faces] / size
    area2 = np.linalg.norm(np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), axis=1)
    bad = (area2 < 2e-10) | (w[:, 0] == w[:, 1]) | (w[:, 1] == w[:, 2]) | (w[:, 0] == w[:, 2])
    w, t, area2, mat = w[~bad], t[~bad], area2[~bad], material[~bad]
    longest = np.linalg.norm(t - np.roll(t, 1, 1), axis=2).max(1)
    # Same winding overlaps flicker. Opposite winding may be a deliberate two-sided sheet.
    start = w.argmin(1); same = np.stack([w[np.arange(len(w)), (start + i) % 3] for i in range(3)], 1)
    dup = len(w) - len(np.unique(same, axis=0))
    back = len(np.unique(same, axis=0)) - len(np.unique(np.sort(w, 1), axis=0))
    edges = np.sort(np.concatenate([w[:, [0, 1]], w[:, [1, 2]], w[:, [2, 0]]]), 1); owner = np.tile(np.arange(len(w)), 3)
    uniq, inv, count = np.unique(edges, axis=0, return_inverse=True, return_counts=True); inv = inv.ravel()
    order = np.argsort(inv, kind="stable"); first = np.concatenate([[0], np.cumsum(count)[:-1]])
    two = np.flatnonzero(count == 2); a, b = owner[order[first[two]]], owner[order[first[two] + 1]]
    border = uniq[two[mat[a] != mat[b]]]
    pos = np.zeros((w.max() + 1, 3)); pos[w.ravel()] = t.reshape(-1, 3)
    link = {}
    for i, j in border: link.setdefault(i, []).append(j); link.setdefault(j, []).append(i)
    unit = lambda v: v / max(np.linalg.norm(v), 1e-12)
    teeth = tested = 0
    for i, j in border:
        if len(link[i]) != 2 or len(link[j]) != 2: continue
        p = next((x for x in link[i] if x != j), None); q = next((x for x in link[j] if x != i), None)
        if p is None or q is None: continue
        d1, d2, d3 = unit(pos[i] - pos[p]), unit(pos[j] - pos[i]), unit(pos[q] - pos[j]); tested += 1
        teeth += d1 @ d3 > np.cos(np.radians(30)) and d1 @ d2 < np.cos(np.radians(35))
    return {"triangles": len(faces), "degenerate_faces": int(bad.sum()), "duplicate_faces": int(dup), "back_to_back_faces": int(back),
            "nonmanifold_pct": round(100 * float((count > 2).mean()), 2), "open_edge_pct": round(100 * float((count == 1).mean()), 1),
            "sliver_pct": round(100 * float((longest ** 2 / area2 > 20).mean()), 1),
            "boundary_edges_tested": tested, "boundary_teeth_pct": round(100 * teeth / max(tested, 1), 1)}


def load(path):
    import trimesh
    scene = trimesh.load(path, process=False); P, F, M, names, info, k = [], [], [], [], {}, 0
    for node in scene.graph.nodes_geometry:
        T, g = scene.graph[node]; m = scene.geometry[g]; mt = getattr(m.visual, "material", None)
        name = getattr(mt, "name", None) or "unnamed"
        info[name] = getattr(mt, "baseColorTexture", None) is not None
        if name not in names: names.append(name)
        P.append(trimesh.transform_points(m.vertices, T)); F.append(m.faces + k); M.append(np.full(len(m.faces), names.index(name))); k += len(m.vertices)
    return np.vstack(P), np.vstack(F), np.concatenate(M), info


def main():
    ap = argparse.ArgumentParser(); ap.add_argument("glb"); ap.add_argument("--paint", default="paint"); ap.add_argument("--json")
    o = ap.parse_args(); p, f, m, info = load(o.glb); r = measure(p, f, m)
    fail = [f"{k}={r[k]} (limit {v})" for k, v in LIMITS.items() if r[k] > v]
    paint = [n for n in info if re.search(o.paint, n, re.I)]
    if not paint: fail.append(f"no material matches --paint {o.paint!r}: paint is not a separate region")
    fail += [f"{n}: paint samples a colour texture, use a uniform colour parameter" for n in paint if info[n]]
    warn = [f"{k}={r[k]}" for k in ("degenerate_faces", "back_to_back_faces") if r[k]]
    if not r["boundary_edges_tested"]: warn.append("no shared material borders: regions do not meet edge to edge, inspect the seams")
    r.update(file=o.glb, materials=sorted(info), failures=fail, warnings=warn)
    print(json.dumps(r, indent=1))
    if o.json: open(o.json, "w", encoding="utf8").write(json.dumps(r, indent=1))
    print("CAR_CHECK", "FAIL" if fail else "PASS"); return bool(fail)


if __name__ == "__main__": sys.exit(main())
