"""Look at a closed game car the way the game does and list what does not belong: holes, shards and stray specks.

python -B .agents/skills/shadyport-vehicles/scripts/look_for_holes.py <car> [--fleet FOLDER] [--out FOLDER]
    [--inner SLOT ...] [--known FILE]

Faces are turned by their stored normal and back faces are culled, both as in the game, and the car is drawn without perspective from 25 directions. Two findings:
  hole   an inner slot (lining, bays, floor) or the empty background shows where the skin should be
  speck  a small island of one slot inside another, seen from several directions
Each finding has its place in centimetres and a picture in the output folder, worst first. Specks that belong to the
design go in the --known file, one per line: kind x y z radius reason (left side, y below zero). Reads the car only. Takes about half a minute.
A car whose lining has other colours names its inner slots in cars/<car>/inner.txt, one per line, instead of the default list.
"""
import argparse
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as ni

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "Tools/Atelier/CarBody"))
from fvc import read

PX = .3  # centimetres per pixel
INNER = ["Bay22262C", "Bay1C2026", "aluminium", "Bay9EAAB6"]
VIEWS = [(a, e) for e in (4, 30, 58) for a in (0, 25, 55, 90, 125, 155, 180)] + [(0, 88), (90, 75), (200, 30), (270, 30)]
COLOUR = {"paint": (226, 222, 212), "window": (60, 110, 120), "ruby": (200, 30, 30), "amber": (217, 119, 43), "rubber": (22, 22, 24), "onyx": (30, 32, 36),
          "rim": (70, 72, 78), "aluminium": (170, 174, 180)}


def colour(slot):
    if slot in COLOUR:
        return COLOUR[slot]
    return tuple(int(slot[k:k + 2], 16) for k in (3, 5, 7)) if slot.startswith("Bay") else (120, 130, 150)


def load(car, fleet):
    points, slot, names, part = [], [], [], []
    for file in (car, car + "Bay"):
        for name, (pivot, sections) in read(fleet / f"{file}.fvc").items():
            for s, v in sections:
                if s not in names:
                    names.append(s)
                t = v[:, :3].reshape(-1, 3, 3).astype(float) + pivot
                n = v[:, 3:6].reshape(-1, 3, 3).sum(1)  # like ReadGeometry in the game: the stored normal decides the side of a face
                against = (np.cross(t[:, 2] - t[:, 0], t[:, 1] - t[:, 0]) * n).sum(1) < 0
                t[against] = t[against][:, ::-1]
                points.append(t)
                slot += [names.index(s)] * len(t)
                part += [f"{file}.{name}"] * len(t)
    return np.concatenate(points), np.array(slot), names, np.array(part)


def draw(t, azimuth, elevation, centre=None, size=0):
    """Nearest front face of every pixel. With a centre, only a window of that size around it, 600 pixels wide."""
    px = size / 600 if size else PX
    a, e = np.radians([azimuth, elevation])
    towards = np.array([np.cos(a) * np.cos(e), -np.sin(a) * np.cos(e), np.sin(e)])
    right = np.array([-np.sin(a), -np.cos(a), 0])
    up = np.cross(towards, right)
    up *= np.sign(up[2]) or 1
    normal = np.cross(t[:, 2] - t[:, 0], t[:, 1] - t[:, 0])
    keep = np.flatnonzero(normal @ towards > 1e-9)
    q = np.stack([t[keep] @ right, -(t[keep] @ up)], 2) / px
    z = t[keep] @ towards
    if size:
        low = np.floor([centre @ right / px, -(centre @ up) / px]) - 300
        q -= low
        w = h = 600
    else:
        low = np.floor(q.reshape(-1, 2).min(0)) - 12
        q -= low
        w, h = (np.ceil(q.reshape(-1, 2).max(0)) + 12).astype(int)
    depth, face = np.full(w * h, -1e9), np.full(w * h, -1)
    lo, hi = np.maximum(np.ceil(q.min(1)), 0).astype(int), np.minimum(np.floor(q.max(1)), [w - 1, h - 1]).astype(int)
    size = np.maximum(hi - lo + 1, 0)
    count = size.prod(1)
    order = np.flatnonzero(count)
    step = np.cumsum(count[order])
    for g in np.split(order, np.searchsorted(step, np.arange(1e6, step[-1], 1e6))):
        if not len(g):
            continue
        f = np.repeat(g, count[g])
        n = np.arange(len(f)) - np.repeat(np.cumsum(count[g]) - count[g], count[g])
        x, y = lo[f, 0] + n % size[f, 0], lo[f, 1] + n // size[f, 0]
        A, B, C = q[f, 0], q[f, 1], q[f, 2]
        d = (B[:, 0] - A[:, 0]) * (C[:, 1] - A[:, 1]) - (B[:, 1] - A[:, 1]) * (C[:, 0] - A[:, 0])
        d = np.where(abs(d) < 1e-12, 1e-12, d)
        u = ((x - A[:, 0]) * (C[:, 1] - A[:, 1]) - (y - A[:, 1]) * (C[:, 0] - A[:, 0])) / d
        v = ((B[:, 0] - A[:, 0]) * (y - A[:, 1]) - (B[:, 1] - A[:, 1]) * (x - A[:, 0])) / d
        k = (u >= -1e-6) & (v >= -1e-6) & (u + v <= 1 + 1e-6)
        if not k.any():
            continue
        f, at, s = f[k], (y * w + x)[k], (z[f, 0] + u * (z[f, 1] - z[f, 0]) + v * (z[f, 2] - z[f, 0]))[k]
        o = np.lexsort((s, at))
        last = np.r_[at[o][1:] != at[o][:-1], True]
        o = o[last]
        better = s[o] > depth[at[o]]
        depth[at[o][better]], face[at[o][better]] = s[o][better], keep[f[o][better]]
    yy, xx = np.mgrid[0:h, 0:w]
    place = ((xx + low[0]) * px)[..., None] * right - ((yy + low[1]) * px)[..., None] * up + depth.reshape(h, w, 1) * towards
    return face.reshape(h, w), place, normal @ np.array([.35, -.4, .85]) / np.maximum(np.linalg.norm(normal, axis=1), 1e-9)


