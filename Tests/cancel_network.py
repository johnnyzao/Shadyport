"""python Tools/RunTest.py -n 3 -- Tests/cancel_network.py   (mesmos argumentos de plates_network.py)

Firing in the middle of the plate or the medical kit cancels the gesture and the progress on both screens, without spending the item.
The next use starts from zero and takes the full time. Real client click, listen server and an observer.
"""
import re
import socket
import tempfile
import time

from economy import bay, state
from plates_network import check, mark, quick, seen

PLATE, KIT = 19, 17
KEYS = {PLATE: "Three", KIT: "Six"}  # Atalhos do equipamento da sala Alpha


def wait(test, message, seconds=6):
    end = time.monotonic() + seconds
    while not test():
        if time.monotonic() > end:
            raise TimeoutError(message)
        time.sleep(.02)


def last(who, start, key):
    rows = seen(who, start)
    return rows[-1][key] if rows else None


def begin(item):
    start = mark()
    quick("thief", "press " + KEYS[item])
    wait(lambda: any(s["item"] for s in seen("thief", start)), "gesture")
    check(seen("thief", start)[-1]["item"] == item, "expected item", seen("thief", start))
    return start


def uses(start, item):
    return [[s for s in seen(who, start) if s["item"] == item] for who in ("thief", "civil")]


def cancel(item, name, phase):
    start = begin(item)
    wait(lambda: (last("civil", start, "phase") or 0) >= phase, "phase before the shot")
    bay.send("thief", "press LeftMouseButton .15")
    wait(lambda: all(last(who, start, "item") == 0 for who in ("thief", "civil")), "cancelled on both screens", 3)
    state("applying=0")
    time.sleep(.5)
    for use in uses(start, item):
        check(use and max(s["phase"] for s in use) < 95, f"{name} cut short", use[-3:])
    for who in ("thief", "civil"):
        rows = seen(who, start)
        check(not rows[-1]["body"], f"{name} left the hand", rows[-3:])
        check((rows[-1]["armor"], rows[-1]["hp"]) == (rows[0]["armor"], rows[0]["hp"]), f"{name} had no effect",
              [rows[0], rows[-1], "phases: " + " ".join(f"{s['phase']}/{s['item']}/{s['armor']}" for s in rows)])
    cut = [max(s["phase"] for s in use) for use in uses(start, item)]
    print(f"PASS / {name}: shot cancels at {cut[0]}% owner, {cut[1]}% observer", flush=True)
    return uses(start, item)[1][0]["start"]


def complete(item, name, seconds, before):
    """The item was kept, and the new use has its own clock from zero."""
    start = begin(item)
    began = time.monotonic()
    wait(lambda: all(last(who, start, "item") == 0 for who in ("thief", "civil")), "completed", seconds + 5)
    took = time.monotonic() - began
    for use in uses(start, item):
        check(len({s["start"] for s in use}) == 1 and use[0]["start"] > before, f"{name} new clock", use[:2])
        check(use[0]["phase"] < 45, f"{name} starts from zero", use[:2])
        check(use[-1]["phase"] >= 85, f"{name} runs to the end", use[-2:])
    check(took > seconds * .55, f"{name} full duration {took:.2f}", [])
    print(f"PASS / {name}: next use starts at zero and completes", flush=True)
    return start


def trade(key):
    return int(re.findall(rf" {key}=(\d+)", [s for s in bay.tail("thief") if "TRADE_STATE" in s][-1])[0])


def plate_hit():
    # The probe ignores repeated commands and this one does not accept a suffix.
    bay.send("police", "place platehit")
    quick("police", "idle")


def exercise():
    opts = ["-TradeTest", "-ShadyportConsumeTest", "-ShadyportPlateWatch", "-multiprocess", "-NoAssetRegistryCacheWrite",
            "-NoSaveConfig", "-NoShaderWorker", "-NoShadyportBooking", "-ResX=480", "-ResY=300",
            "-dpcvars=r.ScreenPercentage=40,sg.ShadowQuality=0,sg.GlobalIlluminationQuality=0,sg.ReflectionQuality=0,"
            "sg.PostProcessQuality=0,sg.EffectsQuality=0"]
    # The Alpha room gives vest, plates and kits to everyone. The side alternates: host, opposite observer and owner.
    bay.start("police", "/Game/Shadyport/Maps/TestZone?listen?Alpha?MaxPlayers=4", f"-port={bay.args.port}",
              "-MULTIHOME=127.0.0.1", *opts, render=True)
    bay.wait("police", "SHADYPORT_TESTZONE_STATE .*humans=1 ", 300)
    bay.start("civil", bay.endpoint + "?Alpha", *opts, render=True)
    bay.wait("civil", "SHADYPORT_TESTZONE_STATE .*humans=2 ", 300)
    bay.start("thief", bay.endpoint + "?Alpha", *opts, render=True)
    bay.wait("thief", "SHADYPORT_TESTZONE_STATE .*humans=3 ", 300)
    bay.wait("thief", "job=0 ")  # The PLATE_WATCH log only follows the thieves' side
    state("applying=0 armor=[1-9]", seconds=60)
    time.sleep(11)  # Proteção de entrada

    full = trade("armor")
    plate_hit()
    wait(lambda: trade("armor") < full, "armour damaged")
    hurt = trade("armor")
    for _ in range(5):  # The room's five plates: if a shot spent one, the next one would not start
        before = cancel(PLATE, "plate", 20)
    start = complete(PLATE, "plate", 2., before)
    time.sleep(.5)
    check(seen("civil", start)[-1]["armor"] > hurt, "plate protects after a full use", seen("civil", start)[-2:])

    while trade("armor"):
        plate_hit()
    quick("police", "place hurt40")
    time.sleep(1)
    for _ in range(3):  # The room's three kits
        before = cancel(KIT, "medkit", 45)
    start = complete(KIT, "medkit", 5., before)
    time.sleep(.5)
    rows = seen("civil", start)
    check(rows[0]["hp"] < 100 and rows[-1]["hp"] == 100, "medkit heals after a full use", [rows[0], rows[-1]])
    print("SHADYPORT_TEST PASS cancelar_rede", flush=True)


if __name__ == "__main__":
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", bay.args.port))
    with tempfile.TemporaryDirectory(prefix="cancelar-rede-", dir=bay.OUTPUT) as tmp:
        bay.folder = bay.Path(tmp)
        try:
            exercise()
        except Exception:
            for role in bay.sessions:
                lines = bay.tail(role)
                print(*[s for s in lines if "Fatal error" in s or "Assertion failed" in s or "UnrealEditor-Shadyport" in s][-16:], sep="\n")
                print(role, *[s for s in lines if re.search("SHADYPORT_|TRADE_STATE|PLATE_WATCH|Error:|Fatal|Login|Travel", s)][-12:], *lines[-4:], sep="\n")
            raise
        finally:
            for process in bay.sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(30)
