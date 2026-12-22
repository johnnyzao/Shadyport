"""Test the open bay in Development or a packaged Windows build using viewport input."""
from pathlib import Path
from shadyport_editor import launch_game
import argparse
import os
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import time
import winreg
from shadyport_output import OUTPUT, capture_directory
import journey_profile as profile
import heist_network as h

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--development", action="store_true", help="Use the same editor module as Live")
police = parser.add_mutually_exclusive_group()
police.add_argument("--original", dest="original", action="store_true", help="Fixed arrest payment and no police quota (default)")
police.add_argument("--quota", dest="original", action="store_false", help="Check the separate 20 percent and limited seats specification")
parser.set_defaults(original=True)
parser.add_argument("--journey", action="store_true", help="Run the separate mask/profile journey contract")
parser.add_argument("--arrival", choices=("off", "full", "skip"), default="off", help="Lobby arrival sequence")
parser.add_argument("--capture", type=capture_directory)
parser.add_argument("--port", type=int, default=18338)
parser.add_argument("--executable", type=Path, help="Packaged Shadyport/Binaries/Win64/Shadyport.exe")
args = parser.parse_args()
OUTPUT.mkdir(exist_ok=True)
if args.executable:
    launch = [args.executable.resolve(strict=True)]
else:
    engine = os.environ.get("UE_ROOT")
    if not engine:
        with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\EpicGames\Unreal Engine\5.9") as key:
            engine = winreg.QueryValueEx(key, "InstalledDirectory")[0]
    editor = "UnrealEditor-Cmd.exe"
    launch = [Path(engine) / "Engine/Binaries/Win64" / editor,
              ROOT / "Shadyport.uproject"]
endpoint = f"127.0.0.1:{args.port}"
sessions = {}


def start(who, url, *extra, render=False, max_fps=35):
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        mcp_port = probe.getsockname()[1]
    options = ["-game", "-FullHouses", "-NoSound", "-nosplash", "-nop4", "-NoLiveCoding", "-unattended",
               "-NoSteam", "-NoAnalytics", "-NoCrashDialog", "-NoLogTimes", "-forcelogflush",
               "-windowed", "-ResX=1152", "-ResY=720", f"-ExecCmds=t.MaxFPS {max_fps}",
               f"-ModelContextProtocolPort={mcp_port}", f"-UserDir={folder/who}",
               f"-abslog={folder/who}.log", f"-ShadyportBayProbe={folder/who}.cmd",
               "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
               "-RenderOffscreen" if render or (args.capture and who == "thief") else "-nullrhi"]
    sessions[who] = launch_game([*launch, url, *extra, *options],
                                     cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)


def tail(who):
    log = folder / f"{who}.log"
    if not log.exists():
        return []
    with log.open("rb") as stream:
        stream.seek(max(0, log.stat().st_size-48000))
        return stream.read().decode("utf8", "replace").splitlines()


def local_probe(who, mode, *flags):
    """Run a self-terminating local development probe and retain its log for assertions."""
    start(who, "/Game/Shadyport/Maps/Menu?game=/Script/Shadyport." + mode,
          "-multiprocess", "-NoSaveConfig", "-NoAssetRegistryCacheWrite", *flags, render=True)
    proc = sessions[who]
    try:
        code = proc.wait(timeout=300)
    finally:
        if proc.poll() is None:
            proc.terminate()
            proc.wait(30)
    text = (folder / f"{who}.log").read_text(encoding="utf-8", errors="replace")
    progress = [s for s in text.splitlines() if f"SHADYPORT_{who.upper()}" in s]
    print(*progress, sep="\n", flush=True)
    assert code == 0 and "Fatal error:" not in text and "Ensure condition failed" not in text, (code, progress[-4:])
    return text


def wait(who, pattern, seconds=30):
    end = time.monotonic()+seconds
    while time.monotonic() < end:
        if sessions[who].poll() is not None:
            raise RuntimeError(f"{who} exited")
        lines = tail(who)
        if not pattern.startswith("SHADYPORT_"):
            lines = [line for line in lines if "BAY_STATE" in line][-1:]
        for line in reversed(lines):
            if re.search(pattern, line):
                print(who, line, flush=True)
                return line
        time.sleep(.15)
    raise TimeoutError((who, pattern))


