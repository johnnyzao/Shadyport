"""Run one TestZone console check in a Development game without a window and keep its lines.

python Tools/RunTest.py -n 1 -- Tests/console_check.py Shadyport.TestRoadDynamics ROAD --rows 99
The exit code is 1 with any FAIL line or fewer rows than expected.
"""
import argparse
import re
import subprocess
import time
from datetime import datetime
from pathlib import Path

from shadyport_editor import launch_game
from shadyport_output import OUTPUT

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command")
    parser.add_argument("tag", nargs="+", help="First words of the result lines, such as ROAD")
    parser.add_argument("--rows", type=int, default=1)
    parser.add_argument("--quiet", type=float, default=25, help="Seconds without a new row that end the run")
    parser.add_argument("--seconds", type=float, default=900)
    parser.add_argument("--engine-root", type=Path, default=Path("E:/EpicGames/UE_5.9"))
    args = parser.parse_args()
    out = OUTPUT / datetime.now().strftime(f"check-{args.command.split('.')[-1]}-%Y%m%d-%H%M%S")
    out.mkdir(parents=True)
    log = out / "game.log"
    game = launch_game(
        [str(args.engine_root / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"), str(ROOT / "Shadyport.uproject"),
         "/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1", "-game", "-nullrhi", "-ModelContextProtocolPort=18671",
         f"-ExecCmds={args.command}", "-nosplash", "-nop4", "-NoSound", "-NoLiveCoding", "-NoAnalytics", "-NoSteam", "-NoSaveConfig",
         "-unattended", "-multiprocess", "-NoAssetRegistryCacheWrite", "-NoCrashDialog", "-forcelogflush", f"-abslog={log}",
         f"-UserDir={out / 'Profile'}"], cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
    pattern = re.compile(r"LogTemp: (?:Display: |Error: |Warning: )?((?:" + "|".join(map(re.escape, args.tag)) + r") .*)")
    rows, started, last = [], time.monotonic(), time.monotonic()
    try:
        while game.poll() is None and time.monotonic() - started < args.seconds:
            time.sleep(1)
            found = pattern.findall(log.read_text(encoding="utf-8-sig", errors="replace")) if log.exists() else []
            if len(found) != len(rows):
                rows, last = found, time.monotonic()
            if rows and time.monotonic() - last > args.quiet:
                break
    finally:
        if game.poll() is None:
            game.terminate()
            game.wait(timeout=20)
    (out / "rows.txt").write_text("\n".join(rows) + "\n", encoding="utf-8")
    failed = [row for row in rows if "FAIL" in row]
    print(*failed[:40], sep="\n")
    print(f"{args.command}: {len(rows)} rows, {len(failed)} failed, {out}")
    raise SystemExit(bool(failed) or len(rows) < args.rows)


if __name__ == "__main__":
    main()
