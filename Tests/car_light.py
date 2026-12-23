"""Check the light game files of a car with its own atlas: python -B Tests/car_light.py lambo [--fleet FOLDER]

Same parts, hinges and outside as the undressed car, lamps on both sides in every level, texture in its place and the triangle budget.
"""
import argparse
from pathlib import Path
import sys

import numpy as np
from PIL import Image
from scipy.spatial import cKDTree

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools/Atelier/CarBody"))
from fvc import plain, read  # noqa: E402

BUDGET = {"": 42000, "LOD1": 28000, "LOD2": 13000, "LOD3": 9000}
OFF = {"": .45, "LOD1": 1.5, "LOD2": 4., "LOD3": 7.}  # cm that 99.5 % of the painted skin may move
SLOTS = {"paint", "window", "glass", "rubber", "LampRun", "LampHead", "LampTail", "LampBrake", "LampReverse", "Bay272A30"}


def dots(p, step=2.):
    """Points on the faces, and the side each looks to."""
    n = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    size = np.linalg.norm(p - np.roll(p, 1, 1), axis=2).max(1)
    out, way = [], []
    for k in np.unique(np.clip(np.ceil(size / step), 1, 40).astype(int)):
        pick = np.clip(np.ceil(size / step), 1, 40).astype(int) == k
        i, j = np.array([(i, j) for i in range(k + 1) for j in range(k + 1 - i)]).T / k
        q = p[pick]
        out.append((q[:, None, 0] + i[None, :, None] * (q[:, 1] - q[:, 0])[:, None] + j[None, :, None] * (q[:, 2] - q[:, 0])[:, None]).reshape(-1, 3))
        way.append(np.repeat(n[pick], len(i), 0))
    return np.vstack(out), np.vstack(way)


def main():
    a = argparse.ArgumentParser(description=__doc__)
    a.add_argument("car")
    a.add_argument("--fleet", type=Path, default=ROOT / "Content/Shadyport/Fleet")
    a = a.parse_args()
    name = a.car.capitalize()
    atlas = {k: Image.open(ROOT / f"Assets/Vehicles/{name}/Atlas/T_{name}_{k}.png") for k in ("Base", "Normal", "Mask")}
    sizes = {i.size for i in atlas.values()}
    assert len(sizes) == 1 and atlas["Base"].mode == atlas["Mask"].mode == "RGBA" and atlas["Normal"].mode == "RGB", "atlas"
    size = sizes.pop()[0]
    assert size <= 2048, "no 4K textures"
    coat = np.asarray(atlas["Base"])[..., 3]
    full = {f: read(plain(a.car) / f"{a.car}{f}.fvc") for f in ("", "Bay")}
    skin = lambda parts, own: np.vstack([v[:, :3].reshape(-1, 3, 3) + pv for n, (pv, s) in parts.items() for k, v in s if own(n, k, v)]).astype(float)
    before = skin({**{"Bay" + n: v for n, v in full["Bay"].items() if n in ("Boot", "Hood")}, **full[""]}, lambda n, k, v: k == "paint" and not n.startswith("Roda_"))
    for level, most in BUDGET.items():
        now = {f: read(a.fleet / f"{a.car}{f}{level}.fvc") for f in ("", "Bay")}
        total, lamps, painted = 0, {}, []
        for f in now:
            assert list(now[f]) == list(full[f]), (level, f, list(now[f]))
            for n, (pivot, sections) in now[f].items():
                np.testing.assert_allclose(pivot, full[f][n][0], atol=.001, err_msg=n)
                # a face of the other side would swing with the wrong hinge (mirrors open with the doors, so only the struts are held to it)
                if n.startswith(("base", "rod")):
                    box = lambda part: np.vstack([v[:, :3] for _, v in part[1]])
                    a_, b_ = box(full[f][n]), box(now[f][n])
                    assert (b_.min(0) > a_.min(0) - .5).all() and (b_.max(0) < a_.max(0) + .5).all(), (level, n, "faces of another part")
                assert len({k for k, _ in sections}) == len(sections) <= 40
                radius = {}
                for k, v in sections:
                    assert k in SLOTS, k
                    assert np.isfinite(v).all() and len(v) % 3 == 0 and len(v)
                    np.testing.assert_allclose(np.linalg.norm(v[:, 3:6], axis=1), 1, atol=.01, err_msg=f"{level} {n} {k}")
                    uv = v[:, 6:]
                    assert (uv == -1).all() if k in ("window", "glass") else ((uv >= 0) & (uv <= 1)).all(), (level, n, k)
                    total += len(v) // 3
                    radius[k] = np.hypot(v[:, 0], v[:, 2]).max()
                    if k.startswith("Lamp"):
                        lamps.setdefault(k, set()).update(np.sign(v[:, 1] + pivot[1]).astype(int))
                    if k == "paint" and not n.startswith("Roda_"):
                        p = v[:, :3].reshape(-1, 3, 3) + pivot
                        at = (uv.reshape(-1, 3, 2).mean(1) * size).astype(int).clip(0, size - 1)
                        painted.append(p[coat[at[:, 1], at[:, 0]] > 128].astype(float))
                if n.startswith("Roda_"):
                    assert abs(radius["rubber"] - pivot[2]) < .01 + OFF[level] / 4, (level, n, radius)
                    assert radius["paint"] + 1 < radius["rubber"], (level, n, radius)
        assert total <= most, (level, total)
        assert set(lamps) == {k for k in SLOTS if k.startswith("Lamp")} and all({-1, 1} <= s for s in lamps.values()), (level, lamps)
        painted = np.vstack(painted)
        old, new = dots(before), dots(painted)
        worst = []
        for (p, _), (q, _) in ((new, old), (old, new)):
            worst.append(np.percentile(cKDTree(q).query(p[:: max(1, len(p) // 60000)])[0], 99.5))
        # points stand up to 2 cm apart: two copies of one surface already measure about 1 cm
        print(f"{level or 'LOD0':5} {total:6} triangles, paint {len(painted):5}, away from the full car {worst[0]:.2f} cm, full car away from it {worst[1]:.2f} cm")
        assert worst[0] < 1.2 + OFF[level], (level, worst)
        assert worst[1] < 1.6 + OFF[level] * (1 if not level else 1.5), (level, worst)
        ends = [np.array([every.min((0, 1)), every.max((0, 1))]) for every in (skin({**x[""], **{"Bay" + n: v for n, v in x["Bay"].items()}}, lambda *_: True) for x in (full, now))]
        off = abs(ends[0] - ends[1]).max()
        assert off < .3 + OFF[level], (level, "outline", off)
    print("PASS", a.car, "light files, atlas", size)


if __name__ == "__main__":
    main()
