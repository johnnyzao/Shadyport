"""Loot reveal rules: timing, order, drawer positions and which furniture opens with one press or a hold.

python Tests/loot_reveal.py
Compares the shape of every furniture model with the moving parts in HouseBlocks.inl, then runs Tests/LootReveal.cpp.
"""
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIXED, DRAWER, DOOR, DOORS, DRAWERS, PASSAGE = range(6)
# The kit slides the bookcase aside, but a shelf stays put. Passages are walked through.
SHELVES, PASSAGES = {5, 10}, {24, 26, 27, 28, 30}


def shapes():
    """Two hinges are a pair of doors, three slides are drawers, one part is a drawer or a door."""
    groups, model = {}, None
    for line in (ROOT / "Source/Shadyport/Gameplay/Heists/HouseBlocks.inl").read_text(encoding="utf-8").splitlines():
        if match := re.match(r"\s*(?:else )?if \(Model==(\d+)\)", line):
            model = int(match[1])
            groups[model] = set()
        elif "Part(" in line:
            vectors = [tuple(map(float, v.split(","))) for v in re.findall(r"FVector\(([^)]*)\)", line)]
            yaw, pitch = map(float, re.search(r"\),(-?[\d.]+),(-?[\d.]+),(?:true|false)", line).groups())
            if any(vectors[3]) or yaw or pitch:
                groups[model].add((vectors[2], vectors[3], yaw, pitch))
    assert len(groups) >= 40, len(groups)
    out = {}
    for model, moving in groups.items():
        slides = all(any(slide) for _, slide, _, _ in moving)
        out[model] = (FIXED if not moving or model in SHELVES else PASSAGE if model in PASSAGES else DRAWERS if len(moving) == 3 and slides else
                      DOORS if len(moving) == 2 and not slides else DRAWER if slides else DOOR)
    return out


def compiler():
    if shutil.which("cl.exe"):
        return ""
    vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
    vs = subprocess.run([vswhere, "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                         "-property", "installationPath"], capture_output=True, text=True, check=True).stdout.strip()
    return f'call "{vs}\\VC\\Auxiliary\\Build\\vcvars64.bat" >nul && '


if __name__ == "__main__":
    pairs = " ".join(f"{model} {shape}" for model, shape in sorted(shapes().items()))
    with tempfile.TemporaryDirectory(prefix="loot-reveal-", dir=ROOT / "output") as folder:
        command = (compiler() + f'cl.exe /nologo /std:c++20 /utf-8 /W4 /EHsc "{ROOT / "Tests/LootReveal.cpp"}" '
                   f'/Fo"{folder}\\\\" /Fe"{folder}\\reveal.exe" && "{folder}\\reveal.exe" {pairs}')
        raise SystemExit(subprocess.run(command, shell=True).returncode)
