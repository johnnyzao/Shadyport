"""Sheets of the hatchback. The generated source is 5% narrow and 3.5% tall, with a short wheelbase: each axis gets its own scale first."""
import subprocess
import sys
from pathlib import Path

import numpy as np
from scipy.interpolate import PchipInterpolator

ROOT = Path(__file__).resolve().parents[2]  # runs as a copy in output/tartan-body
INTAKE = [sys.executable, "-B", str(ROOT / "Tools/Atelier/CarBody/intake.py")]
SOURCE = dict(width=170.4, roof=149.2, front=126.3, rear=-133.1, end=213.4)
REAL = dict(width=179.9, roof=144.2, wheelbase=262.6)

subprocess.run([*INTAKE, str(ROOT / "Assets/Vehicles/Tartan/Original.glb"), ".", "--length", "426.8"], check=True)
z = np.load("dense.npz")
p = z["p"].astype(float)
end = SOURCE["end"]
k = (2 * end - REAL["wheelbase"]) / (2 * end - SOURCE["front"] + SOURCE["rear"])
front, rear = end - (end - SOURCE["front"]) * k, -end + (end + SOURCE["rear"]) * k
p[:, 0] = PchipInterpolator([-end, SOURCE["rear"], SOURCE["front"], end], [-end, rear, front, end])(p[:, 0].clip(-end, end))
p[:, 1] *= REAL["width"] / SOURCE["width"]
p[:, 2] *= REAL["roof"] / SOURCE["roof"]
np.savez("dense.npz", p=p.astype("f4"), f=z["f"], rgb=z["rgb"])
subprocess.run([*INTAKE, "again", "."], check=True)
