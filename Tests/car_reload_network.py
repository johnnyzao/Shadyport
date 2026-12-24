"""Run through Tools/RunTest.py -n 2, or -n 3 for --trio."""
import argparse
import csv
import hashlib
import re
from pathlib import Path
import subprocess
import sys
import tempfile
import time

from field_inventory import ROOT, engine_editor
from shadyport_editor import launch_game


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", type=int, default=19871)
    parser.add_argument("--lag", type=int, default=0)
    parser.add_argument("--moving", action="store_true", help="Drive through both reloads, brake and exit")
    parser.add_argument("--corner", action="store_true", help="Accelerate and brake while turning during each reload")
    parser.add_argument("--all-weapons", action="store_true", help="Run each firearm with both drivers")
    parser.add_argument("--fleet", action="store_true", help="Run all weapons in every car from GarageCars")
    parser.add_argument("--cars", nargs="+", type=int, help="Run all weapons in the specified garage cars")
    parser.add_argument("--vehicle", type=int, default=11)
    parser.add_argument("--trio", action="store_true", help="Rotate through all three seats and verify simultaneous reloads")
    parser.add_argument("--mixed", action="store_true", help="Use three different weapons on each cornering run")
    args = parser.parse_args()
    if args.mixed:
        args.trio = args.corner = True
    players = 3 if args.trio else 2
    args.all_weapons |= args.trio
    args.moving = args.moving or args.corner or args.all_weapons
    rules = (ROOT / "Source/Shadyport/Gameplay/Equipment/ShadyportFpsRules.h").read_text(encoding="utf-8")
    sizes = [int(n) for n in re.search(r"Magazines\[\]\s*=\s*\{([^}]+)", rules)[1].split(",")]
    designs = [i for i in range(len(sizes)) for _ in range(players)] if args.all_weapons else [1, 4]
    out = Path(tempfile.mkdtemp(prefix="car-reload-net-", dir=ROOT / "output"))
    print(out, flush=True)
    if args.fleet or args.cars:
        header = (ROOT / "Source/Shadyport/Gameplay/Vehicles/ShadyportCar.h").read_text(encoding="utf-8")
        garage = re.search(r"GarageCars\[\]\s*=\s*\{([^}]+)", header)[1]
        bikes = re.findall(r"FleetVariant==(\d+)", re.search(r"bool IsMotorcycle\(\).*", header)[0])
        fleet = [int(n) for n in garage.split(",") if n.strip() not in bikes]
        if args.trio:
            pose = next((ROOT / "Source").rglob("ShadyportPassengerPose.h")).read_text(encoding="utf-8")
            excluded = re.findall(r"Model!=(\d+)", re.search(r"bool HasBackSeat\(.*", pose)[0])
            fleet = [n for n in fleet if str(n) not in excluded]
        vehicles = args.cars or fleet
        if not set(vehicles) <= set(fleet):
            parser.error(f"Choose cars from {fleet}")
        failed = []
        for vehicle in vehicles:
            command = [sys.executable, "-B", __file__, "--all-weapons", "--vehicle", str(vehicle),
                       "--lag", str(args.lag), "--port", str(args.port)]
            if args.corner:
                command.append("--corner")
            if args.trio:
                command.append("--trio")
            if args.mixed:
                command.append("--mixed")
            print(f"Starting vehicle {vehicle} lag={args.lag}", flush=True)
            path = out / f"car-{vehicle}.txt"
            # A concurrent build can invalidate the launch between peers. Retain the
            # rejected start separately and never retry a gameplay failure here.
            for attempt in range(3):
                with path.open("w", encoding="utf-8") as stream:
                    result = subprocess.run(command, cwd=ROOT, stdout=stream, stderr=subprocess.STDOUT)
                lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
                if not result.returncode or attempt == 2 or not any(
                    "Wait-ShadyportModule.ps1" in line or "assert len(set(hashes))" in line or
                    "Unreal exited before loading" in line for line in lines
                ):
                    break
                path.rename(out / f"car-{vehicle}-startup-{attempt}.txt")
                time.sleep(30)
            print(vehicle, lines[0], lines[-1], flush=True)
            if result.returncode:
                failed.append(vehicle)
        if failed:
            raise SystemExit(f"Review vehicles {failed}")
        return
    peers = {}
    hashes = []

    def start(name, url, *extra):
        command = [str(engine_editor()), str(ROOT / "Shadyport.uproject"), url + "?Alpha?TestKit=1?TestSide=West",
                   "-game", "-VehicleReloadPair", "-NullRHI", "-unattended", "-nosplash", "-nop4", "-NoSound",
                   "-NoLiveCoding", "-NoAnalytics", "-NoSteam", "-NoSaveConfig", "-multiprocess", "-NoCrashDialog",
                   "-NoAssetRegistryCacheWrite", "-forcelogflush", "-MULTIHOME=127.0.0.1", "-ExecCmds=t.MaxFPS 60",
                   f"-ModelContextProtocolPort={args.port + 10 + len(peers)}", f"-UserDir={out / name}",
                   f"-abslog={out / (name + '.log')}", f"-ReloadVehicle={args.vehicle}", *extra]
        if args.lag:
            command.append(f"-PktLag={args.lag}")
        if args.moving:
            command.append("-MovingReload")
        if args.corner:
            command.append("-CornerReload")
        if args.all_weapons:
            command.append("-AllCarWeapons")
        if args.trio:
            command.extend(["-ReloadTrio", f"-ReloadPlayer={len(peers)}"])
        if args.mixed:
            command.append("-MixedReload")
        proc = launch_game(command, cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
        peers[name] = proc
        hashes.append(hashlib.sha256(proc.shadyport_module.read_bytes()).hexdigest())
        print(name, hashes[-1], flush=True)

    def wait(name, marker, seconds):
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            for peer, proc in peers.items():
                if proc.poll() is not None:
                    raise RuntimeError(f"{peer} exited {proc.returncode}")
                path = out / (peer + ".log")
                if not path.exists():
                    continue
                log = path.read_text(encoding="utf-8-sig", errors="replace")
                if "SEAT_TEST FAIL" in log or "SEAT_CLIENT FAIL" in log:
                    raise AssertionError([line for line in log.splitlines() if "SEAT_" in line][-6:])
                if peer == name and marker in log:
                    break
            else:
                time.sleep(.5)
                continue
            return
        raise TimeoutError(f"{name}: {marker}")

    try:
        start("host", "/Game/Shadyport/Maps/TestZone?listen?Admin?Profile=1", f"-port={args.port}")
        wait("host", f"listening on port {args.port}", 300)
        start("guest", f"127.0.0.1:{args.port}?Profile=1")
        if args.trio:
            wait("host", "Join succeeded:", 240)
            start("third", f"127.0.0.1:{args.port}?Profile=1")
        assert len(set(hashes)) == 1, hashes
        wait("host", "SEAT_TEST done", 180 + 30 * len(designs))
        for i, peer in enumerate(peers):
            wait(peer, f"SEAT_CLIENT ok owner_{len(designs)-1}_{i} ", 20)
        authoritative = {}
        rows = []
        for i, peer in enumerate(peers):
            log = (out / (peer + ".log")).read_text(encoding="utf-8-sig", errors="replace")
            for line in log.splitlines():
                if "SEAT_" in line or "RELOAD_" in line:
                    print(peer, line)
            for r, base in enumerate(designs):
                guns = [(base + j * (1, 2, 4)[r % 3]) % len(sizes) if args.mixed else base for j in range(players)]
                assert not args.mixed or len(set(guns)) == 3
                def counts(tag, player):
                    design = guns[player]
                    key = f"{tag}_{r}_{player} seat={(player-r) % players} design={design} loaded={sizes[design]} "
                    match = re.findall(re.escape(key) + r"reserve=(\d+) before=(\d+)", log)
                    assert len(match) == 1, (key, match)
                    reserve, before = map(int, match[0])
                    assert reserve + sizes[design] == before, key
                    return reserve, before
                if i == 0:
                    overlap = {}
                    if args.trio:
                        common = re.search(rf"RELOAD_TRIO round={r} (.*)", log)
                        assert common, r
                        overlap = dict(item.split("=", 1) for item in common[1].split())
                        assert float(overlap["shared_s"]) >= .3 and float(overlap["shared_m"]) >= 1, (r, overlap)
                    for j in range(players):
                        design = guns[j]
                        authoritative[r, j] = counts("SEAT_TEST ok server", j)
                        if args.moving:
                            assert f"RELOAD_ROAD round={r} seat={j} " in log
                        if args.corner:
                            assert f"RELOAD_CURVE round={r} seat={j} " in log
                        seat = (j-r) % players
                        route = re.search(rf"RELOAD_ROUTE round={r} seat={seat} vehicle={args.vehicle} valid=(\d) name=([^\r\n]+)", log)
                        assert route, (r, seat, args.vehicle)
                        row = dict(vehicle=args.vehicle, name=route[2], lag=args.lag, module=hashes[0],
                                   round=r, player=j, seat=seat, design=design, loaded=sizes[design],
                                   reserve=authoritative[r, j][0], before=authoritative[r, j][1], valid=int(route[1]))
                        row.update(overlap)
                        for kind in ("ROAD", "CURVE"):
                            metrics = re.search(rf"RELOAD_{kind} round={r} seat={seat} (.*)", log)
                            if metrics:
                                row.update(item.split("=", 1) for item in metrics[1].split())
                        rows.append(row)
                assert counts("SEAT_CLIENT ok owner", i) == authoritative[r, i], (r, i)
        with (out / "results.csv").open("w", newline="", encoding="utf-8") as stream:
            writer = csv.DictWriter(stream, fieldnames=rows[0].keys())
            writer.writeheader()
            writer.writerows(rows)
        invalid = [(row["round"], row["seat"]) for row in rows if not row["valid"]]
        if invalid:
            raise AssertionError(f"Route conditions not met for round and seat {invalid}")
        print(f"PASS {players} occupants and server, {len(rows)} reloads, lag {args.lag} ms")
    finally:
        for proc in peers.values():
            if proc.poll() is None:
                proc.terminate()
                proc.wait(20)


if __name__ == "__main__":
    main()
