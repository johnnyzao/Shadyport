"""Take a generated or modelled car GLB and turn it into measured sheets. Measurement only: nothing here reaches the game.

python -B Tools/Atelier/CarBody/intake.py car.glb output/<car>-body --length 470 [--width 203 --height 114]
    [--forward z|-z|x|-x] [--flip-side] [--keep-origin] [--separate cars/<car>/separate.py]
python -B Tools/Atelier/CarBody/intake.py again output/<car>-body --separate cars/<car>/separate.py

Writes to the work folder:
  dense.npz                       welded source in game centimetres: +X forward, driver at -Y, ground at z=0
  side|top|front|rear.npy         outermost depth, 4 px/cm, both halves averaged
  relief_*.png, colour_*.png      the sheets to draw the design lines on
  separate.npz                    the solids that --separate takes out of the sheets: wheels, mirrors, wing, blades
  report.json                     size, axles, wheel radius, symmetry and the state of the source mesh
"""
import argparse
import importlib.util
import json
import sys
import time
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
import trimesh
from PIL import Image
from scipy import ndimage as ni

S = 4  # pixels per centimetre
# name: horizontal axis, vertical axis, depth axis, depth sign, size in cm, left and top edge in cm, horizontal sign
VIEWS = {
    "side": (0, 2, 1, None, (512, 168), (256, 168), -1),
    "top": (0, 1, 2, 1, (516, 224), (-258, 112), 1),
    "front": (1, 2, 0, 1, (224, 168), (-112, 168), 1),
    "rear": (1, 2, 0, -1, (224, 168), (-112, 168), 1),
}
AXES = {"z": (2, 0, 1, 1, -1), "-z": (2, 0, 1, -1, 1), "x": (0, 2, 1, 1, 1), "-x": (0, 2, 1, -1, -1)}


def load(path, forward, flip):
    """All primitives as one soup with position, base colour and component count."""
    scene = trimesh.load(path, process=False)
    meshes = scene.dump() if isinstance(scene, trimesh.Scene) else [scene]
    a, b, c, sa, sb = AXES[forward]
    points, faces, colours, count = [], [], [], 0
    for mesh in meshes:
        p = np.asarray(mesh.vertices, float)[:, [a, b, c]] * [sa, -sb if flip else sb, 1]
        rgb = np.full((len(p), 3), 190.0)
        material = getattr(mesh.visual, "material", None)
        uv = getattr(mesh.visual, "uv", None)
        image = getattr(material, "baseColorTexture", None)
        if image is not None and uv is not None:
            im = np.asarray(image.convert("RGB"))
            u = (np.asarray(uv)[:, 0] % 1 * (im.shape[1] - 1)).astype(int)
            v = ((1 - np.asarray(uv)[:, 1]) % 1 * (im.shape[0] - 1)).astype(int)
            rgb = im[v, u].astype(float)
        elif getattr(material, "baseColorFactor", None) is not None:
            f = np.asarray(material.baseColorFactor, float)[:3]
            rgb[:] = f if f.max() > 1 else f * 255
        points.append(p)
        colours.append(rgb)
        faces.append(np.asarray(mesh.faces) + count)
        count += len(p)
    return np.vstack(points), np.vstack(faces), np.vstack(colours), len(meshes)


