"""Run both directions in PortoGaia or check replicated driving with --network."""
import argparse
import math
import os
from pathlib import Path
import re
import subprocess
import tempfile
import time

from bahia_road_routes import segments
from shadyport_editor import launch_game, startup_gate, ROOT
from shadyport_output import OUTPUT


def position(line):
    x, y, z = re.findall(r"[XYZ]=(-?[0-9.]+)", line)
    return float(x), float(y), float(z)


def garage_models(log):
    models = re.findall(r"BROAD_MODEL (\d+)", log)
    if not models:
        # Archived e4a3d64d builds enumerate indices 0 through 9.
        return range(10)
    if len(set(models)) != len(models) or len(models) < 10:
        raise RuntimeError(f"Unexpected garage catalogue: {models}")
    return tuple(map(int, models))


def check_network(server, client, routes):
    # A failed spawn ends the suite without emitting a position. Report the
    # model and loader error before trying to parse any arrival coordinates.
    spawn = re.search(r"BNET spawn failed (\d+)", server)
    if spawn:
        errors = re.findall(r"SHADYPORT_FLEET missing or invalid model (\S+)", server[:spawn.start()])
        detail = f" ({errors[-1]})" if errors else ""
        raise RuntimeError(f"PortoGaia network test stopped at vehicle {spawn[1]}{detail}: spawn failed")
    samples = {}
    previous = None
    visits = {}
    for line in client.splitlines():
        if "BCLIENT " in line:
            model = int(line.split("BCLIENT ")[1].split()[0])
            if model != previous:
                visits[model] = visits.get(model, -1) + 1
                previous = model
            samples.setdefault((model, visits[model]), []).append(position(line))
    order = {row.split()[0]: i for i, row in enumerate(routes.splitlines())}
    passed = set()
    contacts = []
    active = None
    for line in server.splitlines():
        if "BSTART " in line:
            model, name = line.split("BSTART ")[1].split()[:2]
            active = (name, int(model))
        if active and "NCONTACT " in line and "road=1 " in line:
            # The driver can accelerate again after a stop and still arrive
            # with full health. Only count hits before the finish line.
            contacts.append((active, line.split("NCONTACT ")[1]))
        if "BNET " not in line:
            continue
        active = None
        model, name, result = line.split("BNET ")[1].split()[:3]
        end = position(line)
        points = samples.get((int(model), order[name]), [])
        closest = min((math.dist(p, end) for p in points), default=math.inf)
        print(name, model, result, len(points), round(closest, 2))
        if (result == "PASS" and len(points) >= 5 and closest < 150):
            passed.add((name, int(model)))
    expected = {(name, model) for name in order for model in garage_models(server)}
    if contacts:
        raise RuntimeError(f"Unexpected road contacts ({len(contacts)}): {contacts[:3]}")
    if expected != passed:
        raise RuntimeError(f"Missing or failed network runs: {sorted(expected - passed)}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--network", action="store_true")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--kerb", action="store_true", help="Cross both eastern waterfront kerbs")
    group.add_argument("--five", action="store_true", help="Both directions through the five PortoGaia streets")
    parser.add_argument("--port", type=int, default=17962)
    args = parser.parse_args()
    OUTPUT.mkdir(exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix="bay-roads-", dir=OUTPUT))
    print(folder, flush=True)
    routes = folder / "routes.txt"
    routes.write_text(segments(args.five, args.network, args.kerb), encoding="ascii")
    engine = Path(os.environ.get("UE_ROOT") or Path.home() / "Epic Games/UE_5.9")
    sessions = {}

    def start(name, address, *extra):
        exe = engine / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
        options = [str(exe), str(ROOT / "Shadyport.uproject"), address, "-game", "-NullRHI",
                   "-unattended", "-nosplash", "-nop4", "-NoSound", "-NoLiveCoding", "-NoAnalytics",
                   "-NoCrashDialog", "-NoSteam", "-forcelogflush", "-NorthTrace",
                   "-ExecCmds=t.MaxFPS 45,Shadyport.TestBayRoads", f"-abslog={folder/name}.log",
                   f"-UserDir={folder/name}", f"-BayRoads={routes}", *extra]
        proc = launch_game(options, cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
        sessions[name] = proc
        print(name, proc.shadyport_module, flush=True)

    def wait(name, token, timeout):
        until = time.monotonic() + timeout
        log = folder / (name + ".log")
        while time.monotonic() < until:
            if any(p.poll() is not None for p in sessions.values()):
                raise RuntimeError("Unreal stopped before completion")
            data = log.read_text(errors="replace") if log.exists() else ""
            if token in data:
                return data
            time.sleep(1)
        raise TimeoutError(token)

    try:
        if args.network:
            # Keep the recursive Windows startup mutex across both launches
            # so another editor build cannot change the DLL between players.
            with startup_gate():
                start("host", "/Game/Shadyport/Maps/PortoGaia?listen?Profile=2", f"-port={args.port}", "-MULTIHOME=127.0.0.1")
                wait("host", f"listening on port {args.port}", 180)
                start("client", f"127.0.0.1:{args.port}?Profile=1")
                if sessions["host"].shadyport_module != sessions["client"].shadyport_module:
                    raise RuntimeError("Mismatched server and client modules")
            server = wait("host", "BROAD_DONE", max(1200, 200 * len(routes.read_text().splitlines())))
            check_network(server, (folder / "client.log").read_text(errors="replace"), routes.read_text())
        else:
            start("solo", "/Game/Shadyport/Maps/PortoGaia?Admin?Profile=1")
            data = wait("solo", "BROAD_DONE", 1200)
            rows = re.findall(r"BROAD (\d+) (\S+) ([01]) (\w+)", data)
            success = {(int(m), name, int(d)) for m, name, d, result in rows if result == "PASS"}
            models = garage_models(data)
            expected = {(m, row.split()[0], d) for row in routes.read_text().splitlines()
                        for m in models for d in (0, 1)}
            print(len(success), "passed out of", len(expected))
            if success != expected:
                (folder / "failures.txt").write_text("\n".join(map(str, sorted(expected-success))))
                raise RuntimeError("Review failures.txt and the contact log")
    finally:
        for proc in reversed(list(sessions.values())):
            if proc.poll() is None:
                proc.terminate()
            proc.wait()


if __name__ == "__main__":
    main()
