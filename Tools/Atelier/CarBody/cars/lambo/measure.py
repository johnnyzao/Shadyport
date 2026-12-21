"""Sheets of the Lamborghini scan, from the original the player supplied."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]  # runs as a copy in output/lambo-body
SOURCE = ROOT / "Assets/Vehicles/Lambo/Original.glb"
subprocess.run([sys.executable, "-B", str(ROOT / "Tools/Atelier/CarBody/intake.py"), str(SOURCE), ".", "--length", "470",
                "--keep-origin", "--separate", "separate.py"], check=True)
