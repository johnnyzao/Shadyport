"""Exercise the base and personal garage against an isolated Unreal server."""
from argparse import ArgumentParser
from pathlib import Path
import math
import os
import re
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
parser = ArgumentParser()
parser.add_argument("--engine-root", default=os.environ.get("UE_ROOT"))
parser.add_argument("--port", type=int, default=18429)
args = parser.parse_args()
if not args.engine_root:
    parser.error("Pass --engine-root or set UE_ROOT.")
editor = Path(args.engine_root) / "Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame-Cmd.exe"
if not editor.is_file():
    parser.error(f"Missing editor: {editor}")
out = ROOT / "output" / f"frota-rede-{time.strftime('%Y%m%d-%H%M%S')}"
out.mkdir(parents=True)
processes = {}
models = {
    1: ("bica", "Bica", 4, 0), 2: ("cais", "Cais", 4, 2),
    3: ("trovao", "Trovão", 6, 0), 4: ("vertice", "Vértice", 4, 0),
}


def launch(who, url, *extra):
    options = [
        "-game", "-NoSound", "-nosplash", "-nop4", "-NoLiveCoding", "-unattended",
        "-NoSteam", "-NoAnalytics", "-NoCrashDialog", "-forcelogflush", "-Multiprocess",
        "-windowed", "-ResX=960", "-ResY=600", "-ExecCmds=t.MaxFPS 35",
        f"-ModelContextProtocolPort={18741+len(processes)}",
        f"-UserDir={out / who}", f"-abslog={out / (who+'.log')}",
    ]
    processes[who] = subprocess.Popen(
        [str(editor), str(ROOT / "Fuga.uproject"), url, *options, *extra],
        cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW,
    )


def log(who):
    path = out / (who + ".log")
    return path.read_text(encoding="utf-8-sig", errors="replace") if path.exists() else ""


def wait(who, pattern, seconds=100):
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        matches = list(re.finditer(pattern, log(who), re.MULTILINE))
        if matches:
            print(who, matches[-1].group(0), flush=True)
            return matches[-1]
        if processes[who].poll() is not None:
            raise RuntimeError(f"{who} exited before {pattern!r}. Logs at {out}")
        time.sleep(.25)
    raise TimeoutError(f"{who} did not log {pattern!r}. Logs at {out}")


def send(who, text):
    path = out / (who + ".cmd")
    pending = path.with_suffix(".pending")
    pending.write_text(text, encoding="ascii")
    until = time.monotonic() + 2
    while True:
        try:
            pending.replace(path)
            return
        except PermissionError:
            if time.monotonic() >= until:
                raise
            time.sleep(.025)


def snapshot(who, index, label):
    send(who, "fleet " + label)
    model = re.escape(models[index][1])
    match = wait(who, rf"FUGA_FLEET_RIDE mark={label} own=1 driver=1 speed=(-?\d+) x=(-?\d+) y=(-?\d+) car={model}", 8)
    return int(match[2]), int(match[3])


try:
    launch("server", "/Game/Fuga/Maps/Baia", "-server", "-nullrhi",
           f"-port={args.port}", "-MULTIHOME=127.0.0.1")
    wait("server", rf"listening on port {args.port}")
    for indexes in [(1, 2), (3, 4)]:
        clients = {}
        for index in indexes:
            slug, _, _, _ = models[index]
            launch(slug, "/Game/Fuga/Maps/Mostruario?Base", "-RenderOffscreen",
                   f"-FugaBayProbe={out / (slug+'.cmd')}", f"-FugaBayFirst={args.port}", f"-FugaBayGarage={index}")
            clients[slug] = index
        for index in indexes:
            _, name, _, _ = models[index]
            wait("server", rf"FUGA_GARAGE network={index} car={re.escape(name)} east=0 bay=[^\r\n]+")
        for slug, index in clients.items():
            wait(slug, r"BAY_STATE job=0 players=2 ")
            for other in indexes:
                model, _, wheels, doors = models[other]
                wait(slug, rf"FUGA_FLEET selected={model} wheels={wheels} doors={doors} [^\r\n]*net=3")
            send(slug, "car on")
            time.sleep(.6)
            send(slug, "car off")
            before = snapshot(slug, index, "start")
            send(slug, "walk on")
            time.sleep(2.4)
            end = snapshot(slug, index, "moving")
            send(slug, "walk off")
            if math.dist(before, end) < 280:
                raise RuntimeError(f"{slug} did not drive away from its bay: {before} to {end}")
        for slug in clients:
            send(slug, "quit now")
        for slug in clients:
            if processes[slug].wait(20) != 0:
                raise RuntimeError(f"{slug} exited unsuccessfully")
        time.sleep(1)
    print(f"PASS: four vehicles selected in the base, replicated to both players and driven. Logs at {out}", flush=True)
finally:
    for process in reversed(list(processes.values())):
        if process.poll() is None:
            process.terminate()
            try:
                process.wait(8)
            except subprocess.TimeoutExpired:
                process.kill()