def send(who, action):
    # The Unreal probe reads the same command file every frame. On Windows
    # a read handle can briefly block replacement. Never publish half a line.
    cmd = folder / f"{who}.cmd"
    pending = folder / f"{who}.cmd.tmp"
    pending.write_text(action)
    deadline = time.monotonic() + 2
    while True:
        try:
            pending.replace(cmd)
            break
        except PermissionError:
            if time.monotonic() >= deadline:
                raise
            time.sleep(.02)
    time.sleep(.6)


def use(who):
    send(who, "use on")
    send(who, "use off")


def mask(who="thief"):
    """Use the configured default input in the test's clean user directory."""
    wait(who, "job=2 .*wanted=0")
    keys = (ROOT / "Source/Shadyport/Core/ShadyportKeys.cpp").read_text(encoding="utf-8")
    action = re.search(r'TEXT\("[^"]*Mask[^"]*"\).*?EKeys::(\w+)', keys, re.I)
    if not action:
        raise AssertionError("Missing mask binding in ShadyportKeys.cpp")
    send(who, f"press {action[1]} {time.monotonic_ns()}")
    wait(who, "job=0 .*wanted=0")


def retire(who):
    """Retire only our previous client, preserving its profile and log."""
    proc = sessions.pop(who)
    if proc.poll() is None:
        proc.terminate()
        proc.wait(30)
    (folder / f"{who}.cmd").unlink(missing_ok=True)
    (folder / f"{who}.log").rename(folder / f"{who}-{time.monotonic_ns()}.log")


def restart(who, url, *extra, render=False):
    retire(who)
    start(who, url, *extra, render=render)


def journey(who, pattern, seconds=35):
    end = time.monotonic()+seconds
    last = ""
    while time.monotonic() < end:
        if sessions[who].poll() is not None:
            raise RuntimeError(f"{who} exited")
        lines = [line for line in tail(who) if "JOURNEY_STATE " in line]
        if lines:
            last = lines[-1]
            if re.search(pattern, last):
                print(who, last, flush=True)
                return last
        time.sleep(.15)
    raise TimeoutError((who, pattern, last))


def frame(name):
    if args.capture:
        send("thief", "shot "+name)
        source = folder / "thief.cmd.png"
        for _ in range(80):
            if source.exists():
                time.sleep(.25)
                shutil.move(source, args.capture / (name+".png"))
                return
            time.sleep(.15)
        raise TimeoutError(name)


def returned(who, seconds=120):
    """Require a completed map change after the visit, including in NullRHI."""
    end = time.monotonic()+seconds
    while time.monotonic() < end:
        if sessions[who].poll() is not None:
            raise RuntimeError(f"{who} exited before leaving Bahia")
        for line in reversed(tail(who)):
            if "Load map complete /Game/Shadyport/Maps/" in line:
                if "/Maps/Menu" in line or "/Maps/Lobby" in line:
                    print(who, line, flush=True)
                    return
                break
        time.sleep(.2)
    raise TimeoutError((who, "return from Bahia"))


