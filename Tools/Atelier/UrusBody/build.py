"""Rebuild the modelled Urus body from the scan and the drawn lines.

python -B Tools/Atelier/UrusBody/build.py [--install]

Works in output/urus-body and writes carfleet/urus*.fvc there. --install copies them to
Content/Shadyport/Fleet. Needs Python with NumPy, SciPy, Pillow and trimesh, plus Blender and Node in
the PATH. Design lines live in side_lines.py and car_lines.py. Wheels come from the current game car.
"""
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
WORK = ROOT / "output/urus-body"
FLEET = ROOT / "Content/Shadyport/Fleet"


def run(*command):
    result = subprocess.run(command, cwd=WORK, capture_output=True, text=True, errors="replace")
    if result.returncode:
        raise SystemExit(f"{' '.join(command)}\n{result.stdout[-1500:]}\n{result.stderr[-3000:]}")


def python(*arguments):
    run(sys.executable, "-B", *arguments)


def together(tasks, workers=4):
    with ThreadPoolExecutor(workers) as pool:
        list(pool.map(lambda task: task(), tasks))


def level(lod):
    python("car_mesh.py", str(lod))
    python("car_assemble.py", f"car/shell{lod}.npz", str(lod))


def main():
    (WORK / "car").mkdir(parents=True, exist_ok=True)
    for source in [*HERE.glob("*.py"), *HERE.glob("*.mjs")]:
        if source.name != "build.py":
            shutil.copy2(source, WORK)
    if not (WORK / "node_modules/meshoptimizer").exists():
        run(shutil.which("npm"), "install", "--no-save", "--no-package-lock", "--prefix", ".", "meshoptimizer@1.3.0")
    python("prep.py")
    together([lambda: python("side_map.py"), lambda: python("view_map.py")], 2)
    python("top_map.py")  # replaces the coarser top sheet of view_map.py
    python("car_fair.py", "seams")
    together([lambda sheet=sheet: python("car_fair.py", sheet) for sheet in ("side", "top", "front", "rear")])
    together([lambda lod=lod: level(lod) for lod in range(3)], 3)
    run(sys.executable, "-B", str(ROOT / "Tests/urus_uv.py"), "--fleet", str(WORK / "carfleet"))
    print("URUS_BODY PASS", WORK / "carfleet")
    if "--install" in sys.argv:
        for file in (WORK / "carfleet").glob("*.fvc"):
            shutil.copy2(file, FLEET)
        print("installed in", FLEET)


if __name__ == "__main__":
    main()
