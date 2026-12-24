"""Seats in a car with two machines: an empty wheel stays empty until somebody picks it.

Run: python Tests/seats_network.py [--lag 120] [--keep DIR]
The client presses the real keys and the host checks the seats. --keep stores the two HUD captures.
"""
from argparse import ArgumentParser
from pathlib import Path
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
import winreg
from shadyport_editor import launch_game

ROOT = Path(__file__).resolve().parents[1]
parser = ArgumentParser()
parser.add_argument("--engine-root", default=os.environ.get("UE_ROOT"))
parser.add_argument("--port", type=int, default=18533)
parser.add_argument("--lag", type=int, default=0, help="Extra packet delay in ms on both machines.")
parser.add_argument("--keep", help="Folder inside output/ for the captures.")
parser.add_argument("--headless", action="store_true", help="Run the aim pair without rendering.")
parser.add_argument("--aim-pair", action="store_true", help="Aim beyond a nearer owned car at a boot and a door.")
args = parser.parse_args()
if not args.engine_root:
    version = json.loads((ROOT / "Shadyport.uproject").read_text(encoding="utf-8-sig"))["EngineAssociation"]
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, rf"SOFTWARE\EpicGames\Unreal Engine\{version}") as key:
        args.engine_root = winreg.QueryValueEx(key, "InstalledDirectory")[0]
editor = Path(args.engine_root) / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
output = ROOT / "output"
output.mkdir(exist_ok=True)
out = Path(tempfile.mkdtemp(prefix="lugares-rede-", dir=output))
peers = {}
HOST = ["wind_start", "wind_ready", "spark_start", "spark_ready",
        "ignition_forward", "ignition_reverse", "ignition_ready",
        "driver_left", "passenger_stays", "key_takes_wheel", "key_goes_back", "outsider_gets_first_free",
        "taken_seat_refused", "click_moves", "driver_moves_while_rolling", "empty_wheel_stays_empty",
        "seat_reload_starts", "seat_reload_fills", "seat_supplies", "seat_refuses_repair_kit",
        "seat_number_takes_pistol", "seat_number_takes_rifle", "seat_damage_interrupts"]
CLIENT = ["number_needs_picker", "picker_opens", "pointer_speed", "picker_closes", "taken_click_ignored",
          "bar_marks_rifle", "bar_marks_pistol", "bar_shows_interruption"]


if args.aim_pair:
    HOST = ["far_boot", "far_driver"]
    CLIENT = ["bumper_not_lid", "nearer_owned_car", "far_inventory", "far_ride"]


def start(who, url, *extra):
    options = ["-game", "-ShadyportSeatTest", "-unattended", "-nosplash", "-nop4", "-NoSound", "-NoLiveCoding",
               "-NoAnalytics", "-NoSteam", "-NoSaveConfig", "-multiprocess", "-NoAssetRegistryCacheWrite",
               "-NoCrashDialog", "-forcelogflush", f"-ModelContextProtocolPort={args.port + 10 + len(peers)}",
               f"-UserDir={out / who}", f"-abslog={out / (who + '.log')}"]
    if args.aim_pair:
        options.append("-VehicleAimPair")
    if args.lag:
        options.append(f"-PktLag={args.lag}")
    peers[who] = launch_game([str(editor), str(ROOT / "Shadyport.uproject"), url, *options, *extra],
                                  cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)


def log(who):
    path = out / f"{who}.log"
    return path.read_text(encoding="utf-8-sig", errors="replace") if path.exists() else ""


def wait(who, pattern, seconds):
    end = time.monotonic() + seconds
    while not re.search(pattern, log(who)):
        for name, process in peers.items():
            if process.poll() is not None:
                raise RuntimeError(f"{name} exited")
        if time.monotonic() > end:
            raise TimeoutError(f"{who}: {pattern}")
        time.sleep(.5)


passed = False
try:
    start("host", "/Game/Shadyport/Maps/TestZone?listen?Admin?Profile=1", "-NullRHI", f"-port={args.port}", "-MULTIHOME=127.0.0.1")
    wait("host", rf"listening on port {args.port}", 300)
    start("guest", f"127.0.0.1:{args.port}?Profile=1", "-NullRHI" if args.aim_pair and args.headless else "-RenderOffscreen", "-windowed", "-ResX=1600", "-ResY=900",
          "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384", "-ExecCmds=t.MaxFPS 45", f"-SeatShot={out / 'lugares.png'}")
    wait("host", r"SEAT_TEST (done|FAIL spawn)", 120 if args.aim_pair else 400)
    lines = re.findall(r"SEAT_(?:TEST|CLIENT) .*", log("host") + log("guest"))
    print("\n".join(lines))
    missing = [name for name in HOST + CLIENT if not any(f" ok {name}" in line for line in lines)]
    if missing or any(" FAIL" in line for line in lines):
        raise AssertionError(f"missing or failed: {missing}")
    if args.keep:
        folder = (output / args.keep).resolve()
        if output.resolve() not in folder.parents:
            raise ValueError("--keep must stay inside output/")
        folder.mkdir(parents=True, exist_ok=True)
        for shot in out.glob("*.png"):
            shutil.copy2(shot, folder / shot.name)
    passed = True
    print(f"PASS {len(HOST) + len(CLIENT)} seat checks, lag {args.lag} ms")
finally:
    if not passed:
        for who in peers:
            print(who, *[line for line in log(who).splitlines() if re.search(r"SEAT_|Fatal|Assertion|Join|Network", line)][-12:], sep="\n  ")
    for process in peers.values():
        if process.poll() is None:
            process.kill()
            process.wait()
    if args.aim_pair:
        print(f"Network evidence: {out}")
    else:
        for _ in range(20):
            shutil.rmtree(out, ignore_errors=True)
            if not out.exists():
                break
            time.sleep(.5)
sys.exit(0 if passed else 1)
