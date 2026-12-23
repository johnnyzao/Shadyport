"""Rebuild one modelled car from its source and its drawn lines.

python -B Tools/Atelier/CarBody/build.py <car> [--measure] [--install] [--lod 0]

cars/<car>/ holds what is different in each car: car.py (lines, areas, smoothing), fit.py (parts, cabin, wells, wheels),
extras.py (separate solids) and measure.py (source to sheets). Works in output/<car>-body and writes carfleet/ there.
--measure forces new sheets, --install copies the result to Content/Shadyport/Fleet and makes the far level (LOD3) there with far.py.
A car with an Assets/Vehicles/<Car>/Plain folder keeps the undressed files there and Surface/dress.py writes the game files from them.
Needs Python with NumPy, SciPy, Pillow and trimesh, plus Blender and Node in the PATH.
"""
import argparse
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
FLEET = ROOT / "Content/Shadyport/Fleet"
DRESS = ROOT / "Assets/Vehicles/Surface/dress.py"
LOOK = ROOT / ".agents/skills/shadyport-vehicles/scripts/look_for_holes.py"
SHEETS = ("side", "top", "front", "rear")


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("car", choices=sorted(p.name for p in (HERE / "cars").iterdir() if (p / "car.py").exists()))
    a.add_argument("--measure", action="store_true")
    a.add_argument("--install", action="store_true")
    a.add_argument("--lod", type=int, nargs="*", default=[0, 1, 2])
    a = a.parse_args()
    work = ROOT / f"output/{a.car}-body"
    (work / "car").mkdir(parents=True, exist_ok=True)

    def run(*command):
        result = subprocess.run(command, cwd=work, capture_output=True, text=True, errors="replace")
        if result.returncode:
            raise SystemExit(f"{' '.join(command)}\n{result.stdout[-1500:]}\n{result.stderr[-3000:]}")
        return result.stdout

    def python(*arguments):
        return run(sys.executable, "-B", *arguments)

    def level(lod):
        return python("mesh.py", str(lod)) + python("assemble.py", f"car/shell{lod}.npz", str(lod))

    for source in [*HERE.glob("*.py"), *HERE.glob("*.mjs"), *(HERE / "cars" / a.car).glob("*.py")]:
        if source.name != "build.py":
            shutil.copy2(source, work)
    if not (work / "node_modules/meshoptimizer").exists():
        run(shutil.which("npm"), "install", "--no-save", "--no-package-lock", "--prefix", ".", "meshoptimizer@1.3.0")
    if a.measure or not all((work / f"{sheet}.npy").exists() for sheet in SHEETS):
        python("measure.py")
    print(python("fair.py", "seams"))
    with ThreadPoolExecutor(4) as pool:
        print(*pool.map(lambda sheet: python("fair.py", sheet), SHEETS), sep="")
        print(*pool.map(level, a.lod), sep="")
    test = ROOT / f"Tests/{a.car}_uv.py"
    if test.exists():
        print(run(sys.executable, "-B", str(test), "--fleet", str(work / "carfleet")))
    print("CAR_BODY PASS", work / "carfleet")
    if a.install:
        look = subprocess.run([sys.executable, "-B", str(LOOK), a.car, "--fleet", str(work / "carfleet"), "--out", str(work / "look")], capture_output=True, text=True)
        print(look.stdout + look.stderr)
        if look.returncode and "Traceback" in look.stderr:
            raise SystemExit("not installed: the look for holes did not finish")
        if look.returncode:
            raise SystemExit(f"not installed: fix the findings, or accept each one with its reason in cars/{a.car}/known.txt")
        own = ROOT / "Assets/Vehicles" / a.car.capitalize() / "Plain"
        if own.exists():
            for file in (work / "carfleet").glob("*.fvc"):
                if (FLEET / file.name).exists():
                    shutil.copy2(file, own)
            if (own / f"{a.car}LOD3.fvc").exists():
                print(run(sys.executable, "-B", str(HERE / "far.py"), a.car, "--fleet", str(own)))
            if (own.parent / "Atlas").exists():
                print("undressed copy in", own, "- now run game_car.py", a.car, "--install")
                return
            print(run(sys.executable, "-B", str(DRESS), a.car))
            print("installed in", FLEET, "with textures, undressed copy in", own)
            return
        for file in (work / "carfleet").glob("*.fvc"):
            if "LOD" in file.name and not (FLEET / file.name).exists():
                print("left out, the game does not read it yet:", file.name)
                continue
            shutil.copy2(file, FLEET)
        print(run(sys.executable, "-B", str(HERE / "far.py"), a.car))
        print("installed in", FLEET)


if __name__ == "__main__":
    main()
