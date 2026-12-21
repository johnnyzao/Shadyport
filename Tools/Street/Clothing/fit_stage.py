"""Run Rua's local modular clothing fit in an isolated Unreal Development commandlet."""

from pathlib import Path
import argparse
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SOURCE = ROOT / "Assets/Characters/Models/Street/fbx/Clothing"


def verify_inputs(folder):
    expected = json.loads((SOURCE / "manifest.json").read_text())
    required = {
        s + label
        for s in "FM"
        for label in ("Rua.npz", "Reduced.npz", "Mask.npz", "driver.json")
    }
    required.update(
        "SK_" + piece + "_" + s + ".fbx" for piece in ("Mask", "Jacket") for s in "FM"
    )
    if set(expected) != required:
        raise ValueError("Incomplete Rua clothing manifest")
    for name, digest in expected.items():
        if (
            Path(name).name != name
            or hashlib.sha256((folder / name).read_bytes()).hexdigest() != digest
        ):
            raise ValueError(f"Unverified input {name}")
    return expected


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--check-only",
        action="store_true",
        help="Verify local sources without starting Unreal.",
    )
    parser.add_argument(
        "--verify-run",
        type=Path,
        help="Recheck a previous capture from output without launching Unreal.",
    )
    args = parser.parse_args()
    files = verify_inputs(SOURCE)
    if args.check_only:
        print("Rua clothing inputs verified", len(files))
        return
    local = ROOT / "Intermediate/RuaFit/Scripts/python.exe"
    python = str(local) if local.is_file() else sys.executable
    if args.verify_run:
        folder = args.verify_run.resolve()
        if folder.parent != (ROOT / "output").resolve():
            raise ValueError("Expected an isolated run inside output")
        verify_inputs(folder)
        subprocess.run([python, str(HERE / "validate_fit.py")], cwd=folder, check=True)
        return
    subprocess.run([python, "-c", "import numpy, scipy, igl.copyleft.cgal"], check=True)
    (ROOT / "output").mkdir(exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix="rua-fit-", dir=ROOT / "output"))
    print(folder, flush=True)
    for name in files:
        shutil.copy2(SOURCE / name, folder / name)
    for name in ("ue.py", "check.ps1", "street_clothing.py"):
        shutil.copy2(HERE / name, folder / name)
    subprocess.run(
        [sys.executable, str(ROOT / "Tools/RunTest.py"), "-n", "1", "--", "check.ps1"],
        cwd=folder,
        check=True,
    )
    verify_inputs(folder)
    subprocess.run([python, str(HERE / "validate_fit.py")], cwd=folder, check=True)


if __name__ == "__main__":
    main()