def paint(face, light, slot, names):
    ids = np.where(face >= 0, slot[face], -1)
    rgb = np.zeros((*ids.shape, 3))
    for i, n in enumerate(names):
        rgb[ids == i] = colour(n)
    rgb *= (.62 + .38 * np.clip(np.where(face >= 0, light[face], 0), -1, 1))[..., None]
    rgb[ids < 0] = (120, 130, 190)
    return ids, rgb


def closeup(car, fleet, x, y, z, azimuth, elevation, size, out):
    """One enlarged picture around a place, size centimetres wide."""
    t, slot, names, part = load(car, Path(fleet))
    face, place, light = draw(t, azimuth, elevation, np.array([x, y, z], float), size)
    ids, rgb = paint(face, light, slot, names)
    Image.fromarray(rgb.astype("u1")).save(out)
    seen, n = np.unique(face, return_counts=True)
    count = {}
    for f, k in zip(seen, n):
        key = (str(part[f]), names[slot[f]]) if f >= 0 else ("", "background")
        count[key] = count.get(key, 0) + int(k)
    return sorted(count.items(), key=lambda i: -i[1])


def scan(job):
    car, fleet, inner, view = job
    t, slot, names, part = load(car, Path(fleet))
    face, place, light = draw(t, *view)
    ids, rgb = paint(face, light, slot, names)
    found = []
    bay = np.char.startswith(part.astype(str), f"{car}Bay.") & (part != f"{car}Bay.Boot") & (part != f"{car}Bay.Hood")
    inside = np.isin(ids, [names.index(n) for n in inner if n in names]) | (face >= 0) & bay[face]
    outer = ids < 0
    lab, _ = ni.label(outer)
    outer &= lab != lab[0, 0]
    shade = {}  # dark trims beside each other are one colour to the eye
    kin = np.array([shade.setdefault("dark" if max(colour(n)) < 60 else n, i) for i, n in enumerate(names)] + [-1])
    look = np.where(inside, -2, kin[ids])
    for kind, mask in [("hole", inside), ("hole", outer)] + [("speck", look == i) for i in set(shade.values())]:
        lab, n = ni.label(mask, np.ones((3, 3)))
        for k, box in enumerate(ni.find_objects(lab), 1):
            m = lab[box] == k
            area = m.sum() * PX * PX
            wide = ni.binary_opening(np.pad(m, 1), np.ones((2, 2))).any()  # a shut line is one pixel wide
            if m.sum() < 4 or not wide or kind == "speck" and area > 3:
                continue
            big = tuple(slice(max(0, s.start - 2), s.stop + 2) for s in box)
            ring = ni.binary_dilation(lab[big] == k, iterations=2) & (lab[big] != k)
            around = np.bincount(ids[big][ring] + 1, minlength=len(names) + 1).argmax() - 1
            if kind == "speck" and (around < 0 or names[around] in ("rim", "rubber")):
                continue
            where = np.median(place[big][ring & (ids[big] >= 0)] if ids[box][m][0] < 0 else place[box][m], axis=0) if (ids[big][ring] >= 0).any() else None
            if where is None:
                continue
            f = face[box][m]
            f = f[f >= 0]
            c = [(s.start + s.stop) // 2 for s in box]
            pad = np.pad(rgb, ((60, 60), (60, 60), (0, 0)), constant_values=90)
            crop = pad[c[0]:c[0] + 120, c[1]:c[1] + 120].astype("u1")
            found.append((kind, where, area, names[ids[box][m][0]] if ids[box][m][0] >= 0 else "background", names[around] if around >= 0 else "background",
                          str(part[np.bincount(f).argmax()]) if len(f) else "", view, crop))
    return found


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("car")
    a.add_argument("--fleet", type=Path, default=ROOT / "Content/Shadyport/Fleet")
    a.add_argument("--out", type=Path)
    a.add_argument("--inner", nargs="*")
    a.add_argument("--known", type=Path)
    a.add_argument("--zoom", nargs=6, type=float, metavar=("X", "Y", "Z", "AZIMUTH", "ELEVATION", "SIZE"), help="only one enlarged picture")
    a = a.parse_args()
    out = a.out or ROOT / f"output/{a.car}-look"
    out.mkdir(parents=True, exist_ok=True)
    if a.zoom:
        for key, pixels in closeup(a.car, a.fleet, *a.zoom, out / "zoom.png"):
            print(pixels, *key)
        return
    if a.inner is None:
        own = ROOT / f"Tools/Atelier/CarBody/cars/{a.car}/inner.txt"
        a.inner = [line.split()[0] for line in own.read_text(encoding="utf-8").splitlines() if line.strip() and line[0] != "#"] if own.exists() else INNER
    with ProcessPoolExecutor(3) as pool:
        every = [x for r in pool.map(scan, [(a.car, str(a.fleet), a.inner, v) for v in VIEWS]) for x in r]
    if a.known is None and (own := ROOT / f"Tools/Atelier/CarBody/cars/{a.car}/known.txt").exists():
        a.known = own
    known = [line.split(None, 5) for line in a.known.read_text(encoding="utf-8").splitlines() if line.strip() and line[0] != "#"] if a.known else []
    groups = []
    for x in sorted(every, key=lambda x: -x[2]):
        place = x[1] * [1, -1, 1] if x[1][1] > 0 else x[1]  # both sides count as one
        for g in groups:
            if g[0][0] == x[0] and np.linalg.norm(g[1] - place) < 4:
                g[2].append(x)
                break
        else:
            groups.append([x, place, [x]])
    rows = []
    for best, place, all_ in groups:
        seen = len({x[6] for x in all_})
        if best[0] == "speck" and seen < 2:
            continue
        if any(k[0] == best[0] and np.linalg.norm(place - np.array(k[1:4], float)) < float(k[4]) for k in known):
            continue
        rows.append((best[0] != "hole", -best[2] * seen, best, place, seen))
    rows.sort(key=lambda r: r[:2])
    print(f"{sum(not r[0] for r in rows)} holes, {sum(r[0] for r in rows)} specks")
    for i, (_, _, x, p, seen) in enumerate(rows):
        print(f"{i:3} {x[0]:5} ({p[0]:.0f}, {p[1]:.0f}, {p[2]:.0f}) {x[2]:6.2f} cm2 in {seen:2} views  {x[3]} inside {x[4]}  {x[5]}  view {x[6]}")
    for s in range(0, min(len(rows), 96), 24):
        sheet = Image.new("RGB", (6 * 250, 4 * 250))
        pen = ImageDraw.Draw(sheet)
        for i, r in enumerate(rows[s:s + 24]):
            at = (i % 6 * 250, i // 6 * 250)
            sheet.paste(Image.fromarray(r[2][7]).resize((240, 240), 0), at)
            pen.ellipse((at[0] + 95, at[1] + 95, at[0] + 145, at[1] + 145), outline=(255, 0, 0))
            pen.text((at[0] + 4, at[1] + 4), str(s + i), fill=(255, 0, 0))
        sheet.save(out / f"found{s // 24}.png")
    print("pictures in", out)
    raise SystemExit(bool(rows))


if __name__ == "__main__":
    main()
