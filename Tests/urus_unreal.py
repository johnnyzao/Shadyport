"""Run the Urus Development probes in menu/home, PÃ¡tio and BaÃ­a.

python Tools/RunTest.py -n 2 -- Tests/Urus.ps1
For one standalone mode the Testar reservation may use -n 1.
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
BAY = "/Game/Shadyport/Maps/Baia?Profile=1"
ANGLES = ("front-left", "side", "rear-right", "front")
SHOTS = {
    "compare": {f"{model}-{view}" for model in ("urus", "lambo", "mare", "apex") for view in ANGLES},
    "details": {f"urus-{view}" for view in (
        "bonnet", "front-light-left", "front-light-right", "left-windows", "right-windows",
        "rear-light-left", "rear-light-right", "front-left-arch", "rear-right-arch", "rear-hatch")},
    "panels": {f"urus-{view}" for view in ("driver", "passenger", "rear-left", "rear-right", "boot-open", "hood-open")},
    "tyres": {f"wheel-{i}-{side}" for i in range(4) for side in ("left", "right")},
    "drive": {"live-open", "solo-driver", "solo-passenger", "solo-rear", "dented-and-broken"},
    "admin": {"k-urus-entry", "k-urus-spawn"},
    "bay": {f"urus-{view}" for view in ANGLES},
    "network": {"host-passenger", "host-rear", "client-passenger", "client-rear"},
}


class Process:
    def __init__(self, editor, out, mode, name, url, *extra):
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
             f"-UrusTest={mode}", f"-UrusShots={out.name}", *(["-UrusLab"] if lab else []), *extra],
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
                if f"URUS_TEST FAIL mode={mode} " in line:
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


def verify_shots(out, mode):
    expected = {f"{mode}-{name}.png" for name in SHOTS[mode]}
    for name in sorted(expected):
        path = out / name
        if not path.is_file() or path.stat().st_size < 4096:
            raise AssertionError(f"Missing or incomplete screenshot {path}")
        with path.open("rb") as png:
            header = png.read(24)
        if header[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", header[16:24]) != (1280, 720):
            raise AssertionError(f"Wrong screenshot size or format {path}")
    print(f"PASS {mode}: {len(expected)} captures", flush=True)


def run(editor, out, mode, port):
    processes = []
    try:
        if mode == "network":
            host = Process(editor, out, mode, "host", TESTZONE + "?listen", f"-port={port}", "-MULTIHOME=127.0.0.1")
            processes.append(host)
            host.wait_for(f"listening on port {port}", 150, mode)
            guest = Process(editor, out, mode, "guest", f"127.0.0.1:{port}?Profile=1")
            processes.append(guest)
        else:
            url = {"admin": HOME, "bay": BAY}.get(mode, TESTZONE)
            processes.append(Process(editor, out, mode, mode, url))
        for process in processes:
            print(process.wait_for(f"URUS_TEST PASS mode={mode} ", 180, mode), flush=True)
        if mode != "network":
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
        verify_shots(out, mode)
    finally:
        for process in processes:
            process.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine-root", type=Path, required=True)
    parser.add_argument("--mode", choices=["all", *SHOTS], default="all")
    parser.add_argument("--lab", action="store_true")
    parser.add_argument("--port", type=int, default=18653)
    parser.add_argument("--dry-run", action="store_true", help="List expected modes and PNG counts without opening Unreal")
    args = parser.parse_args()
    modes = list(SHOTS) if args.mode == "all" else [args.mode]
    if args.dry_run:
        for mode in modes:
            print(f"{mode}: {len(SHOTS[mode])} PNG, {2 if mode == 'network' else 1} process(es)")
        return
    if not os.environ.get("SHADYPORT_TESTAR"):
        parser.error("Use Tools/RunTest.py to reserve the Unreal test slots")
    editor = args.engine_root / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
    if not editor.is_file():
        parser.error(f"Development editor executable missing: {editor}")
    prefix = "urus-lab-" if args.lab else "urus-unreal-"
    out = OUTPUT / datetime.now().strftime(prefix+"%Y%m%d-%H%M%S-%f")
    out.mkdir(parents=True)
    print(out, flush=True)
    failures = []
    for mode in modes:
        try:
            run(editor, out, mode, args.port)
        except (RuntimeError, TimeoutError, AssertionError, OSError, subprocess.TimeoutExpired) as error:
            print(f"FAIL {mode}: {error}", flush=True)
            failures.append(mode)
    if failures:
        raise SystemExit(f"URUS_UNREAL FAIL {', '.join(failures)}")
    print("URUS_UNREAL PASS")


if __name__ == "__main__":
    main()
