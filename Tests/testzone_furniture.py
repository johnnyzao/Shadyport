"""The furniture standing in the TestZone: seen from the entrance, opened with E, refilled after walking away.

python Tools/RunTest.py -n 1 -- Tests/testzone_furniture.py --development
"""
import re
import shutil
import tempfile
import time
from pathlib import Path
import open_bay as bay
import heist_network as h

h.bay = bay
who = "zone"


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


def refills():
    text = (bay.folder / f"{who}.log").read_text(encoding="utf-8", errors="replace")
    return len(re.findall(r"SHADYPORT_TESTZONE furniture=Drawers items=2", text))


def hold(key, seconds):
    bay.send(who, f"{key} on")
    time.sleep(seconds)
    bay.send(who, f"{key} off")
    time.sleep(.5)


def along():
    text = (bay.folder / f"{who}.log").read_text(encoding="utf-8", errors="replace")
    return int(re.findall(r"startxy=(-?\d+),", text)[-1])


def press(action):
    """Like bay.send without its .6 s pause, so the runner stops where asked."""
    cmd, pending = bay.folder / f"{who}.cmd", bay.folder / f"{who}.cmd.tmp"
    pending.write_text(action)
    until = time.monotonic() + 2
    while True:
        try:
            pending.replace(cmd)
            return
        except PermissionError:
            if time.monotonic() >= until:
                raise
            time.sleep(.02)


def look(yaw):
    h.publish(who, "look", yaw)
    time.sleep(1)


def approach():
    """Stop level with the chest, which stands at -4720 and 210 to the side. Reach is 252 cm."""
    press("run on")
    until = time.monotonic() + 8
    while along() < -4880:
        if time.monotonic() > until:
            press("run off")
            raise AssertionError(("blocked before the chest", along()))
        time.sleep(.02)
    press("run off")
    time.sleep(1)
    h.check(-4840 < along() < -4600, "stopped out of reach", along())


def run():
    h.start_checked(who, "/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=0", "-HeistTest", "-multiprocess",
                    "-NoSaveConfig", "-NoAssetRegistryCacheWrite", render=True)
    bay.wait(who, r"SHADYPORT_TESTZONE_STATE .* ms=\d{4,} ", 240)
    time.sleep(4)
    h.check(refills() == 1, "furniture missing", refills())
    shot("entrance")
    approach()
    look(90)
    shot("near")
    # The drawers travel for two seconds. Letting go early closes them again.
    hold("use", .3)
    time.sleep(.7)
    shot("released")
    bay.send(who, "use on")
    time.sleep(.3)
    shot("halfway")
    time.sleep(2)
    bay.send(who, "use off")
    time.sleep(.5)
    shot("open")
    bay.send(who, "tap close")
    time.sleep(.5)
    shot("open-closed-panel")
    look(0)
    hold("run", 2.2)
    time.sleep(1)
    h.check(refills() == 2, "no refill after walking away", refills())
    shot("away")
    print("PASS TestZone furniture: present, opened, refilled", bay.folder, flush=True)


if __name__ == "__main__":
    bay.folder = Path(tempfile.mkdtemp(prefix="testzone-furniture-", dir=bay.OUTPUT))
    try:
        run()
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
            proc.wait(30)
