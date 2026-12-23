"""The chest of drawers in the TestZone warehouse: free entrance, opened with E, refilled after walking away.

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


def run():
    h.start_checked(who, "/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=0", "-HeistTest", "-multiprocess",
                    "-NoSaveConfig", "-NoAssetRegistryCacheWrite", render=True)
    bay.wait(who, r"SHADYPORT_TESTZONE_STATE .* ms=\d{4,} ", 240)
    time.sleep(4)
    h.check(refills() == 1, "furniture missing", refills())
    shot("entrance")
    bay.send(who, "testzone cash")
    time.sleep(1)
    shot("cash-table")
    bay.send(who, "testzone drawers")
    time.sleep(1)
    shot("near")
    # The key held for 1.5 s opens it. The drawers open one by one from the bottom and the loot leaves them.
    bay.send(who, "use on")
    time.sleep(1.5)
    bay.send(who, "use off")
    shot("first-drawer")
    time.sleep(.6)
    shot("halfway")
    time.sleep(3)
    shot("open")
    # GameAndUI releases the pointer. A second E must restore GameOnly.
    log = bay.folder / f"{who}.log"
    def capture_mode():
        changes = re.findall(r"MouseCaptureMode Changed, .* -> (\w+)", log.read_text(errors="replace"))
        return changes[-1] if changes else None

    h.check(capture_mode() == "CaptureDuringMouseDown", "drawers panel did not open")
    bay.send(who, "tap use")
    time.sleep(.5)
    h.check(capture_mode() == "CapturePermanently_IncludingInitialMouseDown", "Interact did not restore game input")
    shot("open-closed-panel")
    bay.send(who, "testzone entrance")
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
