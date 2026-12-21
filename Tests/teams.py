"""TestZone. One Windows Development process per visitor, localhost only."""
import argparse
import json
import os
import sys
import re
import shutil
import socket
import subprocess
import tempfile
import time
from pathlib import Path
from shadyport_output import OUTPUT, capture_directory
from shadyport_editor import launch_game

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "Builds/Shadyport/Windows/Shadyport/Binaries/Win64/Shadyport.exe"
MAP = "/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1"
MENU = "/Game/Shadyport/Maps/Menu"
TESTZONE_TARGETS = 12
# The run-over rig parks two cars beside the entrance (FShadyportBlock::BuildRig).
RIG_CARS = 2


def wait(label, predicate, timeout=35):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        value = predicate()
        if value:
            return value
        time.sleep(.12)
    raise RuntimeError(f"Timeout: {label}")


class Player:
    def __init__(self, app, run, name, url, render=False, extra=""):
        self.name = name
        self.log = run / (name + ".log")
        self.path = run / (name + ".txt")
        self.offset = 0
        self.last = {}
        self.messages = []
        self.samples = 0
        flags = ["-RenderOffscreen", "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384", "-windowed", "-ResX=900", "-ResY=600"] if render else ["-nullrhi"]
        self.proc = launch_game(
            [str(app), url, "-game", "-NoSound", "-NoSteam", "-NoAnalytics", "-unattended",
             "-nosplash", "-NoCrashDialog", "-forcelogflush", "-NoLogTimes", "-ExecCmds=t.MaxFPS 35",
             f"-abslog={self.log}", f"-UserDir={run / name}", f"-ShadyportBayProbe={self.path}",
             *flags, *extra.split()],
            cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)

    def read(self):
        if self.log.exists():
            with self.log.open("rb") as stream:
                stream.seek(self.offset)
                for raw in stream:
                    if not raw.endswith(b"\n"):
                        break
                    self.offset += len(raw)
                    line = raw.decode("utf8", errors="replace").strip()
                    if "SHADYPORT_TESTZONE_STATE " in line:
                        self.last = dict(re.findall(r"(\w+)=([^ ]+)", line))
                        self.samples += 1
                        if self.last["map"] != "TestZone" or self.last["city"] != "1":
                            raise AssertionError((self.name, line))
                    elif any(s in line for s in ("SHADYPORT_CONNECTION", "Error:", "Fatal error",
                                                  "Assertion failed", "listening on port", "Join succeeded")):
                        self.messages.append(line)
        if self.proc.poll() is not None:
            raise RuntimeError(f"{self.name} exited {self.proc.returncode}")
        return self.last

    def send(self, command):
        tmp = self.path.with_suffix(".tmp")
        tmp.write_text(command, encoding="ascii")
        # Windows can refuse an atomic replacement while the probe reads the previous command.
        for retry in range(21):
            try:
                tmp.replace(self.path)
                return
            except PermissionError as error:
                if getattr(error, "winerror", None) not in (5, 32) or retry == 20:
                    raise
                time.sleep(.025)

    def check(self, **expected):
        state = self.read()
        return all(state.get(key) == str(value) for key, value in expected.items())

    def notice(self, value):
        self.read()
        return any("SHADYPORT_CONNECTION " + value in m for m in self.messages)

    def returned_to_menu(self):
        return self.notice(f"RETURN map={MENU}")

    def leave(self):
        self.send("quit now")
        self.proc.wait(20)

    def stop(self):
        if self.proc.poll() is None:
            self.proc.kill()
            self.proc.wait(15)


def solo(app, run):
    p = Player(app, run, "solo", MAP)
    try:
        wait("testzone", lambda: p.check(mode=0, humans=1, bots=TESTZONE_TARGETS, cars=RIG_CARS, profile=1)
             and int(p.last["ms"]) > 500, 100)
        assert p.last["startxy"] == "-5120,0", p.last
        print("PASS TestZone solo", p.last)
    finally:
        p.stop()


