"""Build the local Rua wardrobe assets from the validated base set."""

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from fit_stage import ROOT, HERE, SOURCE, verify_inputs


def main():
    verify_inputs(SOURCE)
    (ROOT / "output").mkdir(exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix="rua-wardrobe-", dir=ROOT / "output"))
    print(folder, flush=True)
    for name in ("import_outfit.py", "import.ps1"):
        shutil.copy2(HERE / name, folder / name)
    subprocess.run(
        [
            "blender",
            "-b",
            "--python-exit-code",
            "1",
            "-P",
            str(HERE / "transfer.py"),
            "--",
            str(SOURCE.parent),
            str(folder),
        ],
        cwd=folder,
        check=True,
    )
    subprocess.run(
        [sys.executable, str(ROOT / "Tools/RunTest.py"), "-n", "1", "--", "import.ps1"],
        cwd=folder,
        check=True,
    )
    if "RUA_OUTFIT PASS" not in (folder / "ue.log").read_text(
        encoding="utf8", errors="replace"
    ):
        raise RuntimeError("Wardrobe import did not complete")


if __name__ == "__main__":
    main()