def exercise_journey():
    extra = ("-TradeTest", "-multiprocess", "-NoSaveConfig", "-NoAssetRegistryCacheWrite")
    start("civil", "/Game/Shadyport/Maps/PortoGaia?listen?Profile=2", f"-port={args.port}", "-MULTIHOME=127.0.0.1", *extra)
    wait("civil", "job=2 ", 200)
    start("police", endpoint+"?Profile=1", "-ShadyportPolice", *extra)
    wait("police", "job=1 ", 200)
    # A second applicant has to wait for the single seat to become available.
    profile.seed(folder, "thief", rifle=True, pills=2, plates=1)
    applicant = [] if args.original else ["-ShadyportPolice"]
    start("thief", endpoint+("?Profile=2" if args.original else "?Profile=1"), *applicant, *extra)
    wait("thief", "job=2 players=3", 240)
    if not args.original:
        wait("thief", "SHADYPORT_CITY notice=(Police is full|No police vacancies)")
    journey("thief", "role=2 weapons=1 utilities=0 ammo=0 pouch=4 masked=0 loaded=30 .*plates=1 kept=2")
    send("thief", "press LeftMouseButton 1")
    wait("thief", "SHADYPORT_ROLE event=fire_denied")
    journey("thief", "role=2 .*loaded=30 ")
    mask()
    for who in ("civil", "police"):
        journey(who, "masked=1 ")
    send("thief", "press LeftMouseButton 2")
    journey("thief", r"role=0 .*loaded=2\d ")
    send("civil", "place job")
    use("civil")
    # Delivery jobs belong to TestZone. Keep the witness in place through the arrest.
    wait("civil", "job=2 .*parcel=0 .*x=-1020 ")
    send("civil", "place safe")
    wait("thief", "x=880 ")
    use("thief")
    wait("thief", "seal=0 code=0 solved=0 bag=0 locked=1")
    send("civil", "place silk")
    wait("thief", "x=-2875 ")
    use("thief")
    wait("thief", "wanted=1")
    # Bring the suspect within sight of the witness at the dispatch office.
    send("civil", "place card")
    wait("thief", "x=-1300 ")
    send("civil", "tap report")
    wait("police", "report=1")
    send("civil", "place arrest")
    use("police")
    reward = 450 if args.original else (18000+450)//5
    wait("police", f"SHADYPORT_CITY payout=1 saved=1 credits={10000+reward} value={reward}")
    wait("thief", "SHADYPORT_CITY payout=-4 saved=1 .*end=2")
    wait("civil", "job=2 players=2 .*parcel=0 .*x=-1020 ", 120)
    send("civil", "place depot")
    use("civil")
    wait("civil", "parcel=0")
    restart("thief", endpoint+"?Profile=2", *extra)
    wait("thief", "job=2 players=3 .*wanted=0", 240)
    journey("thief", "role=2 weapons=0 utilities=0 ammo=0 pouch=4 .*plates=1 kept=2")
    journey("police", "masked=0 ")
    mask()
    send("civil", "place watch")
    wait("thief", "x=4525 ")
    use("thief")
    wait("thief", "wanted=1")
    send("civil", "place quay")
    time.sleep(3)
    wait("thief", "wanted=1 .*out=0 x=14600")
    send("thief", "face quay")
    frame("Cais")
    send("thief", "walk on")
    wait("thief", r"x=15[0-4]\d\d")
    send("thief", "walk off")
    wait("thief", "SHADYPORT_CITY payout=0 saved=1 credits=10950 value=950")
    wait("civil", "players=2 .*locked=1", 65)
    returned("thief")
    restart("thief", endpoint+"?Profile=2", *extra)
    wait("thief", "job=2 players=3 .*wanted=0", 240)
    journey("thief", "role=2 weapons=0 utilities=0 ammo=0 pouch=4 .*plates=1 kept=2")
    assert profile.read(folder, "thief").credits == 10950
    print("PASS / three roles, masked fire, report, arrest, raid, quay sale, continuity")


CITY_FLAGS = ("-HeistTest", "-TradeTest", "-ShadyportHUDProbe", "-multiprocess",
              "-ini:Engine:[SystemSettings]:r.ScreenPercentage=40",
              "-ini:Engine:[SystemSettings]:r.ShadowQuality=0",
              "-NoSaveConfig", "-NoAssetRegistryCacheWrite")


def wallet(who):
    values = (folder / f"{who}.cmd.base").read_text(encoding="utf-8-sig").split(",")
    assert len(values) in (4, 9, 10, 11), values
    return tuple(map(int, values))


def join_city(who, role, count, credits=0):
    # heist_network normally imports this module. Here it can also be the entry point.
    h.bay = sys.modules[__name__]
    if who == "police":
        url = "/Game/Shadyport/Maps/PortoGaia?listen?Profile=1"
        flags = (f"-port={args.port}", "-MULTIHOME=127.0.0.1", "-ShadyportPolice")
    else:
        url, flags = endpoint + f"?Profile={role}", ()
    h.start_checked(who, url, *flags, *CITY_FLAGS, render=who == "thief")
    wait(who, f"job={role} players={count} .*wanted=0 ", 300)
    wait("police", f"players={count} ", 60)
    ready = h.until(who, lambda s: s["ready"] == "1" and int(s["credits"]) == credits,
                    "wallet and field inventory", 60)
    assert int(ready["job"]) == role and not h.totals(h.items(ready))[h.CASH], ready
    return int(ready["pid"])


def check_fire(who):
    wait(who, r"SHADYPORT_HUD .*ammo=30 design=4 ")
    send(who, "press LeftMouseButton 1")
    wait(who, r"SHADYPORT_HUD .*ammo=2[0-9] design=4 ")


