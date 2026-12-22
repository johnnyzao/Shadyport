"""Sheets of the truck. The generated source is 4% tall and its axles are 6 cm too close: each axis gets its own scale first."""
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from scipy.interpolate import PchipInterpolator

import large

ROOT = Path(__file__).resolve().parents[2]  # runs as a copy in output/ironhorn-body
LENGTH, HALF = 606.5, 303.25
X = [(-HALF, -HALF), (-178.8, -180.0), (194.6, 199.1), (HALF, HALF)]  # wheelbase 3791
Z = [(0, 0), (42.5, 42.1), (85, 84.2), (209.6, 201.0), (214, 205.2)]  # 2030 is the height over the roof lamps
WIDTH = 212.0 / 214.6


def main():
    intake = large.intake()
    p, f, rgb, _ = intake.load(ROOT / "Assets/Vehicles/Ironhorn/Original.glb", "z", False)
    p *= LENGTH / np.ptp(p[:, 0])
    p[:, 0] -= (p[:, 0].min() + p[:, 0].max()) / 2
    p[:, 2] -= p[:, 2].min()
    body = p[(abs(p[:, 0]) < 240) & (abs(p[:, 2] - 95) < 25), 1]  # the mirrors differ, so the middle comes from the sides
    p[:, 1] -= (np.quantile(body, .001) + np.quantile(body, .999)) / 2
    p[:, 0] = PchipInterpolator(*np.array(X, float).T)(p[:, 0].clip(-HALF, HALF))
    p[:, 1] *= WIDTH
    p[:, 2] = PchipInterpolator(*np.array(Z, float).T)(p[:, 2])
    _, first, weld = np.unique((p / 2e-4).round().astype(np.int64), axis=0, return_index=True, return_inverse=True)
    f = weld.ravel()[f]
    f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
    np.savez("dense.npz", p=p[first].astype("f4"), f=f.astype("i4"), rgb=rgb[first].astype("f4"))
    sheets(intake)


def sheets(intake):
    here = Path(".").resolve()
    intake.separate(here, ROOT / "Tools/Atelier/CarBody/cars/ironhorn/separate.py")
    with ProcessPoolExecutor(4) as pool:
        print("left and right difference, cm", dict(pool.map(sheet, [(here, k) for k in intake.VIEWS])))


def sheet(job):
    return large.intake().sheet(job)


if __name__ == "__main__":
    sheets(large.intake()) if sys.argv[1:] == ["again"] else main()
