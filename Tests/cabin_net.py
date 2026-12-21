"""Two-process regression for seated character replication and network smoothing.

Run with: python Tools/RunTest.py -n 2 -- Tests/cabin_net.py [--lag MS]
The host runs the automated CabinTrial after the observer connects. Samples are
read from the observer log and checked for stable attached mesh/head transforms.
"""
from argparse import ArgumentParser
from pathlib import Path
from shadyport_editor import launch_game
import json
import os
import re
import subprocess
import sys
import tempfile
import time
import winreg

ROOT = Path(__file__).resolve().parents[1]
p = ArgumentParser()
p.add_argument("--engine-root", default=os.environ.get("UE_ROOT"))
p.add_argument("--port", type=int, default=18627)
p.add_argument("--lag", type=int, default=0)
p.add_argument("--keep-logs", action="store_true")
a = p.parse_args()
if not a.engine_root:
    version = json.loads((ROOT / "Shadyport.uproject").read_text(encoding="utf-8-sig"))["EngineAssociation"]
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, rf"SOFTWARE\EpicGames\Unreal Engine\{version}") as key:
        a.engine_root = winreg.QueryValueEx(key, "InstalledDirectory")[0]
editor = Path(a.engine_root) / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
out = Path(tempfile.mkdtemp(prefix="cabin-net-", dir=ROOT / "output"))
processes = {}


def start(role, travel, host=False):
    opts = ["-game", "-NoSound", "-nosplash", "-nop4", "-NoLiveCoding", "-unattended", "-NoSteam",
            "-NoAnalytics", "-NoCrashDialog", "-forcelogflush", "-multiprocess", "-NoSaveConfig",
            "-NoAssetRegistryCacheWrite", f"-ModelContextProtocolPort={a.port + 10 + len(processes)}",
            f"-UserDir={out / role}", f"-abslog={out / (role + '.log')}"]
    if host:
        opts += [f"-port={a.port}", "-MULTIHOME=127.0.0.1", "-NullRHI", "-CabinProbe", "-ExecCmds=t.MaxFPS 60"]
    else:
        opts += ["-RenderOffscreen", "-windowed", "-ResX=960", "-ResY=540", "-ExecCmds=t.MaxFPS 45",
                 "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384", "-CabinProbe"]
    if a.lag:
        opts.append(f"-PktLag={a.lag}")
    processes[role] = launch_game([str(editor), str(ROOT / "Shadyport.uproject"), travel, *opts],
                                       cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)


def log(role):
    f = out / f"{role}.log"
    return f.read_text(encoding="utf-8-sig", errors="replace") if f.exists() else ""


def wait(pattern, seconds):
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        for role, proc in processes.items():
            if proc.poll() is not None:
                raise RuntimeError(f"{role} exited")
            if re.search(r"Fatal error|Assertion failed|Ensure condition failed|Network Failure", log(role)):
                raise RuntimeError(f"{role} reported a fatal/ensure/network error")
        if re.search(pattern, log("host")):
            return
        time.sleep(.5)
    raise TimeoutError(pattern)


passed = False
try:
    start("host", f"/Game/Shadyport/Maps/TestZone?listen?Admin?Profile=1", True)
    wait(rf"listening on port {a.port}", 300)
    start("observer", f"127.0.0.1:{a.port}?Profile=2")
    wait(r"CABIN_TRIAL DONE", 240)
    samples = re.findall(r"CABIN seat=(-?\d+) attached=(\d+) smooth=(-?\d+) speed=([-\d.]+) mesh=([-\d.,]+) head=([-\d.,]+) turn=([-\d.]+) slip=([-\d.]+)", log("observer"))
    if not samples:
        raise AssertionError("observer produced no CABIN samples")
    parsed = [(int(s), int(att), int(sm), float(v), [float(x) for x in m.split(",")],
               [float(x) for x in h.split(",")], float(turn), float(slip)) for s, att, sm, v, m, h, turn, slip in samples]
    seated = [x for x in parsed if x[0] in (0, 1)]
    if not any(x[0] == 0 for x in seated) or not any(x[0] == 1 for x in seated):
        raise AssertionError("trial must cover driver and passenger")
    if any(x[1] != 1 or x[2] != 0 for x in seated):
        raise AssertionError("seated observer samples must stay attached with smoothing disabled")
    def delta(before, after):
        diff = [abs(x-y) for x, y in zip(before, after)]
        return max(diff[:3]), max(abs((v+180)%360-180) for v in diff[3:])

    for seat in (0, 1):
        rows = [x for x in seated if x[0] == seat]
        if len(rows) < 10:
            raise AssertionError(f"seat {seat}: insufficient frames")
        movement = [delta(rows[0][5], row[5]) for row in rows]
        print(f"seat {seat}: {len(rows)} frames, speed {min(r[3] for r in rows)}..{max(r[3] for r in rows)}, "
              f"max head change {max(d[0] for d in movement):.4f} cm / {max(d[1] for d in movement):.4f} deg")
        if not any(abs(r[3]) > 10 for r in rows):
            raise AssertionError(f"seat {seat}: no moving samples")
        for row in rows:
            if max(delta(rows[0][4], row[4])) > 0.05:
                raise AssertionError(f"seat {seat}: mesh relative transform jumped")
            if max(delta(rows[0][5], row[5])) > 0.05:
                raise AssertionError(f"seat {seat}: head drifted from initial pose")
    driver = [x for x in seated if x[0] == 0]
    if not (min(r[3] for r in driver) < 1 and max(r[3] for r in driver) > 100 and
            min(r[6] for r in driver) < 0 < max(r[6] for r in driver) and max(abs(r[7]) for r in driver) > 1):
        raise AssertionError("missing parked, acceleration, turns or slip")
    foot = parsed[1+max(i for i, row in enumerate(parsed) if row[0] >= 0):]
    if not any(x[0] == -1 and x[1] == x[2] == 1 and x[3] > 10 for x in foot):
        raise AssertionError("after dismount smoothing was not restored")
    print(f"PASS {len(parsed)} observer samples, driver/passenger, stable seated transforms, smoothing restored (lag {a.lag} ms)")
    passed = True
finally:
    if not passed or a.keep_logs:
        print(f"Logs {out}")
    for proc in processes.values():
        if proc.poll() is None:
            proc.kill()
            proc.wait()
    if passed and not a.keep_logs:
        import shutil
        shutil.rmtree(out, ignore_errors=True)
sys.exit(0 if passed else 1)

