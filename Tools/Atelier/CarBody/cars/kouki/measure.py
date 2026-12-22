"""Sheets of the Kouki source at its real size. The generated car stands one centimetre beside its centre, because its two mirrors differ:
it is centred on the body sides, then width and height are scaled to the real 173 and 129.5 cm."""
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]  # runs as a copy in output/kouki-body
INTAKE = [sys.executable, "-B", str(ROOT / "Tools/Atelier/CarBody/intake.py")]
WIDTH, HEIGHT = 173.0, 129.5

subprocess.run([*INTAKE, str(ROOT / "Assets/Vehicles/Kouki/Original.glb"), ".", "--length", "452"], check=True)
z = dict(np.load("dense.npz"))
p = z["p"].astype(float)
band = p[(p[:, 2] > 40) & (p[:, 2] < 80) & (abs(p[:, 0]) < 200), 1]  # body sides between sill and shoulder, away from the mirrors
low, high = np.quantile(band, [.0005, .9995])
centre = (low + high) / 2
roof = p[(abs(p[:, 1] - centre) < 40) & (p[:, 0] > -100) & (p[:, 0] < 40), 2].max()
p[:, 1] = (p[:, 1] - centre) * WIDTH / (high - low)
p[:, 2] *= HEIGHT / roof
z["p"] = p.astype("f4")
np.savez("dense.npz", **z)
subprocess.run([*INTAKE, "again", ".", "--separate", "separate.py"], check=True)
