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
import socket
import urllib.request
import uuid
from shadyport_editor import launch_game

ROOT = Path(__file__).resolve().parents[1]
parser = ArgumentParser()
parser.add_argument("--engine-root", default=os.environ.get("UE_ROOT"))
parser.add_argument("--port", type=int, default=18533)
parser.add_argument("--lag", type=int, default=0, help="Extra packet delay in ms on both machines.")
parser.add_argument("--keep", help="Folder inside output/ for the captures.")
parser.add_argument("--headless", action="store_true", help="Run the aim pair without rendering.")
parser.add_argument("--aim-pair", action="store_true", help="Check proximity selection beside an owned car.")
parser.add_argument("--garage-return", action="store_true", help="Reconnect the owner in PortoGaia while a teammate drives.")
args = parser.parse_args()
if args.garage_return:
    args.aim_pair = args.headless = True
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
    HOST = ["locked_hatch", "locked_inventory", "target_boot", "pick_no_entry", "private_wheel", "owner_access", "target_driver"]
    HOST += ["squad_hatch", "squad_passenger", "squad_driver", "squad_left"]
    HOST += ["owner_departure", "borrowed_parked", "borrowed_reentry", "borrower_return"]
    HOST += ["same_vehicle", "uninterrupted_driver"]
    CLIENT = ["bumper_not_lid", "adjacent_owned_car", "target_inventory", "target_ride"]
    if args.garage_return:
        HOST = ["owner_departure", "same_vehicle", "uninterrupted_driver", "borrower_return"]
        CLIENT = []


service = None
slots = {}


def account_call(path, body=None, player=None):
    headers = {"Content-Type": "application/json"}
    if player:
        headers["Authorization"] = "Bearer " + player["secret"]
    req = urllib.request.Request(api + "/v1/" + path,
                                 None if body is None else json.dumps(body).encode(), headers)
    with urllib.request.urlopen(req, timeout=5) as response:
        return json.load(response)


def start(who, url, *extra):
    options = ["-game", "-ShadyportSeatTest", "-unattended", "-nosplash", "-nop4", "-NoSound", "-NoLiveCoding",
               "-NoAnalytics", "-NoSteam", "-NoSaveConfig", "-multiprocess", "-NoAssetRegistryCacheWrite",
               "-NoCrashDialog", "-forcelogflush", f"-ModelContextProtocolPort={args.port + 10 + len(peers)}",
               f"-UserDir={out / who}", f"-abslog={out / (who + '.log')}"]
    if args.aim_pair:
        slot = output / ("garage" + uuid.uuid4().hex[:16])
        slot.mkdir()
        slots[who] = slot
        (slot / "Guild.json").write_text(json.dumps({**accounts[who], "key": key, "url": api}), encoding="utf-8")
        options.append(f"-GuildTestSlot={slot.name}")
        options.append("-VehicleAimPair")
    if args.garage_return:
        options.append("-GarageReturnPair")
        if who == "guest":
            url += "?Garagem=11"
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
    if args.aim_pair:
        with socket.socket() as sock:
            sock.bind(("127.0.0.1", 0))
            port = sock.getsockname()[1]
        api = f"http://127.0.0.1:{port}"
        service = subprocess.Popen(["node", "Services/Guilds/local/server.mjs", "--port", str(port),
                                    "--data", str(out / "service")], cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
        for _ in range(100):
            try:
                key = account_call("key")["ed25519"]
                break
            except OSError:
                time.sleep(.2)
        else:
            raise TimeoutError("Garage identity service")
        accounts = {who: account_call("players", {"alias": alias})
                    for who, alias in [("host", "GarageHost"), ("guest", "GarageGuest")]}
        recovery = account_call("identity/recovery", {}, accounts["guest"])["code"]
    level = "PortoGaia" if args.garage_return else "TestZone"
    start("host", f"/Game/Shadyport/Maps/{level}?listen?Admin?Profile=1", "-NullRHI", f"-port={args.port}", "-MULTIHOME=127.0.0.1")
    wait("host", rf"listening on port {args.port}", 300)
    start("guest", f"127.0.0.1:{args.port}?Profile=1", "-NullRHI" if args.aim_pair and args.headless else "-RenderOffscreen", "-windowed", "-ResX=1600", "-ResY=900",
          "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384", "-ExecCmds=t.MaxFPS 45", f"-SeatShot={out / 'lugares.png'}")
    if args.aim_pair:
        marker = "ok owner_departure" if args.garage_return else "ok borrowed_reentry"
        wait("host", rf"SEAT_TEST ({marker}|done|FAIL)", 120)
        if marker in log("host"):
            previous = peers.pop("guest")
            previous.kill()
            previous.wait()
            (slots["guest"] / "Guild.json").unlink()
            accounts["returning"] = account_call("identity/restore", {"code": recovery})
            assert accounts["returning"]["id"] == accounts["guest"]["id"]
            assert accounts["returning"]["secret"] != accounts["guest"]["secret"]
            print("PASS recovered account with fresh credentials and empty user directory", flush=True)
            start("returning", f"127.0.0.1:{args.port}?Profile=1?Garagem=8", "-NullRHI")
    wait("host", r"SEAT_TEST (done|FAIL spawn)", 330 if args.aim_pair else 400)
    lines = re.findall(r"SEAT_(?:TEST|CLIENT) .*", "\n".join(log(who) for who in peers))
    if "returning" in peers:
        lines += re.findall(r"SEAT_CLIENT .*", log("guest"))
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
    if service:
        service.terminate()
        service.wait(timeout=20)
        for slot in slots.values():
            (slot / "Guild.json").unlink(missing_ok=True)
            slot.rmdir()
        shutil.rmtree(out / "service", ignore_errors=True)
    if args.aim_pair:
        print(f"Network evidence: {out}")
    else:
        for _ in range(20):
            shutil.rmtree(out, ignore_errors=True)
            if not out.exists():
                break
            time.sleep(.5)
sys.exit(0 if passed else 1)
