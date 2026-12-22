"""Photograph one piece of furniture outdoors, in daylight, spawned from the administrator menu.

python Tools/RunTest.py -n 1 -- Tests/furniture_photo.py MODEL --development    MODEL is 0 to 41, the inventory row minus one.
"""
import re
import shutil
import sys
import tempfile
import time
from pathlib import Path

model = int(sys.argv.pop(1))
import open_bay as bay
import heist_network as h

h.bay = bay
who = "photo"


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


def turn(state):
    """All around, because the spawned piece can face any way and the character may hide it."""
    for yaw in range(0, 360, 30):
        h.command(who, "look", yaw)
        time.sleep(.6)
        shot(f"{state}-{yaw:03}")


def run():
    h.start_checked(who, "/Game/Shadyport/Maps/PortoGaia?Admin?Profile=0", "-HeistTest", "-multiprocess",
                    "-NoSaveConfig", "-NoAssetRegistryCacheWrite", render=True)
    bay.wait(who, r"BAY_STATE job=0 players=1 .* ms=\d{4,}", 240)
    time.sleep(4)
    bay.send(who, f"testheistadmin {712000+model}")
    bay.wait(who, r"BAY_STATE", 20)
    time.sleep(4)
    text = (bay.folder / f"{who}.log").read_text(encoding="utf-8", errors="replace")
    h.check(re.search(rf"HEIST_ADMIN index={712000+model} .*spawned=1 msg=Spawned", text), "not spawned")
    turn("closed")
    bay.send(who, "use on")
    time.sleep(2.5)
    bay.send(who, "use off")
    bay.send(who, "tap close")
    time.sleep(1)
    turn("used")
    print("PASS photo", bay.folder, flush=True)


if __name__ == "__main__":
    bay.folder = Path(tempfile.mkdtemp(prefix="furniture-photo-", dir=bay.OUTPUT))
    try:
        run()
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
            proc.wait(30)
