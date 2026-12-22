"""Run the Auroch Development probes in menu/home, PÃ¡tio and BaÃ­a.

python Tools/RunTest.py -n 2 -- Tests/Auroch.ps1
For one standalone mode the queue reservation may use -n 1.
--car takes any car with door parts, see CARS and AShadyportCar::HasDoorParts.
"""
import argparse
from datetime import datetime
import os
from pathlib import Path
import struct
import subprocess
import time

from shadyport_output import OUTPUT
from shadyport_editor import launch_game


ROOT = Path(__file__).resolve().parents[1]
TESTZONE = "/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1"
HOME = "/Game/Shadyport/Maps/Menu?game=/Script/Shadyport.ShadyportHomeMode"
BAY = "/Game/Shadyport/Maps/PortoGaia?Profile=1"
MARINA = "/Game/Shadyport/Maps/Marina?Profile=1"
ANGLES = ("front-left", "side", "rear-right", "front")
CARS = {"auroch": (10, ("lambo", "tartan")), "tartan": (11, ("auroch", "lambo")), "stern": (12, ("auroch", "lambo")), "nightline": (13, ("auroch", "lambo")), "kouki": (14, ("auroch", "lambo")), "sopra": (15, ("auroch", "lambo")), "rennard": (16, ("auroch", "lambo")), "proxity": (17, ("auroch", "lambo")), "ironhorn": (18, ("auroch", "lambo"))}  # garage ID and the cars it is compared with
SHOTS = {
    "compare": {f"{model}-{view}" for model in ("auroch", "lambo", "tartan") for view in ANGLES},
    "details": {f"auroch-{view}" for view in (
        "bonnet", "front-light-left", "front-light-right", "left-windows", "right-windows",
        "rear-light-left", "rear-light-right", "front-left-arch", "rear-right-arch", "rear-hatch")},
    "panels": {f"auroch-{view}" for view in ("driver", "passenger", "rear-left", "rear-right", "boot-open", "hood-open")},
    "tyres": {f"wheel-{i}-{side}" for i in range(4) for side in ("left", "right")},
    "drive": {"live-open", "solo-driver", "solo-passenger", "solo-rear", "dented-and-broken"},
    "steer": {"left", "centre", "right"},
    "admin": {"k-auroch-entry", "k-auroch-spawn"},
    "bay": {f"auroch-{view}" for view in ANGLES},
    "marina": {f"auroch-{view}" for view in ANGLES},
    "hatch": {f"auroch-{view}" for view in ("closed-whole", "open-whole", "open-broken", "closed-broken")},
    "far": {f"auroch-{view}" for view in ANGLES},
    "colours": {f"auroch-{paint}-{view}" for paint in ("sea", "amber", "slate") for view in ("front-left", "rear-right", "side")},
    "network": {"host-passenger", "host-rear", "client-passenger", "client-rear"},
    "sides": {"host-in-right", "host-out-right", "host-in-left", "host-out-left", "client-right", "client-left"},
    "cargo": {"host-luggage", "client-luggage", "host-engine", "client-engine"},
}

TWO_SEATS = ("nightline", "kouki", "sopra", "rennard", "proxity")
REAR = {"solo-rear", "host-rear", "client-rear"}  # nobody sits behind in those
PAIRS = ("network", "sides", "cargo")  # a host and a guest


def shots(mode, car):
    if car in TWO_SEATS:
        return {name.replace("auroch", car) for name in SHOTS[mode] if mode != "compare" and name not in REAR} or {
            f"{model}-{view}" for model in (car, *CARS[car][1]) for view in ANGLES}
    if car == "auroch":
        return SHOTS[mode]
    if mode == "compare":
        return {f"{model}-{view}" for model in (car, *CARS[car][1]) for view in ANGLES}
    return {name.replace("auroch", car) for name in SHOTS[mode]}


class Process:
    def __init__(self, editor, out, mode, name, url, car, *extra):
        self.log = out / f"{name}.log"
        lab = out.name.startswith("urus-lab-")
        mcp = (18674 if lab else 18664) + int(name == "guest")
        self.process = launch_game(
            [str(editor), str(ROOT / "Shadyport.uproject"), url, "-game",
             f"-ModelContextProtocolPort={mcp}", "-RenderOffscreen", "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
             "-windowed", "-ResX=1280", "-ResY=720", "-ExecCmds=t.MaxFPS 45",
             "-nosplash", "-nop4", "-NoSound", "-NoLiveCoding", "-NoAnalytics", "-NoSteam",
             "-NoSaveConfig", "-unattended", "-multiprocess", "-NoAssetRegistryCacheWrite",
             "-NoCrashDialog", "-forcelogflush", f"-abslog={self.log}", f"-UserDir={out / name}",
             f"-AurochTest={mode}", f"-AurochCar={CARS[car][0]}", f"-AurochShots={out.name}", *(["-UrusLab"] if lab else []), *extra],
            cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW,
        )

    def text(self):
        if not self.log.exists():
            return ""
        return self.log.read_text(encoding="utf-8-sig", errors="replace")

    def wait_for(self, marker, seconds, mode):
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            log_text = self.text()
            for line in log_text.splitlines():
                if f"AUROCH_TEST FAIL mode={mode} " in line:
                    raise RuntimeError(f"{self.log.name} {line}")
                if marker in line:
                    return line.strip()
            if self.process.poll() is not None:
                raise RuntimeError(f"{self.log.name} exited {self.process.returncode} before {marker}")
            time.sleep(.35)
        raise TimeoutError(f"{self.log.name} did not report {marker}")

    def close(self):
        if self.process.poll() is None:
            self.process.terminate()
            self.process.wait(timeout=15)


