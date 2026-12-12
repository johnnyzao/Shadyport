"""Windows Development build. One real process per participant, localhost only."""
import argparse
import re
import shutil
import socket
import subprocess
import tempfile
import time
from pathlib import Path
from fuga_output import OUTPUT, capture_directory

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "Builds/FUGA/Windows/Fuga/Binaries/Win64/Fuga.exe"
MAP = "/Game/Fuga/Maps/Baia"
MENU = "/Game/Fuga/Maps/Mostruario"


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
        self.allow_bots = False
        flags = ["-RenderOffscreen", "-windowed", "-ResX=900", "-ResY=600"] if render else ["-nullrhi"]
        self.proc = subprocess.Popen(
            [str(app), url, "-game", "-NoSound", "-NoSteam", "-NoAnalytics", "-unattended",
             "-nosplash", "-NoCrashDialog", "-forcelogflush", "-NoLogTimes", "-ExecCmds=t.MaxFPS 35",
             f"-abslog={self.log}", f"-UserDir={run / name}", f"-FugaTeamProbe={self.path}",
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
                    if "FUGA_TEAM " in line:
                        self.last = dict(re.findall(r"(\w+)=([^ ]+)", line))
                        self.samples += 1
                        if (not self.allow_bots and self.last["bots"] != "0/0") or "!" in self.last["seats"]:
                            raise AssertionError((self.name, line))
                    elif any(s in line for s in ("FUGA_CONNECTION", "Error:", "Fatal error",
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
        return any("FUGA_CONNECTION " + value in m for m in self.messages)

    def returned_to_menu(self):
        return self.notice(f"RETURN map={MENU}")

    def leave(self):
        self.send("quit now")
        self.proc.wait(20)

    def stop(self):
        if self.proc.poll() is None:
            self.proc.kill()
            self.proc.wait(15)


def training(app, run):
    for label, flags in (("normal", ""), ("override", "-FugaTraining -NoBots"), ("training", "-FugaTraining")):
        p = Player(app, run, label, MAP, extra=flags)
        p.allow_bots = label == "training"
        expected = "5/5" if p.allow_bots else "0/0"
        try:
            wait(label, lambda: p.check(mode=0, humans=1, bots=expected) and int(p.last["ms"]) > 0)
            p.send("practice on")
            time.sleep(1.6)
            assert p.check(humans=1, bots="0/0"), p.last
            p.send("practice off")
            time.sleep(.6)
            p.send("practice on")
            time.sleep(1.6)
            assert p.check(humans=1, bots=expected), p.last
            print("PASS", label, expected, "after two P presses")
        finally:
            p.stop()


def exercise(app, run, port, pictures):
    addr = f"127.0.0.1:{port}"
    all_players = []
    active = []

    def start(name, url=None, render=False, extra=""):
        player = Player(app, run, name, url or f"{addr}?FugaName={name}", render, extra)
        all_players.append(player)
        return player

    def stable(n, timeout=40, **expected):
        def agreed():
            if len(active) != n or not all(p.check(humans=n, states=n, cars=2, **expected) for p in active):
                return False
            seats = host.last["seats"].split(",")
            ids = {x for x in seats if x != "-"}
            return (len(ids) == n and ids == {p.last["me"] for p in active}
                    and all(p.last["seats"] == host.last["seats"] and
                            seats[int(p.last["slot"])] == p.last["me"] and
                            p.last["mode"] == ("2" if p == host else "3") for p in active))
        wait(f"{n} connected {expected}", agreed, timeout)
        return host.last["seats"]

    def check_starts():
        # Check actual replicated pawns, including late arrivals and respawns.
        def separated():
            locations = [p.read().get("startxy", "") for p in active]
            if not all(locations) or len(set(locations)) != len(active):
                return False
            for player, pos in zip(active, locations):
                x, y = map(float, pos.split(","))
                side = 1 if int(player.last["slot"]) >= 3 else -1
                if abs(x+13700) > 5 or min(abs(y-side*11500-lane) for lane in (-300, 0, 300)) > 5:
                    return False
            return locations
        print("Distinct starts", wait("six separate player starts", separated, 10))

    def clock():
        times = [int(p.read()["ms"]) for p in active]
        assert max(times)-min(times) < 1200, times
        print("Clock spread (ms)", max(times)-min(times), "ping (ms)", [p.last["ping"] for p in active[1:]])

    def capture(player, title, tab=True):
        if not pictures:
            return
        if tab:
            player.send("tab on")
            time.sleep(.75)
        player.send("shot " + title)
        png = Path(str(player.path) + ".png")
        wait("capture", lambda: png.exists() and png.stat().st_size > 10000)
        time.sleep(.3)
        shutil.copyfile(png, pictures / (title + ".png"))
        png.unlink()
        if tab:
            player.send("tab off")
            time.sleep(.45)

    def pickup(player):
        wait("round running", lambda: int(host.read()["ms"]) > 0)
        host.send("safe " + player.last["slot"])
        time.sleep(.9)
        player.send("use on")
        stable(len(active), owner=player.last["me"], lock=0, win=0)
        player.send("use off")
        # The host may also carry. Let its controller read the release before the deck command.
        time.sleep(.65)

    def deliver(player, expected):
        host.send("deck " + player.last["slot"])
        stable(len(active), win=expected)

    def reset(n):
        revision = int(host.last["rev"]) + 1
        stable(n, win=0, lock=1, owner=-1, rev=revision, riders=0, out=0)
        wait("countdown", lambda: int(host.read()["ms"]) > 300)

    try:
        host = start("Host", MAP+"?listen?FugaName=Ines", extra=f"-port={port} -MULTIHOME=127.0.0.1")
        active.append(host)
        stable(1, timeout=90)
        first = start("Rui", render=bool(pictures), extra="-FugaTraining")
        active.append(first)
        pair = stable(2, timeout=100)
        assert pair.split(",")[3] == first.last["me"] and first.last["name"] == "Rui", first.last
        assert host.last["name"] == "Ines", host.last
        first.send("practice on")
        time.sleep(1.3)
        first.send("practice off")
        print("Pair", pair, "4 vacancies")
        capture(first, "Dupla")
        pickup(first)
        deliver(first, 2)
        reset(2)
        assert stable(2) == pair
        print("Pair delivery and reset OK")
        first.send("car on")
        stable(2, driver=first.last["me"], riders=8)
        first.leave()
        active.remove(first)
        stable(1, driver=-1, riders=0)
        print("Driver left, seat and car free")
        second = start("Rui2", addr+"?FugaName=Rui")
        active.append(second)
        stable(2)
        assert second.last["me"] != first.last["me"] and second.last["slot"] == "3"
        pickup(second)
        late = start("Eva", render=bool(pictures))
        active.append(late)
        stable(3, owner=second.last["me"], lock=0, rev=host.last["rev"], win=0)
        clock()
        revision = int(host.last["rev"])
        second.leave()
        active.remove(second)
        stable(2, rev=revision+1, owner=-1, lock=0)
        bag = host.last["bag"]
        assert late.last["bag"] == bag
        x, y, z = (int(value) for value in bag.split(","))
        assert abs(x-910) < 20 and abs(y-92) < 20 and abs(z-225) < 20, bag
        print("Carrier left, single drop", bag)
        reserve = start("Warm", MAP)
        wait("warm", lambda: reserve.check(mode=0))
        pickup(host)
        deliver(host, 1)
        reserve.send(f"join {port}")
        active.append(reserve)
        stable(3, win=1, lock=0, owner=host.last["me"])
        print("Late arrival during result OK")
        reset(3)
        for name in ("Luis", "Ana"):
            active.append(start(name))
        stable(5)
        contenders = [start("TryA", MAP), start("TryB", MAP)]
        wait("ready to race", lambda: all(p.check(mode=0) for p in contenders))
        for p in contenders:
            p.send(f"join {port}")
        loser = wait("full", lambda: next((p for p in contenders if p.notice("FULL")), None))
        winner = next(p for p in contenders if p != loser)
        active.append(winner)
        full = stable(6)
        assert "-" not in full
        print("Last seat", winner.name, "rejected", loser.name, "3+3", full)
        wait("rejected client back in menu", loser.returned_to_menu)
        loser.stop()
        seventh = start("Extra", render=bool(pictures))
        wait("seventh connection", lambda: seventh.notice("FULL"), 75)
        wait("fresh client back in menu", seventh.returned_to_menu)
        assert stable(6) == full
        seventh.stop()
        print("Fresh seventh process refused and notified")
        check_starts()
        capture(late, "Completa")
        host.send("out " + late.last["slot"])
        stable(6, out=1 << int(late.last["slot"]))
        capture(late, "Reaparecer")
        assert stable(6, out=0) == full
        check_starts()
        print("Respawn with unchanged team OK")
        for index, result in enumerate((1, 2, 1), 1):
            player = next(p for p in active if p.last["slot"] == ("0" if result == 1 else "3"))
            pickup(player)
            deliver(player, result)
            assert stable(6, win=result) == full
            clock()
            reset(6)
            assert stable(6) == full
            check_starts()
            print("3v3 round", index, "result", result, "reset", full)
        host.leave()
        for player in active[1:]:
            wait("lost "+player.name, lambda: player.notice("LOST"), 90)
            wait("back in menu "+player.name, player.returned_to_menu, 90)
        print("Host left, all five notified and back in the Mostruário")
        print("PASS", sum(p.samples for p in all_players), "samples")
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
    parser.add_argument("--training", action="store_true")
    args = parser.parse_args()
    app = args.executable.resolve()
    if not app.is_file():
        parser.error(f"Executável do jogo em falta: {app}")
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", args.port))
    if args.pictures:
        args.pictures.mkdir(parents=True, exist_ok=True)
    OUTPUT.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUTPUT, prefix="teams-") as folder:
        if args.training:
            training(app, Path(folder))
        else:
            exercise(app, Path(folder), args.port, args.pictures)