def exercise(app, run, port, pictures):
    addr = f"127.0.0.1:{port}"
    all_players = []
    active = []

    def start(name, url=None, render=False, extra=""):
        player = Player(app, run, name, url or f"{addr}?Profile=0?ShadyportName={name}", render, extra)
        all_players.append(player)
        return player

    def stable(**expected):
        def agreed():
            if not all(p.check(humans=len(active), bots=TESTZONE_TARGETS, mode=2 if p is host else 3,
                               **expected) for p in active):
                return False
            ids = sorted(int(p.last["me"]) for p in active)
            return len(set(ids)) == len(active) and all(
                p.last["ids"] == ",".join(map(str, ids)) for p in active)
        wait(f"{len(active)} visitors {expected}", agreed, 40)
        print("TestZone", host.last["ids"], expected, flush=True)

    def starts():
        def separate():
            positions = [tuple(map(int, p.read()["startxy"].split(","))) for p in active]
            return len(set(positions)) == len(active) and all(
                abs(x+5120) < 800 and abs(y) < 800 for x, y in positions)
        wait("separate testzone entrances", separate, 15)

    def clock():
        times = [int(p.read()["ms"]) for p in active]
        assert max(times)-min(times) < 1200, times
        print("Clock spread (ms)", max(times)-min(times))

    def capture(player, title):
        if not pictures:
            return
        player.send("shot " + title)
        png = Path(str(player.path) + ".png")
        wait("capture", lambda: png.exists() and png.stat().st_size > 10000)
        time.sleep(.3)
        shutil.copyfile(png, pictures / (title + ".png"))
        png.unlink()

    try:
        host = start("Host", MAP+"?listen?MaxPlayers=3?ShadyportName=Ines",
                     extra=f"-port={port} -MULTIHOME=127.0.0.1")
        active.append(host)
        stable(cars=RIG_CARS)
        first = start("Rui", render=bool(pictures))
        active.append(first)
        stable()
        starts()
        assert first.last["name"] == "Rui" and host.last["name"] == "Ines"
        capture(first, "Dupla")
        host.send("drive " + first.last["me"])
        stable(cars=RIG_CARS+1, driver=first.last["me"])
        first.leave()
        active.remove(first)
        stable(cars=RIG_CARS+1, driver=-1)
        second = start("Rui2", addr+"?Profile=0?ShadyportName=Rui")
        active.append(second)
        stable()
        assert second.last["me"] != first.last["me"] and second.last["name"] == "Rui"
        host.send("pickup " + second.last["me"])
        stable(owner=second.last["me"])
        revision = int(host.last["rev"])
        late = start("Eva", render=bool(pictures))
        active.append(late)
        stable(owner=second.last["me"], rev=revision)
        starts()
        clock()
        second.leave()
        active.remove(second)
        stable(owner=-1, rev=revision+1)
        wait("single replicated drop", lambda: late.read()["bag"] == host.read()["bag"])
        x, y, z = map(int, host.last["bag"].split(","))
        assert abs(x+5120) < 800 and abs(y-36000) < 900 and 0 < z < 60, host.last
        contenders = [start("TryA", MAP), start("TryB", MAP)]
        wait("ready to race", lambda: all(p.check(mode=0) for p in contenders), 100)
        for p in contenders:
            p.send(f"join {port}")
        loser = wait("full", lambda: next((p for p in contenders if p.notice("FULL")), None), 90)
        winner = next(p for p in contenders if p != loser)
        active.append(winner)
        stable()
        wait("rejected client back in menu", loser.returned_to_menu)
        loser.stop()
        extra = start("Extra")
        wait("fresh connection refused", lambda: extra.notice("FULL"), 90)
        wait("fresh client back in menu", extra.returned_to_menu)
        extra.stop()
        starts()
        capture(late, "Completa")
        identity = late.last["me"]
        host.send("out " + identity)
        stable(out=identity)
        capture(late, "Reaparecer")
        stable(out=-1)
        assert late.last["me"] == identity and late.last["profile"] == "0"
        starts()
        clock()
        host.leave()
        for player in active[1:]:
            wait("lost "+player.name, lambda: player.notice("LOST"), 90)
            wait("back in menu "+player.name, player.returned_to_menu, 90)
        print("PASS TestZone network", sum(p.samples for p in all_players), "samples")
    except Exception:
        for p in all_players:
            print(p.name, p.proc.poll(), p.last, *p.messages[-4:], sep="\n")
            if p.proc.poll() not in (0, None) and p.log.exists():
                print(p.log.read_bytes()[-500:].decode(errors="replace"))
        raise
    finally:
        for p in all_players:
            p.stop()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--executable", type=Path, default=APP)
    parser.add_argument("--port", type=int, default=17931)
    parser.add_argument("--pictures", type=capture_directory)
    parser.add_argument("--solo", action="store_true")
    args = parser.parse_args()
    if not os.environ.get("SHADYPORT_TESTAR"):
        sys.exit(subprocess.call([sys.executable, "-B", ROOT / "Tools/Testar.py",
                                  "-n", "1" if args.solo else "4", "--", __file__, *sys.argv[1:]]))
    app = args.executable.resolve()
    if not app.is_file():
        parser.error(f"Executável do jogo em falta: {app}")
    if not args.solo:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
            sock.bind(("127.0.0.1", args.port))
    if args.pictures:
        args.pictures.mkdir(parents=True, exist_ok=True)
    OUTPUT.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUTPUT, prefix="testzone-net-") as folder:
        try:
            if args.solo:
                solo(app, Path(folder))
            else:
                exercise(app, Path(folder), args.port, args.pictures)
        except Exception as exc:
            evidence = OUTPUT / "qa" / Path(folder).name
            try:
                evidence.mkdir(parents=True)
                (evidence / "failure.json").write_text(json.dumps({
                    "command": [sys.executable, "-B", *sys.argv], "error": repr(exc),
                    "cwd": str(Path.cwd()), "executable": str(app)
                }, indent=2), encoding="utf-8")
                for log in Path(folder).glob("*.log"):
                    with log.open("rb") as stream:
                        stream.seek(max(0, log.stat().st_size - 128 * 1024))
                        (evidence / log.name).write_bytes(stream.read())
                print("Failure evidence:", evidence)
            except OSError as problem:
                print("Could not save evidence:", problem)
            raise
