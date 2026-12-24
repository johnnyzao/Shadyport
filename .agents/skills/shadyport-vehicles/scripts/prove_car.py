"""Checks of a drawn car on the installed files that no capture shows.

python -B .agents/skills/shadyport-vehicles/scripts/prove_car.py panes <car> [--limit CM]
python Tools/RunTest.py -n 1 -- .agents/skills/shadyport-vehicles/scripts/prove_car.py heads <car>
    the same for: garage <car>, city <car>, roads <car>, rows <folder> [--check NAME ...]

panes   which window each glass triangle belongs to, in three levels, for a two-door car. Reads files only.
heads   room between head or hair and the roof, for three characters, one with a tall cut
garage  photograph of the garage list with the car chosen
city    the car chosen in the garage, delivered in Porto/Gaia, entered and driven
roads   every street of Porto/Gaia, both ways
rows    console checks of the whole fleet, kept in <folder>. Run it before a change to the loader or the driving
        and again after it: the second run compares, and the rows of the older cars must be the same.
Writes to output/. Everything but panes opens Unreal and needs a place in the queue.
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[4]
sys.path[:0] = [str(ROOT / "Tests"), str(ROOT / "Tools"), str(ROOT / "Tools/Atelier/CarBody")]
import auroch_unreal as unreal
from shadyport_editor import launch_game

EDITOR = Path(os.environ.get("UE_ROOT", "E:/EpicGames/UE_5.9")) / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
FLAGS = ("-unattended -multiprocess -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics -NoSteam -NoSaveConfig "
         "-NoCrashDialog -NoShadyportBooking -NoAssetRegistryCacheWrite -forcelogflush").split()
CHECKS = {
    "TestDoorParts": "FLEET_MESH DOOR_PARTS DOOR_PARTS_TEST",
    "TestRoadDynamics": "ROAD",
    "TestRamps": "RAMP",
    "TestRampLedge": "LEDGE",
    "TestWheelTravel": "WHEEL",
    "TestRollRecovery": "SCRAPE",
    "TestDamageZones": "SHADYPORT_DAMAGE SHADYPORT_GLASS_MODEL SHADYPORT_GLASS_CROSS",
    "TestExitSide": "EXIT_SIDE EXIT_SIDE_TEST",
    "TestFleetCollisions": "FLEET_COLLISION FLEET_PAIR FLEET_WALL",
}


def folder(name):
    out = ROOT / "output" / name
    out.mkdir(parents=True, exist_ok=True)
    return out


def module():
    """Another session may be compiling: wait for the game module instead of failing."""
    for _ in range(20):
        if not subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-Command", "& ./Tools/Wait-ShadyportModule.ps1"],
                              cwd=ROOT, capture_output=True).returncode:
            return
        time.sleep(15)
    raise SystemExit("FAIL: no game module after five minutes. Read the build log.")


def game(out, url, end, seconds, *extra, picture=None):
    """One game of ours. Returns its log when END shows up and PICTURE is written, and closes only that process."""
    module()
    log = out / "game.log"
    log.unlink(missing_ok=True)
    process = launch_game([str(EDITOR), str(ROOT / "Shadyport.uproject"), url, "-game", *FLAGS, *extra,
                           f"-abslog={log}", f"-UserDir={out / 'Profile'}"], cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
    limit, text = time.monotonic() + seconds, ""
    try:
        while time.monotonic() < limit:
            text = log.read_text(encoding="utf-8-sig", errors="replace") if log.exists() else ""
            if process.poll() is not None or re.search(end, text) and (not picture or picture.exists()):
                time.sleep(2)  # the last file may still be open
                break
            time.sleep(1)
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(timeout=20)
    if not re.search(end, text):
        print(f"FAIL: no line with {end}, see {log}")
    return text


def panes(car, limit):
    import numpy as np
    from fvc import read
    source = (ROOT / "Source/Shadyport/Visuals/Vehicles/ShadyportFleetMeshes.cpp").read_text(encoding="utf-8")
    known = re.search(r'\{"%s",2,([\d.]+)f' % car, source)
    if not limit and not known:
        raise SystemExit("Two-door cars only. For a car not registered yet, give --limit: the script prints the gap to choose it from.")
    limit = limit or float(known[1])
    failed = False
    for level in ("", "LOD1", "LOD2"):
        pivot, sections = read(ROOT / f"Content/Shadyport/Fleet/{car}{level}.fvc")["Body"]
        glass = np.vstack([v[:, :3].reshape(-1, 3, 3) for slot, v in sections if slot == "window"]) + pivot
        middle = glass.mean(1)
        reach = abs(middle[:, 1]) + middle[:, 2] / 2
        pane = np.where(middle[:, 0] > 0, 1, np.where(reach > limit, np.where(middle[:, 1] < 0, 16, 32), 2))
        ids = {}
        faces = [[ids.setdefault(tuple(p), len(ids)) for p in face.round(2)] for face in glass]
        group = list(range(len(ids)))

        def root(a):
            while group[a] != a:
                a = group[a]
            return a
        for a, b, c in faces:
            group[root(a)] = root(b)
            group[root(b)] = root(c)
        piece = np.array([root(face[0]) for face in faces])
        split = sum(len(set(pane[piece == k])) > 1 for k in set(piece))
        rear, quarter = reach[pane == 2], reach[pane >= 16]
        gap = f"rear window up to {rear.max():.1f}" if len(rear) else "no rear window in the body"
        gap += f", quarter panes from {quarter.min():.1f}" if len(quarter) else ", no quarter panes"
        failed |= bool(split)
        print(f"PANES {'FAIL' if split else 'PASS'} {car} {level or 'LOD0'} limit {limit}: {gap}, {split} pieces of glass split")
    return failed


def heads(car):
    base, failed = unreal.Process.__init__, False
    for hero in range(2):
        def start(self, *a, _hero=hero):
            base(self, *a, f"-StreetHero={_hero}")
        unreal.Process.__init__ = start
        out = folder(f"{car}-heads-{hero}")
        module()
        try:
            unreal.run(EDITOR, out, "drive", 18655, car)
        except Exception as error:
            print(f"hero {hero}: {error}")
            failed = True
        log = out / "drive.log"
        lines = [x for x in log.read_text(encoding="utf-8-sig", errors="replace").splitlines() if "HEADROOM" in x] if log.exists() else []
        for line in lines:
            print(hero, line[line.index("HEADROOM"):])
        failed |= not lines or any("HEADROOM FAIL" in x for x in lines)
    return failed


def garage(car, number, photo):
    out = folder(f"{car}-garage-{'list' if photo else 'city'}")
    picture = out / "list.png"
    picture.unlink(missing_ok=True)
    extra = [f"-ShadyportGarageShot={picture.as_posix()}"] if photo else []
    text = game(out, "/Game/Shadyport/Maps/Menu?Base", r"SHADYPORT_GARAGE_TEST menu=1" if photo else r"SHADYPORT_GARAGE_TEST (PASS|FAIL)", 170,
                "-RenderOffscreen", "-windowed", "-ResX=1280", "-ResY=720", "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
                "-ExecCmds=t.MaxFPS 45", f"-ShadyportGarageTest={number}", *extra, picture=picture if photo else None)
    lines = [x[x.index("SHADYPORT_GARAGE_TEST"):] for x in text.splitlines() if "SHADYPORT_GARAGE_TEST" in x]
    print(*lines, sep="\n")
    if photo:
        print(picture if picture.exists() else "FAIL: no picture")
        return not picture.exists()
    return not any(" PASS" in x for x in lines)


def roads(car, number):
    from bay_road_routes import segments
    out = folder(f"{car}-roads")
    (out / "routes.txt").write_text(segments())
    text = game(out, "/Game/Shadyport/Maps/PortoGaia?Admin?Profile=1", "BROAD_DONE", 500, "-NullRHI", "-NorthTrace",
                "-ExecCmds=t.MaxFPS 45,Shadyport.TestBayRoads", f"-BayRoads={out / 'routes.txt'}", f"-RoadModel={number}")
    found = re.findall(r"BROAD (\d+) (\S+) ([01]) (\w+)(.*)", text)
    bad = [x for x in found if x[3] != "PASS"]
    print(f"ROADS {car}: {len(found) - len(bad)} of {len(found)}")
    for x in bad[:12]:
        print("  ", *x)
    return bool(bad) or not found


def rows(name, checks):
    out, failed = folder(name), False
    for check in checks or CHECKS:
        result = subprocess.run([sys.executable, "-B", str(ROOT / "Tests/console_check.py"), f"Shadyport.{check}", *CHECKS[check].split()],
                                cwd=ROOT, capture_output=True, text=True, errors="replace")
        place = re.search(r"rows, \d+ failed, (.+)", result.stdout)
        now = (Path(place[1].strip()) / "rows.txt").read_text(encoding="utf-8").splitlines() if place else []
        if not now:
            print(check, "FAIL: no rows", result.stdout[-300:], result.stderr[-300:])
            failed = True
            continue
        before, bad = out / f"{check}.txt", sum("FAIL" in x for x in now)
        if not before.exists():
            before.write_text("\n".join(now) + "\n", encoding="utf-8")
            print(f"{check}: {len(now)} rows kept, {bad} FAIL", flush=True)
            continue
        old = before.read_text(encoding="utf-8").splitlines()
        lost = [x for x in old if x not in set(now)]
        new = [x for x in now if x not in set(old)]
        print(f"{check}: before {len(old)}, now {len(now)}, older rows missing or changed {len(lost)}, new {len(new)}, FAIL {bad}", flush=True)
        for x in lost[:6]:
            print("   -", x[:220])
        for x in ([x for x in new if "FAIL" in x] or new)[:4]:
            print("   +", x[:220])
        failed |= bool(lost)
    return failed


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("what", choices=("panes", "heads", "garage", "city", "roads", "rows"))
    a.add_argument("name", help="Car slug, or the folder in output/ for rows")
    a.add_argument("--limit", type=float, help="panes: |Y|+Z/2 in cm that separates quarter panes from the rear window")
    a.add_argument("--check", nargs="*", choices=CHECKS, help="rows: only these")
    a = a.parse_args()
    if a.what != "rows" and a.name not in unreal.CARS:
        a.error(f"{a.name} is not in CARS of Tests/auroch_unreal.py")
    if a.what != "panes" and not os.environ.get("SHADYPORT_IN_QUEUE"):
        a.error("Use Tools/RunTest.py to reserve a place")
    number = unreal.CARS[a.name][0] if a.what != "rows" else 0
    failed = {"panes": lambda: panes(a.name, a.limit), "heads": lambda: heads(a.name), "garage": lambda: garage(a.name, number, True),
              "city": lambda: garage(a.name, number, False), "roads": lambda: roads(a.name, number), "rows": lambda: rows(a.name, a.check)}[a.what]()
    raise SystemExit(bool(failed))


if __name__ == "__main__":
    main()
