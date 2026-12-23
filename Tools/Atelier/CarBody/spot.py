"""Enlarge a place of the light car beside the full one: full | light | light with what is missing in red.

python -B Tools/Atelier/CarBody/spot.py <car> low.npz|LOD0|LOD1|LOD2|LOD3 x,y,z,azimuth,elevation,size [more places]

x y z in game cm, angles in degrees (0 looks from the nose, 90 from the driver's side, 180 from the tail), size in cm. One row for each place, in output/<car>-light/spot.png.
"""
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import sys

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(HERE), str(HERE.parents[2] / ".agents/skills/shadyport-vehicles/scripts")]
import look_for_holes as H  # noqa: E402
import see_through as S  # noqa: E402


def row(job):
    work, stage, (x, y, z, az, el, size) = job
    a, e = np.radians([az, el])
    toward = np.array([np.cos(a) * np.cos(e), -np.sin(a) * np.cos(e), np.sin(e)])
    pictures, deep = [], []
    for source in ((work / "full.npz",), (work / "levels.npz", stage + "_") if stage.startswith("LOD") else (work / stage,)):
        p, slot, names = S.car(*source)
        face, place, light = H.draw(p, az, el, np.array([x, y, z]), size)
        pictures.append(H.paint(face, light, slot, names)[1])
        deep.append(np.where(face >= 0, place @ toward, -400))
    red = pictures[1].copy()
    red[deep[0] - deep[1] > 1] = (255, 0, 0)
    return np.hstack([*pictures, red]).astype("u1")


if __name__ == "__main__":
    work = HERE.parents[2] / f"output/{sys.argv[1]}-light"
    jobs = [(work, sys.argv[2], tuple(map(float, v.split(",")))) for v in sys.argv[3:]]
    with ProcessPoolExecutor(4) as pool:
        Image.fromarray(np.vstack(list(pool.map(row, jobs)))).save(work / "spot.png")
    print("SPOT PASS", work / "spot.png")