def raster(q, z, extra, W, H):
    """Highest z per pixel of a triangle soup, sampled on a lattice as fine as each triangle needs."""
    depth = np.full(W * H, -999.0)
    shade = np.zeros((W * H, 3), "f4")
    size = np.ceil(np.ptp(q, axis=1)).max(1)
    for low, high, n in ((-1, 1, 1), (1, 3, 5), (3, 8, 12), (8, 40, 60), (40, 1e9, 400)):
        ids = np.flatnonzero((size > low) & (size <= high))
        i, j = np.meshgrid(np.arange(n + 1), np.arange(n + 1))
        k = i + j <= n
        w = np.stack([1 - i[k] / n - j[k] / n, i[k] / n, j[k] / n], 1)
        step = max(1, 3_000_000 // len(w))
        for s in range(0, len(ids), step):
            e = ids[s:s + step]
            xy = np.einsum("kj,ijd->ikd", w, q[e]).reshape(-1, 2).astype(int)
            d = (z[e] @ w.T).ravel()
            ok = (xy[:, 0] >= 0) & (xy[:, 0] < W) & (xy[:, 1] >= 0) & (xy[:, 1] < H)
            cell = xy[ok, 1] * W + xy[ok, 0]
            np.maximum.at(depth, cell, d[ok])
            best = d[ok] >= depth[cell] - 1e-6
            shade[cell[best]] = np.repeat(extra[e], len(w), 0)[ok][best]
    return depth.reshape(H, W), shade.reshape(H, W, 3)


def relief(depth, mask):
    g = ni.gaussian_filter(np.where(mask, depth, 0), 1.2) / np.maximum(ni.gaussian_filter(mask.astype(float), 1.2), 1e-6)
    gy, gx = np.gradient(g * S)
    n = np.stack([-gx, -gy, np.ones_like(g)], 2)
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    fine = g - ni.gaussian_filter(g, 5)
    im = np.stack([128 + n[..., 0] * 110, 128 + n[..., 1] * 110, 128 + np.clip(fine * 160, -110, 110)], 2)
    im[~mask] = 0
    return Image.fromarray(im.clip(0, 255).astype("u1"))


def wheels(points):
    """Axles and radius from the ground contact of the tyres."""
    low = points[(points[:, 2] < 1.5) & (abs(points[:, 1]) > 50)]
    found = {}
    for name, part in (("front", low[low[:, 0] > 0]), ("rear", low[low[:, 0] < 0])):
        if len(part) < 20:
            continue
        x = float((np.quantile(part[:, 0], .02) + np.quantile(part[:, 0], .98)) / 2)
        outer = float(np.quantile(abs(part[:, 1]), .98))
        near = points[(abs(abs(points[:, 1]) - outer + 6) < 5) & (np.hypot(points[:, 0] - x, points[:, 2] - 36) < 46)]
        d = {r: np.histogram(np.hypot(near[:, 0] - x, near[:, 2] - r), bins=[r - .6, r + .6])[0][0] for r in np.arange(28, 44, .5)}
        found[name] = dict(x=round(x, 1), radius=float(max(d, key=d.get)), outer_y=round(outer, 1))
    return found


def sheet(job):
    """One view of the skin, written as depth, relief and colour. Returns the difference between both halves."""
    work, name = job
    z = np.load(work / "dense.npz")
    skin = z["f"]
    if (work / "separate.npz").exists():
        skin = skin[np.load(work / "separate.npz")["label"] < 0]
    p, v, tint = z["p"].astype(float), None, None
    h, w, d, sign, (W, H), (left, top), hs = VIEWS[name]
    W, H = W * S, H * S
    sheets = []
    for side in ((-1, 1) if name == "side" else (sign,)):
        f = skin[(p[skin, d] * side).max(1) > {"side": 50, "top": 20}.get(name, 60)]
        v = p[f]
        q = np.stack([(v[:, :, h] - left) * hs * S, (top - v[:, :, w]) * S], 2)
        sheets.append(raster(q, v[:, :, d] * side, z["rgb"][f].mean(1), W, H))
    depth, shade = sheets[0]
    mirror = sheets[1][0] if name == "side" else depth[::-1] if name == "top" else depth[:, ::-1]
    both = (depth > -900) & (mirror > -900)
    diff = abs(depth - mirror)[both]
    depth = np.where(both, (depth + mirror) / 2, np.maximum(depth, mirror))
    np.save(work / f"{name}.npy", depth.astype("f4"))
    relief(depth, depth > -900).save(work / f"relief_{name}.png")
    Image.fromarray(shade.clip(0, 255).astype("u1")).save(work / f"colour_{name}.png")
    return name, [round(float(x), 2) for x in np.quantile(diff, [.5, .9])]


def separate(work, script):
    """The car's separate.py names the triangles that are their own solids."""
    spec = importlib.util.spec_from_file_location("separate", script)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    z = np.load(work / "dense.npz")
    c = z["p"][z["f"]].mean(1)
    label = np.full(len(c), -1, "i1")
    for i, name in enumerate(module.NAMES):
        label[(label < 0) & module.solid(name, c[:, 0], abs(c[:, 1]), c[:, 2])] = i
    np.savez(work / "separate.npz", label=label, names=module.NAMES)
    print("separate", {n: int((label == i).sum()) for i, n in enumerate(module.NAMES)}, flush=True)


def measure(work, script):
    if script:
        separate(work, script)
    with ProcessPoolExecutor(4) as pool:
        return dict(pool.map(sheet, [(work, name) for name in VIEWS]))


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("source", type=Path, help="GLB file, or the word again to redo only the sheets")
    a.add_argument("work", type=Path)
    a.add_argument("--length", type=float, help="real length in cm")
    a.add_argument("--width", type=float, help="body width without mirrors, in cm")
    a.add_argument("--height", type=float)
    a.add_argument("--forward", choices=AXES, default="z", help="axis of the file that points to the nose")
    a.add_argument("--flip-side", action="store_true", help="mirror left and right")
    a.add_argument("--keep-origin", action="store_true", help="do not centre the car along its length")
    a.add_argument("--separate", type=Path, help="script with NAMES and solid(name, x, y, z)")
    a = a.parse_args()
    clock = time.time()
    if str(a.source) == "again":
        print(measure(a.work, a.separate), f"{time.time() - clock:.0f}s")
        return
    if not a.length:
        raise SystemExit("--length is needed: the file has no real scale")
    a.work.mkdir(parents=True, exist_ok=True)
    p, f, rgb, objects = load(a.source, a.forward, a.flip_side)
    p *= a.length / np.ptp(p[:, 0])
    if not a.keep_origin:
        p[:, 0] -= (p[:, 0].min() + p[:, 0].max()) / 2
        p[:, 1] -= (p[:, 1].min() + p[:, 1].max()) / 2
    p[:, 2] -= p[:, 2].min()
    natural = [round(float(x), 1) for x in np.ptp(p, axis=0)]
    if a.width:
        p[:, 1] *= a.width / 2 / abs(p[p[:, 2] < .55 * p[:, 2].max(), 1]).max()
    if a.height:
        p[:, 2] *= a.height / p[:, 2].max()
    _, first, weld = np.unique((p / 2e-4).round().astype(np.int64), axis=0, return_index=True, return_inverse=True)
    f = weld.ravel()[f]
    f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
    p, rgb = p[first], rgb[first]
    np.savez(a.work / "dense.npz", p=p.astype("f4"), f=f.astype("i4"), rgb=rgb.astype("f4"))
    print(f"welded {len(p)} points, {len(f)} triangles, {time.time() - clock:.0f}s", flush=True)

    edges = np.sort(f[:, [0, 1, 1, 2, 2, 0]].reshape(-1, 2), 1)
    _, uses = np.unique(edges[:, 0].astype(np.int64) * len(p) + edges[:, 1], return_counts=True)
    asymmetry = measure(a.work, a.separate)
    report = dict(
        source=str(a.source), objects=objects, triangles=len(f), size_from_length_only=natural,
        size=[round(float(x), 1) for x in np.ptp(p, axis=0)], x_range=[round(float(x), 1) for x in (p[:, 0].min(), p[:, 0].max())],
        wheels=wheels(p), open_edges=int((uses == 1).sum()), edges_with_three_or_more_faces=int((uses > 2).sum()),
        left_right_difference_cm_p50_p90=asymmetry)
    (a.work / "report.json").write_text(json.dumps(report, indent=1))
    print(json.dumps(report, indent=1), f"\n{time.time() - clock:.0f}s")


if __name__ == "__main__":
    sys.exit(main())
