"""Solo Bahia. python Tools/RunTest.py -n 1 -- python -B Tests/heist_tier_two.py --development --port 18467"""
import re
import tempfile
import time
from pathlib import Path

import open_bay as bay
import heist_network as h

h.bay = bay
HOST = h.A
PICK, BAR, DRILL = h.PICK, 101, 106
IDLE, PENDING, SILENT, LOUD, CLOSED = "01234"


def probe(site, slot, op="read"):
    seq = next(h.sequence)
    bay.send(HOST, f"tier2 {seq} {op} {site} {slot}")
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        h.check(bay.sessions[HOST].poll() is None, "host exited", op)
        for line in reversed(bay.tail(HOST)):
            if f"TIER2 seq={seq} " in line:
                state = dict(re.findall(r"(\w+)=(\S+)", line))
                h.check(state["ok"] == "1" and (int(state["site"]), int(state["slot"])) == (site, slot),
                        op, line)
                return state
        time.sleep(.05)
    raise TimeoutError(("missing HeistTierTwo.inl acknowledgement", seq, op, site, slot))


def prepare(site, slot, tool, bag):
    before = probe(site, slot, "place")
    h.check(before["near"] == "1" and before["mode"] == before["open"] == before["state"] == "0",
            "expected reachable unopened furniture", before)
    if tool and not bag[tool]:
        # Prove E reached the server and was refused before providing the tool.
        h.command(HOST, "use", 1)
        try:
            denied = probe(site, slot)
            h.check(denied["request"] != before["request"] and denied["mode"] == denied["open"] == "0"
                    and float(denied["progress"]) == 0 and denied["stock"] == before["stock"]
                    and denied["alarm"] == before["alarm"], "tool gate", before, denied)
        finally:
            h.command(HOST, "use", 0)
        probe(site, slot, "tool")
        bag[tool] += 1
    h.check(h.totals(h.items(h.command(HOST))) == bag, "unexpected pack before E", bag)
    return h.items(before, "stock")


def interact(site, slot, seconds, bag, kinds=(), tool=None):
    stock = prepare(site, slot, tool, bag)
    h.check(bool(stock) == bool(kinds), "unexpected stock", site, slot, stock)
    pressed = h.command(HOST, "use", 1)
    try:
        deadline = time.monotonic() + seconds * 2 + 10
        while True:
            opened = probe(site, slot)
            h.check(opened["near"] == "1", "lost target", opened)
            if opened["open"] == "1":
                break
            h.check(opened["mode"] == "0", "premature grid", opened)
            if time.monotonic() >= deadline:
                raise TimeoutError(("holding E", opened))
            time.sleep(.15)
    finally:
        h.command(HOST, "use", 0)
    if (site, slot) == (25, 0):
        h.check(abs(float(opened["due"]) - float(pressed["time"]) - 30) < .1,
                "expected 30 seconds from first use", pressed, opened)
    if (site, slot) in ((28, 2), (30, 0)):
        h.check(opened["alarm"] == IDLE, "sensor fired before taking loot", opened)
    if tool == PICK:
        bag.subtract({PICK: 1})
    # The loot appears a piece at a time, in six seconds at most.
    view = h.until(HOST, lambda s: h.items(s, "ext") == stock, "whole container", 8) if kinds else h.command(HOST)
    one_press = kinds and not tool and seconds < 6
    h.check(float(opened["progress"]) >= (0 if one_press else seconds) and h.items(opened, "stock") == stock
            and h.totals(h.items(view)) == bag, "duration, tool cost or automatic loot", opened, view, bag)
    if not kinds:
        h.check(opened["state"] == "2" and opened["mode"] == view["mode"] == "0"
                and not h.items(view, "ext"), "control opened loot", opened, view)
        return opened

    h.check(view["mode"] == "2" and opened["state"] == "1" and h.items(view, "ext") == stock,
            "grid differs from server", view, opened)
    chosen = [row for row in stock if row[1] in kinds]
    h.check(len(chosen) == 1, "unexpected roll", site, slot, stock)
    h.click(HOST, chosen[0], stock, bag)
    h.command(HOST, "close")
    h.until(HOST, lambda s: s["mode"] == "0", "closed")
    after = probe(site, slot)
    h.check(h.items(after, "stock") == stock and after["state"] == ("1" if stock else "2")
            and h.totals(h.items(h.command(HOST))) == bag, "incorrect transfer", after, bag)
    print("PASS site", site, "slot", slot, "taken", chosen[0], "remaining", stock, flush=True)
    return after


