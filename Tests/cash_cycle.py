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
EXPECTED = [
    (1, 2050000, 50000, 41),
    (2, 1850000, 250000, 37),
    (3, 1600000, 350000, 32),
    (4, 715000, 400000, 14),
    (5, 0, 415000, 0),
    (6, 2050000, 465000, 41),
]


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
    expected_deltas = [-50000] * 8 + [-15000, -50000]
    if (result.returncode or "CASH_PROBE PASS" not in contents or "CASH_PROBE FAIL" in contents
            or actual != EXPECTED or deltas != expected_deltas):
        raise SystemExit(f"Cash cycle failed (Unreal exit {result.returncode}, checkpoints {actual}, "
                         f"deltas {deltas}). See {log}")
    if args.capture:
        for name in ("full-table.png", "one-taken.png", "short-table.png", "empty-table.png"):
            shot = run / name
            if not shot.is_file() or not shot.stat().st_size:
                raise SystemExit(f"Missing screenshot {shot}")
    print("PASS TestZone cash pickup: full table by default, 465,000 picked up from stacks and loose bundles, and one refill")


if __name__ == "__main__":
    main()
