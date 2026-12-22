"""Sheets of the van. The generated source is 5% wide: each axis gets its own scale first, and the axles move to the real wheelbase."""
import subprocess
import sys
from pathlib import Path

import numpy as np
from scipy.interpolate import PchipInterpolator

ROOT = Path(__file__).resolve().parents[2]  # runs as a copy in output/proxity-body
SHARED = ROOT / "Tools/Atelier/CarBody"
SOURCE = dict(width=194.3, roof=188.35, front=147.3, rear=-152.4, end=237.65)
REAL = dict(width=184.8, roof=188.0, front=148.6, rear=-148.9)  # overhangs 890 and 886, wheelbase 2975


def main():
    import tall
    intake = tall.intake()
    here = Path(".").resolve()
    p, f, rgb, _ = intake.load(ROOT / "Assets/Vehicles/Proxity/Original.glb", "z", False)
    p *= 475.3 / np.ptp(p[:, 0])
    p[:, :2] -= (p[:, :2].min(0) + p[:, :2].max(0)) / 2
    p[:, 2] -= p[:, 2].min()
    e = SOURCE["end"]
    p[:, 0] = PchipInterpolator([-e, SOURCE["rear"], SOURCE["front"], e], [-e, REAL["rear"], REAL["front"], e])(p[:, 0].clip(-e, e))
    p[:, 1] *= REAL["width"] / SOURCE["width"]
    p[:, 2] *= REAL["roof"] / SOURCE["roof"]
    _, first, weld = np.unique((p / 2e-4).round().astype(np.int64), axis=0, return_index=True, return_inverse=True)
    f = weld.ravel()[f]
    f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
    np.savez("dense.npz", p=p[first].astype("f4"), f=f.astype("i4"), rgb=rgb[first].astype("f4"))
    sheets(intake, here)


def sheets(intake, here):
    intake.separate(here, SHARED / "cars/proxity/separate.py")
    print("left and right difference, cm", dict(intake.sheet((here, k)) for k in intake.VIEWS))


if __name__ == "__main__":
    if sys.argv[1:] == ["again"]:
        import tall
        sheets(tall.intake(), Path(".").resolve())
    else:
        main()