def exercise(bag):
    desk = interact(25, 0, 5, bag, (h.CASH,), PICK)
    remaining = float(desk["due"]) - float(desk["time"])
    h.check(desk["alarm"] == PENDING and 0 < remaining <= 25.1, "townhouse countdown", desk)
    panel = interact(25, 3, 3, bag)
    h.check(panel["alarm"] == CLOSED and float(panel["time"]) < float(desk["due"]), "panel", panel)
    safe = interact(25, 1, 25, bag, (h.CASH,), PICK)
    h.check(safe["alarm"] == CLOSED and safe["status"] == "1"
            and float(safe["time"]) > float(desk["due"]), "alarm reactivated", safe)
    print("PASS Townhouse panel and wall safe", flush=True)

    fabric = interact(28, 2, 4, bag, (64,), PICK)
    h.check(fabric["alarm"] == PENDING, "Fabric Shop sensor", fabric)
    interact(28, 0, 3, bag, (h.CASH,))
    glass = interact(29, 0, 1, bag, (116, 118), BAR)
    h.check(glass["alarm"] in (SILENT, LOUD) and glass["status"] == "2", "glass alarm", glass)
    for site in (29, 27, 26):
        h.check(float(probe(site, 0)["cameras"]) == 0, "cameras initially offline", site)
    server = interact(29, 2, 3, bag)
    until = float(server["cameras"])
    h.check(177 <= until - float(server["time"]) <= 180.01
            and float(probe(27, 0)["cameras"]) == until and float(probe(26, 0)["cameras"]) == 0,
            "camera duration or radius", server)
    interact(29, 1, 2, bag, (115,))
    print("PASS Electronics Store glass and camera server", flush=True)

    pawn = interact(30, 0, 3, bag, (h.CASH,))
    h.check(pawn["alarm"] == PENDING, "Pawn Shop sensor", pawn)
    interact(30, 1, 1, bag, (65, *range(110, 120), 125, 130), BAR)
    cabinet = interact(30, 2, 30, bag, (h.CASH,), DRILL)
    h.check(cabinet["status"] == "2" and cabinet["alarm"] in (SILENT, LOUD), "pawn alert", cabinet)
    print("PASS tier 2 solo with fixture placement and tools", flush=True)


def run():
    h.start_checked(HOST, "/Game/Shadyport/Maps/Marina?listen?Profile=0", f"-port={bay.args.port}",
                    "-MULTIHOME=127.0.0.1", "-HeistTest", "-TradeTest", "-multiprocess",
                    "-NoSaveConfig", "-NoAssetRegistryCacheWrite", render=True)
    bay.wait(HOST, "job=0 players=1 ", 240)
    first = h.until(HOST, lambda s: s["ready"] == "1", "ready", 60)
    bag = h.totals(h.items(first))
    h.check(first["credits"] == "0" and not any(k >= PICK or k == h.CASH for k in bag), "dirty start", first)
    exercise(bag)


if __name__ == "__main__":
    root = bay.OUTPUT / "loot-bahia" / "L37"
    root.mkdir(parents=True, exist_ok=True)
    bay.folder = Path(tempfile.mkdtemp(prefix="tier2-", dir=root))
    print(bay.folder, flush=True)
    try:
        run()
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
            proc.wait(30)
