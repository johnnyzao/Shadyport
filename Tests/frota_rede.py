"""Exercise the base and personal garage against an isolated Unreal server."""
from argparse import ArgumentParser
from pathlib import Path
import math
import os
import re
import shutil
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
parser = ArgumentParser()
parser.add_argument("--engine-root", default=os.environ.get("UE_ROOT"))
parser.add_argument("--port", type=int, default=18429)
parser.add_argument("--development", action="store_true", help="Use the Development editor build.")
parser.add_argument("--tidal", action="store_true", help="Run the Tidal GT and Bica pair only.")
args = parser.parse_args()
if not args.engine_root:
    parser.error("Pass --engine-root or set UE_ROOT.")
editor_name = "UnrealEditor-Cmd.exe" if args.development else "UnrealEditor-Win64-DebugGame-Cmd.exe"
editor = Path(args.engine_root) / "Engine/Binaries/Win64" / editor_name
if not editor.is_file():
    parser.error(f"Missing editor: {editor}")
output_root = (ROOT / "output").resolve()
output_root.mkdir(exist_ok=True)
out = Path(tempfile.mkdtemp(prefix="frota-rede-", dir=output_root))
processes = {}
speeds = {5: round(132 / .036), 6: 5500}  # SportSedan and Supercar, cm/s
models = {
    1: ("bica", "Bica", 4, 1), 2: ("cais", "Wharf", 4, 2),
    3: ("trovao", "Thunder", 6, 1), 4: ("vertice", "Apex", 4, 1),
    5: ("regente", "Regent", 4, 1), 6: ("mare", "Tidal GT", 4, 1),
}


def launch(who, url, *extra):
    options = [
        "-game", "-NoSound", "-nosplash", "-nop4", "-NoLiveCoding", "-unattended",
        "-NoSteam", "-NoAnalytics", "-NoCrashDialog", "-forcelogflush", "-Multiprocess",
        "-windowed", "-ResX=640", "-ResY=400", "-ExecCmds=r.ScreenPercentage 50,t.MaxFPS 35",
        f"-ModelContextProtocolPort={18741+len(processes)}",
        f"-UserDir={out / who}", f"-abslog={out / (who+'.log')}",
    ]
    processes[who] = subprocess.Popen(
        [str(editor), str(ROOT / "Shadyport.uproject"), url, *options, *extra],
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
            raise RuntimeError(f"{who} exited before {pattern!r}")
        time.sleep(.25)
    for line in log(who).splitlines():
        if "SHADYPORT_FLEET_" in line:
            print(line)
    raise TimeoutError(f"{who} did not log {pattern!r}")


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
    match = wait(who, rf"SHADYPORT_FLEET_RIDE mark={label} own=1 driver=1 speed=(-?\d+) x=(-?\d+) y=(-?\d+) car={model}", 8)
    return int(match[2]), int(match[3])


try:
    launch("server", "/Game/Shadyport/Maps/Baia", "-server", "-nullrhi",
           "-BahiaEntry=4", f"-port={args.port}", "-MULTIHOME=127.0.0.1")
    wait("server", rf"listening on port {args.port}")
    pairs = ((6, 1),) if args.tidal else ((6, 1), (2, 3), (4, 5))
    for pair, indexes in enumerate(pairs, 1):
        clients = {}
        for index in indexes:
            slug, _, _, _ = models[index]
            client = f"{slug}-{pair}"
            launch(client, "/Game/Shadyport/Maps/Menu?Base", "-RenderOffscreen",
                   f"-ShadyportBayProbe={out / (client+'.cmd')}", f"-ShadyportBayFirst={args.port}", f"-ShadyportBayGarage={index}")
            clients[client] = index
        for index in indexes:
            _, name, _, _ = models[index]
            if index in (5, 6):
                wait("server", rf"SHADYPORT_FLEET selected={models[index][0]} [^\r\n]*speed={speeds[index]} net=1")
            wait("server", rf"SHADYPORT_GARAGE network={index} car={re.escape(name)} east=0 bay=[^\r\n]+")
        for slug, index in clients.items():
            wait(slug, r"BAY_STATE job=0 players=2 ")
            for other in indexes:
                model, _, wheels, doors = models[other]
                if other in (5, 6):
                    wait(slug, rf"SHADYPORT_FLEET selected={model} [^\r\n]*speed={speeds[other]} net=3")
                wait(slug, rf"SHADYPORT_FLEET selected={model} wheels={wheels} doors={doors} [^\r\n]*net=3")
        for slug, index in clients.items():
            send(slug, "fleetview own")
            wait(slug, "SHADYPORT_FLEET_VIEW car=" + models[index][1])
            # Players can share a spawn point. Clear the other pawn before testing contact.
            time.sleep(1.)
            send(slug, "walk on")
            deadline = time.monotonic() + 10
            while time.monotonic() < deadline:
                positions = re.findall(r"BAY_STATE [^\r\n]* x=(-?\d+) y=(-?\d+)", log(slug))
                if positions and math.dist(tuple(map(int, positions[-1])), (-13700, -11500)) > 75:
                    break
                time.sleep(.04)
            else:
                raise RuntimeError(f"{slug} did not clear the shared spawn")
            send(slug, "walk off")
            time.sleep(.9)
            send(slug, "fleetview own")
            time.sleep(.6)
            send(slug, "fleetclick on")
            wait(slug, "SHADYPORT_FLEET_CLICK on", 6)
            time.sleep(.55)
            send(slug, "fleetclick off")
            wait(slug, "SHADYPORT_FLEET_CLICK off", 6)
            time.sleep(.8)
            anchors = []
            for observer in clients:
                send(observer, f"fleetmarks {index}")
                match = wait(observer, rf"SHADYPORT_FLEET_MARK car={models[index][1]} anchor=(\d+)", 6)
                anchors.append(match[1])
            if len(set(anchors)) != 1:
                raise RuntimeError(f"Different surface contacts on {slug}: {anchors}")
            send(slug, "car on")
            time.sleep(1.1)
            send(slug, "car off")
            time.sleep(.5)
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
    print("PASS:", ", ".join(models[i][1] for pair in pairs for i in pair), "selected, hit, replicated with matching surface anchors and driven.", flush=True)
finally:
    for process in reversed(list(processes.values())):
        if process.poll() is None:
            process.terminate()
            try:
                process.wait(8)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
    if out.resolve().parent == output_root:
        shutil.rmtree(out)
