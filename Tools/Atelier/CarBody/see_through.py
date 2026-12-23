"""Compare a light car with the full one the way the game draws them: back faces are not drawn and the windows are clear.

python -B Tools/Atelier/CarBody/see_through.py <car> [--stage FILE.npz] [--level LOD1] [--deep 4]

Fails when more than 4 cm2 of open air shows in one place, or when more than 12 cm2 of the inside is gone. Lists the places where the light car lets the eye go further than the full one: a missing face of the cabin, an arch without lining, a slit.
Pictures (full, light, difference) of the worst views go to output/<car>-light/through. Lamps and wheels were drawn again: between their parts only open air counts. A "through x y z radius reason" line in known_light.txt accepts a place.
"""
import argparse
from functools import lru_cache
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import sys

import numpy as np
from PIL import Image
from scipy import ndimage as ni

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.dont_write_bytecode = True
sys.path[:0] = [str(HERE), str(ROOT / ".agents/skills/shadyport-vehicles/scripts")]
import look_for_holes as H  # noqa: E402

VIEWS = [(a, e) for e, first in ((6, 0), (22, 22), (42, 0), (62, 22)) for a in range(first, 360, 45)] + [(0, 85), (90, 80)]
CLEAR = ("window", "glass")


@lru_cache(4)
def car(path, level=""):
    d = np.load(path)
    get = lambda k: d[level + k]
    names = d["slots" if "slots" in d.files else "names"].tolist()
    p, n, slot = get("p").astype(float), get("n").astype(float), get("slot")
    if not level and "twin" in d.files:  # the half that both sides share
        t = d["twin"]
        q, m = p[t][:, ::-1] * [1, -1, 1], n[t][:, ::-1] * [1, -1, 1]
        p, n, slot = np.concatenate([p, q]), np.concatenate([n, m]), np.concatenate([slot, slot[t]])
    keep = ~np.isin(slot, [names.index(s) for s in CLEAR if s in names])
    p, n, slot = p[keep], n[keep], slot[keep]
    against = (np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0]) * n.sum(1)).sum(1) < 0
    p[against] = p[against][:, ::-1]
    return p, slot, names


def look(job):
    full, light, view, deep = job
    (a, sa, na), (b, sb, nb) = car(*full), car(*light)
    low, high = np.minimum(a.min((0, 1)), b.min((0, 1))), np.maximum(a.max((0, 1)), b.max((0, 1)))
    # two far specks give both pictures the same frame
    az, e = np.radians(view)
    toward = np.array([np.cos(az) * np.cos(e), -np.sin(az) * np.cos(e), np.sin(e)])
    corners = np.array([[x, y, z] for x in (low[0], high[0]) for y in (low[1], high[1]) for z in (low[2], high[2])])
    right = np.array([-np.sin(az), -np.cos(az), 0])
    up = np.cross(toward, right)
    marks = np.array([[c, c + right * .01, c + up * .01] for c in corners - toward * 900])
    wrong = (np.cross(marks[:, 2] - marks[:, 0], marks[:, 1] - marks[:, 0]) @ toward) < 0
    marks[wrong] = marks[wrong][:, ::-1]
    out = []
    for p, s, n in ((a, sa, na), (b, sb, nb)):
        face, place, light_ = H.draw(np.concatenate([p, marks]), *view)
        face = np.where(face >= len(p), -1, face)
        depth = np.where(face >= 0, place @ toward, -400)
        out.append((face, place, depth, H.paint(face, light_, np.r_[s, np.zeros(len(marks), int)], n)[1]))
    (fa, pa, da, ra), (fb, pb, db, rb) = out
    if fa.shape != fb.shape:
        h, w = min(fa.shape[0], fb.shape[0]), min(fa.shape[1], fb.shape[1])
        fa, pa, da, ra, fb, pb, db, rb = (x[:h, :w] for x in (fa, pa, da, ra, fb, pb, db, rb))
    gap = (fa >= 0) & (da - db > deep)
    gap &= ni.binary_opening(gap, np.ones((2, 2)))
    ids, k = ni.label(gap, np.ones((3, 3)))
    found = []
    for i in range(1, k + 1):
        mask = ids == i
        area = mask.sum() * H.PX ** 2
        if area >= 1.5:
            slots = np.bincount(sa[fa[mask]])
            found.append((area, np.median(pa[mask], 0).round().astype(int).tolist(), na[slots.argmax()], float((fb[mask] < 0).mean()), view))
    show = rb.copy()
    show[gap] = (255, 0, 0)
    return found, np.hstack([ra, rb, show]).astype("u1")


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("car")
    a.add_argument("--stage", type=Path)
    a.add_argument("--level", default="")
    a.add_argument("--deep", type=float, default=4)
    a.add_argument("--most", type=int, default=40)
    a = a.parse_args()
    work = ROOT / f"output/{a.car}-light"
    light = (a.stage or work / "levels.npz", (a.level or "LOD0") + "_" if not a.stage else "")
    out = work / "through"
    out.mkdir(exist_ok=True)
    for old in out.glob("*.png"):
        old.unlink()
    with ProcessPoolExecutor(6) as pool:
        results = list(pool.map(look, [((work / "full.npz",), light, v, a.deep) for v in VIEWS]))
    rows = sorted((f for r, _ in results for f in r), key=lambda f: -f[0])
    d = np.load(work / "full.npz")
    hubs = [q for n, q in zip(d["parts"].tolist(), d["pivots"]) if n.startswith("Roda_")]
    in_wheel = lambda q: any(np.hypot(q[0] - h[0], q[2] - h[2]) < 36 and q[1] * h[1] > 0 and abs(q[1]) > 62 for h in hubs)
    known = HERE / f"cars/{a.car}/known_light.txt"
    lines = [l.split(None, 5) for l in known.read_text(encoding="utf-8").splitlines() if l.startswith("through ")] if known.exists() else []
    fine = lambda q: any(np.linalg.norm(np.subtract((q[0], abs(q[1]), q[2]), (float(l[1]), abs(float(l[2])), float(l[3])))) < float(l[4]) for l in lines)
    rows = [f for f in rows if not fine(f[1]) and (f[3] > .2 or not in_wheel(f[1]))]
    bad = [f for f in rows if f[0] * f[3] > 4 or f[0] > 12]
    groups = []
    for f in rows:
        for g in groups:
            if np.linalg.norm(np.subtract(g[0][1], f[1])) < 9:
                g.append(f)
                break
        else:
            groups.append([f])
    print(f"{len(groups)} places, {sum(f[0] for f in rows):.0f} cm2 over {len(VIEWS)} views")
    for g in groups[: a.most]:
        f = g[0]
        print(f"{f[0]:7.1f} cm2 {str(tuple(f[1])):18} {f[2]:10} {'open air' if f[3] > .5 else 'deeper':8} {len(g):2} views, worst {f[4]}")
    order = sorted(range(len(VIEWS)), key=lambda i: -sum(f[0] for f in results[i][0]))
    for i in order[:6]:
        Image.fromarray(results[i][1]).save(out / f"{VIEWS[i][0]}-{VIEWS[i][1]}.png")

    print("SEE THROUGH", "FAIL" if bad else "PASS", len(bad))
    sys.exit(bool(bad))


if __name__ == "__main__":
    main()
