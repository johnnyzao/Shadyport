"""Sheets of the Sopra source at its real size. The generated car stands beside its centre, because its two mirrors differ, and its axles are
4 cm too close: it is centred on the body sides, scaled to the real 181 and 127.5 cm, and drawn out between the wheels to the real 255 cm."""
import subprocess
import sys
from pathlib import Path

import numpy as np
from scipy.interpolate import PchipInterpolator

ROOT = Path(__file__).resolve().parents[2]  # runs as a copy in output/sopra-body
INTAKE = [sys.executable, "-B", str(ROOT / "Tools/Atelier/CarBody/intake.py")]
WIDTH, HEIGHT = 181.0, 127.5
# the wheel arches move as they are, the doors stretch, the overhangs shorten: length stays 452
STRETCH = PchipInterpolator([-226, -168, -122.3, -80, 85, 128.4, 172, 226], [-226, -170.2, -124.5, -82.2, 87.1, 130.5, 174.1, 226])

subprocess.run([*INTAKE, str(ROOT / "Assets/Vehicles/Sopra/Original.glb"), ".", "--length", "452"], check=True)
z = dict(np.load("dense.npz"))
p = z["p"].astype(float)
band = p[(p[:, 2] > 40) & (p[:, 2] < 80) & (abs(p[:, 0]) < 200), 1]  # body sides between sill and shoulder, away from the mirrors
low, high = np.quantile(band, [.0005, .9995])
centre = (low + high) / 2
roof = p[(abs(p[:, 1] - centre) < 40) & (p[:, 0] > -80) & (p[:, 0] < 40), 2].max()
print("centre", centre.round(2), "width", (high - low).round(1), "roof", roof.round(1))
p[:, 1] = (p[:, 1] - centre) * WIDTH / (high - low)
p[:, 2] *= HEIGHT / roof
p[:, 0] = STRETCH(p[:, 0])
z["p"] = p.astype("f4")
np.savez("dense.npz", **z)
subprocess.run([*INTAKE, "again", ".", *(["--separate", "separate.py"] if Path("separate.py").exists() else [])], check=True)