def take_cash(pid, index):
    key = f"box{index}"
    server = h.command("police", ("drawer", "left")[index], pid)
    stock = h.items(server, key)
    cash, = [row for row in stock if row[1] == h.CASH]
    low, high = ((75, 225), (50, 150))[index]
    assert low <= cash[2] <= high and len(stock) == (2, 3)[index], stock
    before = h.until("thief", lambda s: int(s["near"]) == index, "H1 furniture")
    bag = h.totals(h.items(before))
    assert not bag[h.CASH], bag
    h.command("thief", "use", 1)
    try:
        h.until("thief", lambda s: s["mode"] == "2" and h.items(s, "ext") == stock
                and h.items(s) == h.items(before), "open without automatic transfer", 45)
    finally:
        h.command("thief", "use", 0)
    h.click("thief", cash, stock, bag)
    h.command("thief", "close")
    h.until("thief", lambda s: s["mode"] == "0", "closed")
    wait("thief", "wanted=1 ")
    verify_stock(pid, index, stock, cash[2])
    return cash[2], stock


def verify_stock(pid, index, stock, amount):
    state = h.command("police")
    assert state["locks"][index] == "1" and h.items(state, f"box{index}") == stock, state
    assert h.totals(h.items(state, f"bag{pid}"))[h.CASH] == amount, state


def arrest(pid, stock, witness=False):
    send("police", "place card")
    wait("thief", "wanted=1 .*x=-1300 ")
    if witness:
        send("civil", "tap report")
        wait("civil", "SHADYPORT_CITY notice=Report sent to the police")
        wait("police", "SHADYPORT_CITY notice=Civilian report")
        wait("police", "report=1 ")
    send("police", "place arrest")
    wait("police", "x=-1300 y=255 ")
    use("police")
    wait("police", r"SHADYPORT_CITY payout=1 saved=1 credits=450 value=450\b")
    wait("thief", "SHADYPORT_CITY notice=Arrested")
    wait("thief", "wanted=0 .*out=1 ")
    verify_stock(pid, 0, stock, 0)
    wait("thief", "job=0 .*wanted=0 .*out=0 ", 60)
    assert wallet("police")[:4] == (450, 0, 1, 0)


def sale(pid, amount, initial, players, desk=False):
    h.command("police", "quay", pid)
    wait("thief", "wanted=1 .*out=0 x=14600 ")
    time.sleep(3)
    before = h.command("thief")
    assert int(before["credits"]) == initial and h.totals(h.items(before))[h.CASH] == amount, before
    if desk:
        send("police", "place exchange")
    else:
        frame("Cais")
        try:
            h.command("thief", "walkquay")
            wait("thief", r"x=15[0-4]\d\d ", 22)
        finally:
            h.command("thief", "stop")
    total = initial + amount
    wait("thief", f"SHADYPORT_CITY payout=0 saved=1 credits={total} value={amount} pack=", 45)
    returned("thief")
    wait("police", f"players={players-1} .*locked=1 ", 90)
    assert wallet("thief")[0] == total
    retire("thief")
    join_city("thief", 0, players, total)
    assert wallet("thief")[0] == total
    assert wallet("police")[:4] == (450, 0, 1, 0)


def exercise():
    if args.journey or not args.original:
        return exercise_journey()
    join_city("police", 1, 1)
    join_city("civil", 2, 2)
    pid = join_city("thief", 0, 3)
    check_fire("thief")
    send("police", "place job")
    wait("civil", "x=-1020 ")
    use("civil")
    wait("civil", "parcel=1 ")
    send("police", "place safe")
    wait("thief", "x=880 ")
    use("thief")
    wait("thief", "seal=0 code=0 solved=0 bag=0 locked=1")
    _, stock = take_cash(pid, 0)
    arrest(pid, stock, witness=True)
    wait("civil", "job=2 players=3 .*parcel=1 .*x=-1020 ")
    send("police", "place depot")
    wait("civil", "x=14980 ")
    use("civil")
    wait("civil", "SHADYPORT_CITY payout=2 saved=1 credits=300 value=300 ")
    wait("civil", "parcel=0 ")
    amount, _ = take_cash(pid, 1)
    sale(pid, amount, 0, 3)
    wait("civil", "job=2 players=3 .*parcel=0 ")
    assert wallet("civil")[:4] == (300, 0, 0, 1)
    print("PASS / roles, report, seizure, delivery, H1, quay sale and reconnect")


if __name__ == "__main__":
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", args.port))
    if args.capture:
        args.capture.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="bay-", dir=OUTPUT) as temp:
        folder = Path(temp)
        try:
            exercise()
        except Exception:
            for role in sessions:
                print(role, "\n".join([s for s in tail(role) if re.search("BAY_STATE|SHADYPORT_CITY|Error:|Fatal|Failure|Travel:|LogNet:", s)][-7:]))
            raise
        finally:
            for process in sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(25)
