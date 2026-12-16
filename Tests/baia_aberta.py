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
from shadyport_output import OUTPUT, capture_directory

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--development", action="store_true", help="Use the same editor module as Live")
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
    editor = "UnrealEditor-Cmd.exe" if args.development else "UnrealEditor-Win64-DebugGame-Cmd.exe"
    launch = [Path(engine) / "Engine/Binaries/Win64" / editor,
              ROOT / "Shadyport.uproject"]
endpoint = f"127.0.0.1:{args.port}"
sessions = {}


def start(who, url, *extra, render=False):
    options = ["-game", "-NoSound", "-nosplash", "-nop4", "-NoLiveCoding", "-unattended",
               "-NoSteam", "-NoAnalytics", "-NoCrashDialog", "-NoLogTimes", "-forcelogflush",
               "-windowed", "-ResX=1152", "-ResY=720", "-ExecCmds=t.MaxFPS 35",
               f"-ModelContextProtocolPort={18671+len(sessions)}", f"-UserDir={folder/who}",
               f"-abslog={folder/who}.log", f"-ShadyportBayProbe={folder/who}.cmd",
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
    start("civil", "/Game/Shadyport/Maps/Baia?listen?Profile=2", f"-port={args.port}", "-MULTIHOME=127.0.0.1")
    wait("civil", "job=2 ", 200)
    start("police", endpoint+"?Profile=1")
    wait("police", "job=1 ", 200)
    if args.capture:
        start("thief", "/Game/Shadyport/Maps/Menu?Base", f"-ShadyportBayFirst={args.port}")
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
    wait("police", "SHADYPORT_CITY payout=1 saved=1 credits=450")
    wait("thief", "out=1")
    send("civil", "place depot")
    use("civil")
    wait("civil", "SHADYPORT_CITY payout=2 saved=1 credits=300")
    wait("thief", "out=0")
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
    wait("thief", "SHADYPORT_CITY payout=0 saved=1 credits=950")
    wait("civil", "players=2 .*locked=1", 65)
    assert (folder / "thief.cmd.base").read_text() == "950,0,0,0"
    if args.capture:
        wait("thief", "SHADYPORT_BASE credits=950 hauls=0", 120)
        home = folder / "thief.cmd.home.png"
        for _ in range(120):
            if home.exists():
                time.sleep(.25)
                shutil.move(home, args.capture / "Base.png")
                break
            time.sleep(.2)
        else:
            raise TimeoutError("Base")
    print("PASS / three roles, report, arrest, delivery, shop theft, quay sale, continuity")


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
