"""Sheets of the Rennard source at its real size. The generated car is within 1 % in length, axles and mirrors: the wheelbase goes from 244.2 to
245 cm, the roof from 131.5 to 130.3 and the rear haunches, too narrow by 3 cm on each side, come out to the real 190 cm. Doors and cabin stay."""
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]  # runs as a copy in output/rennard-body
INTAKE = [sys.executable, "-B", str(ROOT / "Tools/Atelier/CarBody/intake.py")]
ease = lambda t: (t := np.clip(t, 0, 1)) * t * (3 - 2 * t)

subprocess.run([*INTAKE, str(ROOT / "Assets/Vehicles/Rennard/Original.glb"), ".", "--length", "453.5"], check=True)
z = dict(np.load("dense.npz"))
p = z["p"].astype(float)
p[:, 0] = np.interp(p[:, 0], [-227, -165, -122.55, -85, 85, 121.6, 165, 227], [-227, -165.2, -122.8, -85.2, 85.4, 122.2, 165.4, 227])
p[:, 2] *= 130.3 / 131.53
haunch = ease((5 - p[:, 0]) / 105) * ease((abs(p[:, 1]) - 58) / 30)
p[:, 1] += np.sign(p[:, 1]) * 3.0 * haunch
z["p"] = p.astype("f4")
np.savez("dense.npz", **z)
subprocess.run([*INTAKE, "again", ".", *(["--separate", "separate.py"] if Path("separate.py").exists() else [])], check=True)
