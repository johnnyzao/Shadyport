"""Sheets of the Stern source at its real size: length, width and height are each scaled, because the generator distorted them."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]  # runs as a copy in output/stern-body
SOURCE = ROOT / "Assets/Vehicles/Stern/Original.glb"
subprocess.run([sys.executable, "-B", str(ROOT / "Tools/Atelier/CarBody/intake.py"), str(SOURCE), ".", "--length", "519.4", "--width", "192.1",
                "--height", "150.3", "--separate", "separate.py"], check=True)
