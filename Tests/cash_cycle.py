"""Exercise the cash table in a rendered standalone TestZone session.

Run with: python Tools/RunTest.py -n 1 -- Tests/cash_cycle.py --capture
"""

import argparse
import json
import os
from pathlib import Path
from shadyport_editor import run_game
import re
import subprocess
import tempfile
import winreg

from shadyport_output import OUTPUT


ROOT = OUTPUT.parent
PROJECT = ROOT / "Shadyport.uproject"
TESTZONE = "/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit"
# Step, table, pocket and stacks on the table. The last step fills the backpack from a full table.
EXPECTED = [(1, 0, 200000, 0), (2, 0, 250000, 0), (3, 0, 265000, 0), (4, 0, 630000, 0)]
FUNDS = 2100000 + 630000


def find_engine():
    if engine := os.environ.get("UE_ROOT"):
        return Path(engine)
    version = json.loads(PROJECT.read_text(encoding="utf-8-sig"))["EngineAssociation"]
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, rf"SOFTWARE\EpicGames\Unreal Engine\{version}") as key:
        return Path(winreg.QueryValueEx(key, "InstalledDirectory")[0])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine-root", type=Path, help="Override the Unreal Engine installation")
    parser.add_argument("--skin", action="store_true", help="Record the visible body every frame for amplitudes.py and skin.py")
    parser.add_argument("--capture", action="store_true", help="Save full and empty table screenshots")
    parser.add_argument("--timeout", type=int, default=240, help="Unreal process timeout in seconds")
    args = parser.parse_args()
    if not os.environ.get("SHADYPORT_IN_QUEUE"):
        parser.error("Use python Tools/RunTest.py -n 1 -- Tests/cash_cycle.py")
    try:
        editor = (args.engine_root or find_engine()) / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
    except OSError as error:
        parser.error(f"Cannot find Unreal Engine: {error}")
    if not editor.is_file():
        parser.error(f"Missing editor: {editor}")

    output = OUTPUT / "cash-cycle"
    output.mkdir(parents=True, exist_ok=True)
    run = Path(tempfile.mkdtemp(prefix="run-", dir=output))
    log = run / "cash-cycle.log"
    command = [
        str(editor), str(PROJECT), TESTZONE, "-game", "-CashProbe",
        "-unattended", "-nosplash", "-nop4", "-NoSound", "-NoLiveCoding", "-NoAnalytics",
        "-NoCrashDialog", "-NoSteam", "-NoSaveConfig", "-multiprocess", "-NoAssetRegistryCacheWrite", "-forcelogflush", "-RenderOffscreen",
        "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
        "-windowed", "-ResX=1280", "-ResY=720", "-ExecCmds=t.MaxFPS 60",
        f"-abslog={log}", f"-UserDir={run / 'user'}",
    ]
    if args.skin:
        command.extend(["-PoseDrawn", "-PoseEveryFrame", f"-CashProbeSkin={run}"])
    command.extend(os.environ.get('CASH_EXTRA','').split())
    if args.capture:
        command.append(f"-CashProbeShots={run}")
    print(f"Cash cycle output: {run}", flush=True)
    try:
        result = run_game(command, cwd=ROOT, timeout=args.timeout,
                                creationflags=subprocess.CREATE_NO_WINDOW)
    except subprocess.TimeoutExpired as error:
        raise SystemExit(f"Unreal timed out after {args.timeout}s. See {log}") from error

    contents = log.read_text(encoding="utf-8-sig", errors="replace") if log.is_file() else ""
    samples = re.findall(r"CASH_PROBE CHECK step=(\d+) table=(\d+) pocket=(\d+) pile=(\d+)", contents)
    actual = [tuple(map(int, sample)) for sample in samples]
    deltas = [int(value) for value in re.findall(r"CASH_TRANSFER delta=(-?\d+)", contents)]
    good = actual[:-1] == EXPECTED and len(actual) == 5
    if good:
        _, table, pocket, stacks = actual[-1]
        good = table < 2100000 and table + pocket == FUNDS and stacks == table // 50000 and sum(deltas) == -pocket
    if (result.returncode or "CASH_PROBE PASS" not in contents or "CASH_PROBE FAIL" in contents
            or not good):
        raise SystemExit(f"Cash cycle failed (Unreal exit {result.returncode}, checkpoints {actual}, "
                         f"deltas {deltas}). See {log}")
    if args.capture:
        for name in ("full-table.png", "empty-table.png", "after-full.png"):
            shot = run / name
            if not shot.is_file() or not shot.stat().st_size:
                raise SystemExit(f"Missing screenshot {shot}")
    print("PASS TestZone cash pickup: full table by default, one press for each pile, and a full table into a full backpack")


if __name__ == "__main__":
    main()
