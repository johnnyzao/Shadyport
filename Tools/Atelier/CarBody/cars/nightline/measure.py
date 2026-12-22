"""Sheets of the Nightline source at its real size: length, width without mirrors and height are each scaled."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]  # runs as a copy in output/nightline-body
SOURCE = ROOT / "Assets/Vehicles/Nightline/Original.glb"
subprocess.run([sys.executable, "-B", str(ROOT / "Tools/Atelier/CarBody/intake.py"), str(SOURCE), ".", "--length", "460", "--width", "178.5",
                "--height", "136", "--separate", "separate.py"], check=True)
