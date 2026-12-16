"""Two local Unreal processes. The fixture moves the players and simulates a fall.
All purchases, grabs, raids, detentions and boarding use the normal input and server.
"""
import re
import socket
import tempfile
import time
import baia_aberta as bay


def state(pattern, who="thief", seconds=35):
    end = time.monotonic() + seconds
    line = ""
    while time.monotonic() < end:
        if bay.sessions[who].poll() is not None:
            raise RuntimeError(f"{who} exited")
        lines = [s for s in bay.tail(who) if "TRADE_STATE" in s]
        if lines:
            line = lines[-1]
            if re.search(pattern, line):
                print(who, line, flush=True)
                return
        time.sleep(.15)
    raise TimeoutError((pattern, line))


def tap(action):
    bay.send("thief", "tap " + action)


def place(name):
    bay.send("police", "place " + name)
    time.sleep(.3)


def exercise():
    old = bay.folder / "thief.cmd.base"
    old.write_text("1200,1,0,0")
    opts = ["-TradeTest", "-multiprocess", "-NoAssetRegistryCacheWrite", "-NoSaveConfig", "-NoShaderWorker"]
    bay.start("police", "/Game/Shadyport/Maps/Baia?listen?Profile=1", f"-port={bay.args.port}",
              "-MULTIHOME=127.0.0.1", *opts)
    state("ready=1", "police", 240)
    bay.start("thief", bay.endpoint + "?Profile=0", *opts)
    state("ready=1 shop=0 bag=0 credits=1200 pack=0 vest=0 used=0 cap=2 goods=0 boxes=0", seconds=240)
    place("market")
    bay.wait("thief", "x=-9095")
    bay.frame("Fachada")
    bay.use("thief")
    state("shop=1")
    bay.frame("Loja")
    tap("down")
    tap("enter")
    bay.wait("thief", "SHADYPORT_CITY notice=Insufficient balance")
    assert old.read_text() == "1200,1,0,0"
    tap("up")
    tap("enter")
    state("credits=0 pack=1 vest=0 used=0 cap=4")
    state("seen=1", "police")
    if bay.args.capture:
        state("meshes=1")
    tap("store")
    state("credits=0 pack=0 vest=0 used=0 cap=2")
    tap("enter")
    state("credits=0 pack=1 vest=0 used=0 cap=4")
    tap("close")
    state("shop=0")
    bay.send("thief", "map on")
    bay.frame("Mapa")
    bay.send("thief", "map off")
    place("silk")
    bay.use("thief")
    state("used=1 cap=4 goods=450 boxes=0")
    bay.use("thief")
    bay.wait("thief", "SHADYPORT_CITY notice=Shop empty")
    assert old.read_text() == "0,1,0,0,2,1,0,0,0"
    place("card")
    place("arrest")
    bay.use("police")
    state("pack=1 .*goods=0 boxes=0 .*out=1")
    state("pack=1 .*goods=0 boxes=0 .*out=0")
    state("credits=450 pack=0", "police")
    place("watch")
    bay.use("thief")
    state("used=2 cap=4 goods=950 boxes=0")
    place("fall")
    state("pack=1 .*goods=0 boxes=1 .*out=1")
    state("pack=1 .*goods=0 boxes=1 .*out=0")
    place("watch2")
    bay.use("thief")
    state("used=2 cap=4 goods=950 boxes=0")
    tap("bag")
    state("bag=1")
    bay.frame("Carga")
    tap("close")
    place("quay")
    time.sleep(2.5)
    state("credits=0 pack=1 .*goods=950 boxes=0")
    place("exchange")
    bay.wait("thief", "SHADYPORT_CITY payout=0 saved=1 credits=950 value=950 pack=1")
    bay.wait("police", "players=1 .*locked=1", 100)
    assert old.read_text() == "950,1,0,0,2,1,0,0,0"
    # Same profile and a fresh controller. No starting grant or duplicate payment.
    bay.sessions["thief"].terminate()
    bay.sessions["thief"].wait(30)
    (bay.folder/"thief.cmd").unlink(missing_ok=True)
    (bay.folder/"thief.log").rename(bay.folder/"visit.log")
    bay.start("thief", bay.endpoint + "?Profile=0", *opts)
    state("credits=950 pack=1 vest=0 used=0 cap=4 goods=0 boxes=0", seconds=180)
    if bay.args.capture:
        state("meshes=1")
    place("market2")
    bay.use("thief")
    state("shop=1")
    # Consumables are the last section. The arrows move inside the grid.
    for step in range(3):
        bay.send("thief", f"press Tab {step}")
    tap("right")
    tap("enter")
    state("credits=875 pack=1 vest=0 used=1")
    tap("store")
    state("credits=875 pack=1 vest=0 used=0")
    tap("enter")
    state("credits=875 pack=1 vest=0 used=1")
    tap("close")
    tap("bag")
    tap("enter")
    bay.wait("thief", "SHADYPORT_CITY notice=Health full")
    state("credits=875 .*used=1")
    print("PASS / profile migration, purchases, replication, store, raid, cooldown, arrest, death, player drop, ferry sale, reconnect, consumable")


if __name__ == "__main__":
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", bay.args.port))
    with tempfile.TemporaryDirectory(prefix="economia-", dir=bay.OUTPUT) as tmp:
        bay.folder=bay.Path(tmp)
        if bay.args.capture:
            bay.args.capture.mkdir(parents=True, exist_ok=True)
        try:
            exercise()
        except Exception:
            for role in bay.sessions:
                print(role, "\n".join([s for s in bay.tail(role)
                      if re.search("BAY_STATE|SHADYPORT_CITY|Error:|Fatal|Failure|Travel:|LogNet:",s)][-10:]))
            raise
        finally:
            for process in bay.sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(30)
