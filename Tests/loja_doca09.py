"""Doca 09. Walk to the counter and buy through the Unreal viewport and controller."""
import hashlib
import re
import tempfile
import time

import baia_aberta as b


def state(pattern, seconds=6):
    end = time.monotonic() + seconds
    latest = ""
    while time.monotonic() < end:
        if b.sessions["thief"].poll() is not None:
            raise RuntimeError("Unreal exited")
        latest = next((s for s in reversed(b.tail("thief")) if "SHADYPORT_SHOP " in s), "")
        if re.search(pattern, latest):
            return latest
        time.sleep(.025)
    raise TimeoutError(pattern, latest)


def send(command):
    b.send("thief", command)


def key(name):
    send("shop key " + name)


def run():
    # Mouse hit tests need a real viewport even without persistent captures.
    b.args.capture = b.args.capture or b.folder / "frames"
    b.args.capture.mkdir(parents=True, exist_ok=True)
    b.start("thief", "/Game/Shadyport/Maps/PortoGaia?Admin?Simulacao?Profile=1", "-multiprocess", "-DockShopTest")
    b.wait("thief", "SHADYPORT_BLOCK reset profile=1", 240)
    send("block P")
    initial = state(r"view=0 near=0 slots=0 .*empty=1")
    ammo = re.search(r"ammo=(\d+)", initial).group(1)
    b.frame("entrada")
    key("One")
    key("Eight")
    key("Q")
    send("shop fire on")
    send("shop fire off")
    key("E")
    print(state(rf"view=0 near=0 slots=0 .*empty=1 ammo={ammo} "), flush=True)
    # Walk forward past the parked car, then move right into the painted area.
    send("walk on")
    state(r"pos=-1[567]\d\d,")
    send("walk off")
    send("shop strafe on")
    state("near=1")
    send("shop strafe off")
    print(state("view=0 near=1"), flush=True)
    b.frame("balcao")
    key("E")
    state(r"view=1 near=1 slots=0 .*cursor=1")
    b.frame("loja")
    send("shop click 8")
    print(state(r"view=1 .*slots=1 order=\[8\] selected=8 .*facet=2"), flush=True)
    key("Enter")
    key("Escape")
    key("Q")
    key("Two")
    state(r"view=0 .*slots=1 order=\[8\] selected=8 .*facet=2 .*cursor=0")
    b.frame("dueto")
    key("U")
    state(r"view=0 .*slots=1 order=\[8\] selected=8 .*facet=0 empty=0")
    key("Q")
    state(r"view=0 .*slots=1 order=\[8\] selected=8 .*facet=2 empty=0")
    key("E")
    key("Left")
    key("Up")
    key("Enter")
    send("shop click 0")
    state(r"slots=3 order=\[820\] selected=0 design=0 facet=0")
    key("One")
    state(r"order=\[028\]")
    key("E")
    key("Three")
    state(r"selected=8 .*facet=2")
    key("MouseScrollDown")
    state(r"selected=0 design=0 facet=0")
    key("B")
    send("shop click 1")
    state(r"view=2 .*slots=3 order=\[028\] selected=2 design=2")
    send("shop click 6")
    state(r"view=2 .*slots=3 .*selected=2")
    b.frame("inventario")
    key("B")
    key("E")
    for item in (1, 3, 4, 5, 6, 7, 9):
        send(f"shop click {item}")
    print(state(r"view=1 .*slots=10 order=\[0281345679\] selected=9 .*facet=3"), flush=True)
    b.frame("compras")
    key("Escape")
    key("Five")
    state(r"selected=3 design=3 facet=0")
    key("Q")
    state(r"selected=9 .*facet=3")
    key("Five")
    state(r"selected=3 design=3 facet=0")
    key("Zero")
    state(r"selected=9 .*facet=3")
    key("Two")
    state(r"selected=2 design=2 facet=0")
    b.frame("atalhos")
    send("block F5")
    state(r"view=0 near=0 slots=0 .*empty=1 .*cursor=0")
    send("block F6")
    key("B")
    state(r"view=0 .*slots=0")
    send("block F6")
    key("B")
    state(r"view=2 .*slots=0")
    key("Escape")
    log = (b.folder / "thief.log").read_text(encoding="utf-8", errors="replace")
    assert not (b.folder / "thief.cmd.base").exists()
    errors = [line for line in log.splitlines() if any(x in line for x in
              ("SHADYPORT_CITY payout=", "Ensure condition failed", "Fatal error:", ": Error:"))]
    assert not errors, errors[:8]
    loaded = re.search(r"InternalLoadLibrary: 'Shadyport' \('([^']+\.dll)'\)", log)
    if loaded:
        binary = b.Path(loaded.group(1)).resolve()
        print(binary.name, hashlib.sha256(binary.read_bytes()).hexdigest().upper())
    print("PASS Loja Doca 09")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="loja09-", dir=b.OUTPUT) as tmp:
        b.folder = b.Path(tmp)
        try:
            run()
        finally:
            for process in b.sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(40)
