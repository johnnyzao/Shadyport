"""Loot draw rules: which furniture goes bare on a visit and that no loot is lost.

python Tests/house_draw.py
"""
import subprocess
import tempfile
from loot_reveal import ROOT, compiler

with tempfile.TemporaryDirectory(prefix="house-draw-", dir=ROOT / "output") as folder:
    command = (compiler() + f'cl.exe /nologo /std:c++20 /utf-8 /W4 /O2 /EHsc "{ROOT / "Tests/HouseDraw.cpp"}" '
               f'/Fo"{folder}\\\\" /Fe"{folder}\\draw.exe" && "{folder}\\draw.exe"')
    raise SystemExit(subprocess.run(command, shell=True).returncode)
