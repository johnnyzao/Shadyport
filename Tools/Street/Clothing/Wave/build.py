"""Build the two Wave meshes in an isolated output directory."""

import argparse
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--install",
        action="store_true",
        help="Save the two assets and materials to the local Unreal project",
    )
    args = parser.parse_args()
    here = Path(__file__).resolve().parent
    root = here.parents[3]
    for sex in "M":
        source = root / f"Assets/Characters/Models/Street/fbx/SK_Street_{sex}.fbx"
        if not source.is_file():
            parser.error(f"Missing licensed local input: {source}")
    (root / "output").mkdir(exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix="onda-", dir=root / "output"))
    print(out, flush=True)
    for name in ("scan.py", "form.py", "make.py", "roundtrip.py", "import_wave.py"):
        shutil.copy2(here / name, out / name)

    def run(*cmd):
        subprocess.run(cmd, cwd=out, check=True)

    def blender(script):
        run("blender", "-b", "--python-exit-code", "1", "-P", script)

    blender("scan.py")
    run(sys.executable, "form.py")
    blender("make.py")
    blender("roundtrip.py")
    for sex in "M":
        run(
            "blender",
            "-b",
            f"SK_Wave_{sex}.blend",
            "--python-exit-code",
            "1",
            "-P",
            root / "Skills/shadyport-wardrobe/scripts/contacts.py",
            "--",
            "--piece",
            f"SK_Wave_{sex}",
            "--csv",
            str(out / f"{sex}.csv"),
        )
    if args.install:
        shutil.copy2(here.parent / "check.ps1", out / "check.ps1")
        (out / "import_wave.py").rename(out / "ue.py")
        (out / "install.flag").touch()
        run(sys.executable, root / "Tools/RunTest.py", "-n", "1", "--", "check.ps1")
        if "ONDA PASS True" not in (out / "ue.log").read_text(
            encoding="utf-8", errors="replace"
        ):
            raise RuntimeError("Wave import incomplete")


if __name__ == "__main__":
    main()
