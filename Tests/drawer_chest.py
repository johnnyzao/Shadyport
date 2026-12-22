"""Look at the drawer chest in house H1, closed, being opened and emptied, from two spots.

python Tools/RunTest.py -n 1 -- Tests/drawer_chest.py --development
"""
import shutil
import tempfile
import time
from pathlib import Path
import open_bay as bay
import heist_network as h

h.bay = bay
who = h.A


def shot(name):
    source = bay.folder / f"{who}.cmd.png"
    source.unlink(missing_ok=True)
    bay.send(who, f"shot {name}")
    until = time.monotonic() + 20
    while time.monotonic() < until:
        if source.exists() and source.stat().st_size:
            time.sleep(.3)
            shutil.move(source, bay.folder / f"{name}.png")
            return
        time.sleep(.2)
    raise TimeoutError(name)


def run():
    h.start_checked(who, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=0", f"-port={bay.args.port}",
                    "-MULTIHOME=127.0.0.1", "-HeistTest", "-TradeTest", "-multiprocess",
                    "-NoSaveConfig", "-NoAssetRegistryCacheWrite", render=True)
    bay.wait(who, "job=0 ", 240)
    first = h.until(who, lambda s: s["ready"] == "1", "ready", 60)
    pid = int(first["pid"])
    drawers = h.items(first, "box0")
    h.check(len(drawers) == 2, drawers)
    bag = h.totals(h.items(first))
    def views(state):
        for spot, yaw in (("left", 195), ("drawer", 180)):
            h.command(who, spot, pid)
            h.command(who, "look", yaw)
            time.sleep(3)
            shot(f"{state}-{spot}")

    views("closed")
    h.until(who, lambda s: int(s["near"]) == 0, "drawer")
    h.command(who, "use", 1)
    try:
        h.until(who, lambda s: s["mode"] == "2" and h.items(s, "ext") == drawers, "open", 10)
    finally:
        h.command(who, "use", 0)
    h.command(who, "close")
    h.until(who, lambda s: s["mode"] == "0", "closed")
    views("open")
    h.command(who, "use", 1)
    try:
        h.until(who, lambda s: s["mode"] == "2", "open again", 10)
    finally:
        h.command(who, "use", 0)
    for row in list(drawers):
        h.click(who, row, drawers, bag)
    h.command(who, "close")
    h.until(who, lambda s: s["mode"] == "0", "closed")
    end = h.command(who)
    h.check(end["locks"][0] == "1" and not h.items(end, "box0"), end)
    views("empty")
    log = (bay.folder / f"{who}.log").read_text(encoding="utf-8", errors="replace")
    for bad in ("missing usage flag", "Default Material will be used", "Failed to compile Material", "Failed to load '/Game/Shadyport/Environments/Interiors", "Failed to find object 'StaticMesh /Game/Shadyport/Environments/Interiors"):
        h.check(bad not in log, bad)
    print("PASS drawer chest: closed, opened, emptied, six captures", flush=True)


if __name__ == "__main__":
    bay.folder = Path(tempfile.mkdtemp(prefix="drawer-chest-", dir=bay.OUTPUT))
    print(bay.folder, flush=True)
    try:
        run()
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
            proc.wait(30)
