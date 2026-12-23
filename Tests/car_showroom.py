"""Exercise the car kiosk through the TestZone controller after the camera blend."""
import tempfile
import time

import open_bay as b
from dock09_shop import key, send, state


def run():
    b.start("thief", "/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit",
            "-multiprocess", "-ShadyportBlockTest", "-DockShopTest", render=True)
    state("view=0 ", 180)
    send("shop kiosk")
    state("pos=-4515,-895")
    time.sleep(2)
    b.frame("kiosk")
    key("E")
    time.sleep(1)
    print(state("view=4 .*cursor=1"))
    b.frame("showroom")
    key("Right")
    key("Down")
    key("LeftMouseButton")
    state("view=4 .*cursor=1")
    key("Escape")
    state("view=0 .*cursor=0")
    key("E")
    state("view=4 ")
    send("press E")  # The probe ignores identical consecutive commands.
    state("view=0 ")
    send("shop cars")
    state("view=3 ")
    key("Escape")
    state("view=0 ")
    key("E")
    state("view=4 ")
    send("press2d 860 630")
    state("view=0 ")
    b.wait("thief", r"SHADYPORT_TESTZONE car=\d+ bay=\d+", 30)
    print("PASS car kiosk, navigation, close, reopen and catalogue")


if __name__ == "__main__":
    b.folder = b.Path(tempfile.mkdtemp(prefix="showroom-", dir=b.OUTPUT))
    print(b.folder, flush=True)
    if b.args.capture:
        b.args.capture.mkdir(parents=True, exist_ok=True)
    try:
        run()
    finally:
        for proc in b.sessions.values():
            if proc.poll() is None:
                proc.terminate()
                proc.wait(40)
