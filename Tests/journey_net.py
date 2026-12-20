"""Two processes, death, recovery, dock, restart, abandoned visit and test kit.

Run from the root with python Tools/Testar.py -n 2 -- Tests/journey_net.py --development
"""
from pathlib import Path
import tempfile

import baia_aberta as bay
from economia import state
from journey_profile import Item, path, read, seed


OPTIONS = ("-TradeTest", "-multiprocess", "-NoAssetRegistryCacheWrite", "-NoSaveConfig", "-NoShaderWorker")
BAY = "/Game/Shadyport/Maps/PortoGaia"
HOST = ("-MULTIHOME=127.0.0.1", f"-port={bay.args.port}", *OPTIONS)


def start_pair():
    bay.start("collector", BAY+"?listen", *HOST)
    state("ready=1", "collector", 240)
    bay.start("owner", bay.endpoint, *OPTIONS)
    state("ready=1", "owner", 240)
    for client in ("collector", "owner"):
        bay.wait(client, "job=2 players=2 .*wanted=0")


def end_pair():
    for who in ("owner", "collector"):
        if who in bay.sessions:
            bay.retire(who)


def inspect():
    owner, collector = (read(bay.folder, name) for name in ("owner", "collector"))
    assert [i.kind for i in owner.equipment] == [86] and not owner.pack, owner
    assert [(i.kind, i.count) for i in owner.pouch] == [(15, 3)], owner
    assert not collector.pouch and [i.kind for i in collector.equipment] == [86], collector
    assert [(i.kind, i.count) for i in collector.pack] == [(19, 3)], collector
    assert collector.credits == owner.credits == 10000, (collector, owner)


def recovery():
    seed(bay.folder, "owner", plates=3, pills=3)
    start_pair()
    bay.journey("owner", "pouch=4 .*plates=3 kept=3")
    bay.mask("owner")
    bay.send("collector", "place fall")
    bay.wait("owner", "SHADYPORT_CITY payout=-3 saved=1 .*end=1")
    bay.wait("collector", "players=1 ", 120)
    bay.journey("collector", "boxes=1 plates=0 kept=0")
    bay.mask("collector")
    bay.send("collector", "recover 1")
    bay.journey("collector", "boxes=0 plates=3 kept=0")
    bay.send("collector", "recover 2")
    bay.journey("collector", "boxes=0 plates=3 kept=0")
    bay.send("collector", "place deck")
    bay.wait("collector", "SHADYPORT_CITY payout=0 saved=1 .*end=0")
    end_pair()
    inspect()
    start_pair()
    bay.journey("collector", "boxes=0 plates=3 kept=0")
    bay.journey("owner", "boxes=0 plates=0 kept=3")
    inspect()
    end_pair()
    print("PASS / one death box, no duplicate after both clients restart", flush=True)


def quit_and_kit():
    # Simulate the durable snapshot after a crash, never kill a user's game.
    seed(bay.folder, "solo", credits=7301, bag=1, vest=7, rifle=True, plates=4,
         pills=2, in_bay=True, house=True, stash=(Item(7, 14, 33),))
    bay.start("solo", BAY, *OPTIONS)
    bay.wait("solo", "SHADYPORT_PROFILE fresh=0 quit=1 credits=7301", 240)
    state("ready=1 .*credits=7301 pack=0 vest=0 used=0", "solo", 120)
    bay.journey("solo", "role=2 weapons=0 utilities=0 ammo=0 pouch=4 .*plates=0 kept=2")
    p = read(bay.folder, "solo")
    assert p.house and p.stash == (Item(7, 14, 33),), p
    bay.retire("solo")
    before = path(bay.folder, "solo").read_bytes()
    bay.start("solo", "/Game/Shadyport/Maps/TestZone?Admin?Parque", *OPTIONS)
    bay.wait("solo", "SHADYPORT_ALPHA kit .*armor=100", 240)
    bay.journey("solo", r"weapons=2 utilities=4 ammo=180 .*loaded=30 ")
    bay.send("solo", "press LeftMouseButton 1")
    bay.journey("solo", r"loaded=2\d ")
    bay.retire("solo")
    assert path(bay.folder, "solo").read_bytes() == before, "testzone changed the profile"
    print("PASS / abandoned visit, protected pouch and storage, testzone kit without mask", flush=True)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="journey-net-", dir=bay.OUTPUT) as tmp:
        bay.folder = Path(tmp)
        try:
            recovery()
            quit_and_kit()
        except Exception:
            for name in bay.sessions:
                markers = ("SHADYPORT_", "JOURNEY_STATE", "TRADE_STATE", "BAY_STATE", "Error:", "Fatal")
                recent = [s for s in bay.tail(name) if any(m in s for m in markers)]
                print(name, *recent[-12:], sep="\n", flush=True)
            raise
        finally:
            for name in list(bay.sessions):
                if bay.sessions[name].poll() is None:
                    bay.sessions[name].terminate()
                    bay.sessions[name].wait(30)
