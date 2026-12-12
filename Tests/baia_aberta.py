"""Test the open bay in DebugGame or a packaged Windows build using viewport input."""
from pathlib import Path
import argparse
import os
import re
import shutil
import socket
import subprocess
import tempfile
import time
import winreg
from fuga_output import OUTPUT, capture_directory

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--capture", type=capture_directory)
parser.add_argument("--port", type=int, default=18338)
parser.add_argument("--executable", type=Path, help="Packaged Fuga/Binaries/Win64/Fuga.exe")
args = parser.parse_args()
OUTPUT.mkdir(exist_ok=True)
if args.executable:
    launch = [args.executable.resolve(strict=True)]
else:
    engine = os.environ.get("UE_ROOT")
    if not engine:
        with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\EpicGames\Unreal Engine\5.9") as key:
            engine = winreg.QueryValueEx(key, "InstalledDirectory")[0]
    launch = [Path(engine) / "Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame-Cmd.exe",
              ROOT / "Fuga.uproject"]
endpoint = f"127.0.0.1:{args.port}"
sessions = {}


def start(who, url, *extra, render=False):
    options = ["-game", "-NoSound", "-nosplash", "-nop4", "-NoLiveCoding", "-unattended",
               "-NoSteam", "-NoAnalytics", "-NoCrashDialog", "-NoLogTimes", "-forcelogflush",
               "-windowed", "-ResX=1152", "-ResY=720", "-ExecCmds=t.MaxFPS 35",
               f"-ModelContextProtocolPort={18671+len(sessions)}", f"-UserDir={folder/who}",
               f"-abslog={folder/who}.log", f"-FugaBayProbe={folder/who}.cmd",
               "-RenderOffscreen" if render or (args.capture and who == "thief") else "-nullrhi"]
    sessions[who] = subprocess.Popen([*launch, url, *extra, *options],
                                     cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)


def tail(who):
    log = folder / f"{who}.log"
    if not log.exists():
        return []
    with log.open("rb") as stream:
        stream.seek(max(0, log.stat().st_size-48000))
        return stream.read().decode("utf8", "replace").splitlines()


def wait(who, pattern, seconds=30):
    end = time.monotonic()+seconds
    while time.monotonic() < end:
        if sessions[who].poll() is not None:
            raise RuntimeError(f"{who} exited")
        lines = tail(who)
        if not pattern.startswith("FUGA_"):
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


def exercise():
    start("civil", "/Game/Fuga/Maps/Baia?listen?Profile=2", f"-port={args.port}", "-MULTIHOME=127.0.0.1")
    wait("civil", "job=2 ", 200)
    start("police", endpoint+"?Profile=1")
    wait("police", "job=1 ", 200)
    if args.capture:
        start("thief", "/Game/Fuga/Maps/Mostruario?Base", f"-FugaBayFirst={args.port}")
    else:
        start("thief", endpoint)
    wait("thief", "job=0 players=3", 240)
    send("civil", "place job")
    use("civil")
    wait("civil", "parcel=1")
    send("civil", "place safe")
    wait("thief", "x=880 ")
    use("thief")
    wait("thief", "seal=0 code=0 solved=0 bag=0 locked=1")
    send("civil", "place card")
    use("thief")
    wait("thief", "card=1 wanted=1")
    send("civil", "tap report")
    wait("police", "report=1")
    send("civil", "place arrest")
    use("police")
    wait("police", "FUGA_CITY payout=1 saved=1 credits=450")
    wait("thief", "out=1")
    send("civil", "place depot")
    use("civil")
    wait("civil", "FUGA_CITY payout=2 saved=1 credits=300")
    wait("thief", "out=0")
    send("civil", "place card2")
    use("thief")
    wait("thief", "card=1 wanted=1")
    send("civil", "place safe2")
    use("thief")
    wait("thief", "seal=1")
    use("thief")
    state = wait("thief", "code=[123]{3}")
    cipher = re.search(r"code=(\d+)", state)[1]
    frame("Cifra")
    keys = ["left", "up", "right"]
    send("thief", "tap "+keys[int(cipher[-1]) % 3]+"-bad")
    wait("thief", "FUGA_CITY notice=Sequ")
    for step, digit in enumerate(reversed(cipher), 1):
        send("thief", f"tap {keys[int(digit)-1]}-{step}")
        if step < 3:
            wait("thief", f"solved={step}")
    wait("thief", "bag=1 locked=0")
    send("civil", "place quay")
    time.sleep(3)
    wait("thief", "bag=1 locked=0 out=0 x=15700")
    frame("Cais")
    send("thief", "walk on")
    wait("thief", r"x=16[5-9]\d\d")
    send("thief", "walk off")
    wait("thief", "FUGA_CITY payout=0 saved=1 credits=1200")
    wait("civil", "players=2 .*locked=1", 65)
    assert (folder / "thief.cmd.base").read_text() == "1200,1,0,0"
    if args.capture:
        wait("thief", "FUGA_BASE credits=1200 hauls=1", 120)
        home = folder / "thief.cmd.home.png"
        for _ in range(120):
            if home.exists():
                time.sleep(.25)
                shutil.move(home, args.capture / "Base.png")
                break
            time.sleep(.2)
        else:
            raise TimeoutError("Base")
    print("PASS / three roles, report, arrest, delivery, cipher, boarding, continuity")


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
                print(role, "\n".join([s for s in tail(role) if re.search("BAY_STATE|FUGA_CITY|Error:|Fatal|Failure|Travel:|LogNet:", s)][-7:]))
            raise
        finally:
            for process in sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(25)