def verify_shots(out, mode, car):
    expected = {f"{mode}-{name}.png" for name in shots(mode, car)}
    for name in sorted(expected):
        path = out / name
        if not path.is_file() or path.stat().st_size < 4096:
            raise AssertionError(f"Missing or incomplete screenshot {path}")
        with path.open("rb") as png:
            header = png.read(24)
        if header[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", header[16:24]) != (1280, 720):
            raise AssertionError(f"Wrong screenshot size or format {path}")
    print(f"PASS {mode}: {len(expected)} captures", flush=True)


def run(editor, out, mode, port, car):
    processes = []
    try:
        if mode in PAIRS:
            host = Process(editor, out, mode, "host", TESTZONE + ("?Alpha" if mode == "cargo" else "") + "?listen", car, f"-port={port}", "-MULTIHOME=127.0.0.1")
            processes.append(host)
            host.wait_for(f"listening on port {port}", 150, mode)
            guest = Process(editor, out, mode, "guest", f"127.0.0.1:{port}?Profile=1", car)
            processes.append(guest)
        else:
            url = {"admin": HOME, "bay": BAY, "marina": MARINA}.get(mode, TESTZONE)
            processes.append(Process(editor, out, mode, mode, url, car))
        for process in processes:
            print(process.wait_for(f"AUROCH_TEST PASS mode={mode} ", 180, mode), flush=True)
        if mode not in PAIRS:
            code = processes[0].process.wait(timeout=30)
            if code:
                raise RuntimeError(f"{mode} exited with code {code}")
        if out.name.startswith("urus-lab-"):
            for process in processes:
                log = process.text()
                for line in log.splitlines():
                    if "UrusLab" in line and ("Failed to compile" in line or "Default Material" in line):
                        raise AssertionError(line)
                for suffix in ("", "Bay"):
                    for level in ("", "LOD1", "LOD2"):
                        if "URUS_LAB geometry=UrusLab/lab"+suffix+level+"\n" not in log:
                            raise AssertionError(f"Missing lab geometry {suffix}{level}")
                for slot in ("Paint","Metal","Lights","Trim","Mirror","Grille","Rim"):
                    if "URUS_LAB surface=M_Lab"+slot not in log:
                        raise AssertionError(f"Missing lab surface {slot}")
        verify_shots(out, mode, car)
    finally:
        for process in processes:
            process.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine-root", type=Path, required=True)
    parser.add_argument("--mode", choices=["all", *SHOTS], default="all")
    parser.add_argument("--car", choices=CARS, default="auroch")
    parser.add_argument("--lab", action="store_true")
    parser.add_argument("--port", type=int, default=18653)
    parser.add_argument("--dry-run", action="store_true", help="List expected modes and PNG counts without opening Unreal")
    args = parser.parse_args()
    modes = list(SHOTS) if args.mode == "all" else [args.mode]
    if args.dry_run:
        for mode in modes:
            print(f"{mode}: {len(shots(mode, args.car))} PNG, {2 if mode in PAIRS else 1} process(es)")
        return
    if not os.environ.get("SHADYPORT_IN_QUEUE"):
        parser.error("Use Tools/RunTest.py to reserve the Unreal test slots")
    if args.lab and args.car != "auroch":
        parser.error("--lab belongs to the Auroch")
    editor = args.engine_root / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
    if not editor.is_file():
        parser.error(f"Development editor executable missing: {editor}")
    prefix = "urus-lab-" if args.lab else f"{args.car}-unreal-"
    out = OUTPUT / datetime.now().strftime(prefix+"%Y%m%d-%H%M%S-%f")
    out.mkdir(parents=True)
    print(out, flush=True)
    failures = []
    for mode in modes:
        try:
            run(editor, out, mode, args.port, args.car)
        except (RuntimeError, TimeoutError, AssertionError, OSError, subprocess.TimeoutExpired) as error:
            print(f"FAIL {mode}: {error}", flush=True)
            failures.append(mode)
    if failures:
        raise SystemExit(f"AUROCH_UNREAL FAIL {', '.join(failures)}")
    print("AUROCH_UNREAL PASS")


if __name__ == "__main__":
    main()
