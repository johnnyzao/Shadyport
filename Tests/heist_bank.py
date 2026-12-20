"""Stage 5. python Tools/Testar.py -n 3 -- python -B Tests/heist_bank.py --development --port 18475"""
import re
import socket
import tempfile
import time
from pathlib import Path

import baia_aberta as bay
import heist_network as h

h.bay = bay
HOST, A, B = h.COP, h.A, h.B
FLAGS = ("-HeistTest", "-TradeTest", "-multiprocess", "-NoSaveConfig", "-NoAssetRegistryCacheWrite",
         "-ini:Engine:[SystemSettings]:r.ScreenPercentage=40",
         "-ini:Engine:[SystemSettings]:r.ShadowQuality=0",
         "-ini:Engine:[SystemSettings]:r.DynamicGlobalIlluminationMethod=0",
         "-ini:Engine:[SystemSettings]:r.ReflectionMethod=0",
         "-ini:Engine:[SystemSettings]:r.VolumetricFog=0")
GOLD, CART = 130, 15
ids = {}


def decode(line, who, index, seq):
    s = dict(re.findall(r"(\w+)=(\S+)", line))
    h.check(s["ok"] == "1" and (int(s["seq"]), int(s["pid"]), int(s["index"])) ==
            (seq, ids[who], index), who, line)
    return s


def probe(who, index, op="read"):
    local = op in ("local", "south", "press", "release")
    peer = who if local else HOST
    seq = next(h.sequence)
    path = bay.folder / f"{peer}.cmd"
    tmp = path.with_suffix(".pending")
    tmp.write_text(f"bank {seq} {op} {-1 if local else ids[who]} {index}", encoding="ascii")
    end = time.monotonic() + 8
    while True:
        try:
            tmp.replace(path)
            break
        except PermissionError:
            if time.monotonic() >= end:
                raise
            time.sleep(.01)
    while time.monotonic() < end:
        h.check(bay.sessions[peer].poll() is None, peer, "exited", op)
        for line in reversed(bay.tail(peer)):
            if f"BANK seq={seq} " in line:
                return decode(line, who, index, seq)
        time.sleep(.02)
    raise TimeoutError(("missing HeistBank.inl response", peer, seq, op, index))


def wait_for(who, index, predicate, op="read", seconds=10):
    end = time.monotonic() + seconds
    while True:
        s = probe(who, index, op)
        if predicate(s):
            return s
        if time.monotonic() >= end:
            raise TimeoutError((who, index, op, s))
        time.sleep(.1)


def join(who):
    h.start_checked(who, bay.endpoint + "?Profile=0", *FLAGS, render=True)
    bay.wait(who, "job=[02] ", 300)
    s = h.until(who, lambda v: v["ready"] == "1", "ready", 60)
    if s["job"] == "2":
        bay.mask(who)
    s = h.until(who, lambda v: v["job"] == "0", "thief")
    ids[who] = int(s["pid"])
    h.check(len(set(ids.values())) == len(ids) and not h.totals(h.items(s))[GOLD], ids, s)
    bay.wait(HOST, f"players={len(ids)} ", 60)
    return int(s["credits"])


def cross(who, side, exiting=False):
    start = probe(who, side, "inside" if exiting else "outside")
    direction = (-1 if side == 1 else 1) * (-1 if exiting else 1)
    x, y, z = (int(start[k]) for k in ("gx", "gy", "gz"))

    def offset(s):
        return direction * (int(s["y"]) - y)

    def aligned(s):
        return abs(int(s["x"]) - x) < 40 and 50 < int(s["z"]) - z < 140

    h.until(who, lambda s: aligned(s) and -145 < offset(s) < -70, "at threshold")
    before = wait_for(who, side, lambda s: s["door"] == "1")
    h.check(aligned(before) and offset(before) < -60, "already through", before)
    try:
        if direction == 1:
            h.command(who, "enter")
        else:
            probe(who, side, "south")
        h.until(who, lambda s: aligned(s) and offset(s) >= 60, "walked through", 18)
    finally:
        h.command(who, "stop")
    return wait_for(who, side, lambda s: aligned(s) and offset(s) >= 55)


def place(who, index, drop=False):
    field = "person" if drop else "near"
    probe(who, index, "drop" if drop else "place")
    state = wait_for(who, index, lambda s: s[field] == "1")
    wait_for(who, index, lambda s: s[field] == "1", "local")
    return state


def tap(index):
    place(A, index)
    h.command(A, "use", 1)
    h.command(A, "use", 0)
    h.until(A, lambda s: s["mode"] == "0", "released E")
    return probe(A, index)


def loot(who, index, drop=False):
    key = "drop" if drop else "stock"
    before = place(who, index, drop)
    stock = h.items(before, key)
    bag = h.totals(h.items(before))
    h.check(stock and not bag[GOLD], "invalid initial inventory", before)
    if index == 1:
        h.check(bag[h.PICK] == 1, "lockpick missing", before)
        bag.subtract({h.PICK: 1})
    try:
        h.command(who, "use", 1)
        opened = h.until(who, lambda s: s["mode"] == "2" and h.items(s, "ext") == stock,
                         "loot grid", 25)
    finally:
        h.command(who, "use", 0)
    h.check(h.totals(h.items(opened)) == bag, "automatic transfer or tool cost", opened, before)
    if index == CART:
        row = next(r for r in stock if r[1] == GOLD)
        h.click(who, row, stock, bag)
    h.command(who, "close")
    closed = h.until(who, lambda s: s["mode"] == "0", "closed")
    after = probe(who, index)
    h.check(h.items(after, key) == stock and h.items(after) == h.items(closed)
            and h.totals(h.items(after)) == bag, "transfer mismatch", after, closed)
    if index == CART:
        h.check(after["gold"] == "1" and int(after["speed"]) == 560, "gold sprint", after)
        wait_for(who, CART, lambda s: s["gold"] == "1" and s["speed"] == "560", "local")
        return row, after


def drill():
    initial = probe(A, CART)
    stock = h.items(initial, "stock")
    h.check(initial["alarm"] == initial["gate"] == initial["ready"] == "0"
            and int(initial["deposits"]) == 4095 and len(stock) == 3
            and all(r[1:3] == (GOLD, 1) for r in stock), "bank setup", initial)
    kit = h.totals(h.items(probe(A, 1, "kit")))
    h.check(all(kit[k] == 1 for k in (100, 106, 108)), kit)
    entered = cross(A, 1)
    h.check(entered["alarm"] == "1" and 84 < float(entered["due"]) - float(entered["time"]) <= 90.01
            and not h.totals(h.items(entered))[108], "rear card or alarm", entered)
    loot(A, 1)
    code = tuple(map(int, tap(13)["code"].split(",")))
    h.check(len(code) == 3 and all(17 <= k <= 19 for k in code), code)
    for i, symbol in enumerate(code):
        pressed = tap(symbol)
        if i < 2:
            h.check(pressed["gate"] == "0", "early gate", pressed)
    wait_for(A, 13, lambda s: s["gate"] == "1")
    cross(A, 2)
    tap(14)
    running = wait_for(A, 14, lambda s: 0 < float(s["progress"]) < 30 and s["uses"] == "1")
    jam = wait_for(A, 14, lambda s: s["jam"] == "1", seconds=55)
    h.check(29.9 <= float(jam["progress"]) <= 30.5 and jam["ready"] == "0"
            and float(jam["time"]) - float(running["time"]) + float(running["progress"]) >= 29.9,
            "jam", running, jam)
    print("PASS cipher and autonomous drill", jam, flush=True)

    # Keep it jammed for the entire connection, even with a slow client startup.
    credits = join(B)
    cross(B, 0)
    wait_for(B, 14, lambda s: s["jam"] == s["gate"] == "1" and s["ready"] == "0", "local")
    paused = probe(B, CART)
    h.check(paused["jam"] == "1" and paused["progress"] == jam["progress"] and paused["due"] == entered["due"]
            and h.items(paused, "stock") == stock, "late join reset", paused)
    place(A, CART)
    try:
        h.command(A, "use", 1)
        time.sleep(3)
        blocked = h.command(A)
        h.check(blocked["mode"] == "0" and not h.items(blocked, "ext")
                and h.items(probe(A, CART), "stock") == stock, "premature gold access", blocked)
    finally:
        h.command(A, "use", 0)
    resumed = tap(14)
    wait_for(A, 14, lambda s: s["jam"] == "0" and float(s["progress"]) > 30)
    done = wait_for(A, 14, lambda s: s["ready"] == "1", seconds=100)
    h.check(done["uses"] == "1" and done["jam"] == "0" and float(done["progress"]) >= 89.99
            and float(done["time"]) - float(resumed["time"]) >= 57, "drill duration or cost", resumed, done)
    wait_for(B, CART, lambda s: s["ready"] == "1" and s["jam"] == "0", "local")
    print("PASS late join, locked gold and manual restart", done, flush=True)
    return credits, stock


def recover(credits, stock):
    cross(A, 3)
    row, carrier = loot(A, CART)
    stock.remove(row)
    h.check(h.items(carrier, "stock") == stock and int(carrier["value"]) == 6000
            and row[:3] in [r[:3] for r in h.items(carrier)], carrier)
    try:
        probe(A, CART, "press")
        time.sleep(.6)
    finally:
        probe(A, CART, "release")
    armed = probe(A, CART)
    h.check(armed["ammo"] == carrier["ammo"], "shot while carrying gold", armed)
    print("Gold fire input, ammunition before and after", carrier["ammo"], armed["ammo"], flush=True)
    fallen = probe(A, CART, "fall")
    h.check(fallen["gold"] == "0" and not h.totals(h.items(fallen))[GOLD], "gold retained", fallen)
    dropped = wait_for(B, CART, lambda s: bool(h.items(s, "drop")))
    h.check([r[:3] for r in h.items(dropped, "drop") if r[1] == GOLD] == [row[:3]]
            and h.items(dropped, "stock") == stock, "death drop", dropped, row)
    cross(B, 2)
    cross(B, 3)
    recovered, survivor = loot(B, CART, drop=True)
    h.check(recovered[:3] == row[:3] and row[:3] in [r[:3] for r in h.items(survivor)]
            and h.items(survivor, "stock") == stock
            and not h.totals(h.items(survivor, "drop"))[GOLD] and int(survivor["value"]) == 6000,
            "lost or duplicated gold", survivor)
    for side in (3, 2, 0):
        outside = cross(B, side, exiting=True)
        h.check(outside["gold"] == "1" and outside["speed"] == "560", "lost gold on exit", outside)
    print("PASS death, recovery and escape", row, flush=True)
    h.command(HOST, "quay", ids[B])
    h.until(B, lambda s: abs(int(s["x"]) - 14600) < 25 and h.totals(h.items(s))[GOLD] == 1, "quay")
    try:
        h.command(B, "walk")
        bay.wait(B, r"x=15[0-4]\d\d ", 12)
    finally:
        h.command(B, "stop")
    total = credits + 6000
    bay.wait(B, rf"SHADYPORT_CITY payout=0 saved=1 credits={total} value=6000\b", 45)
    bay.returned(B)
    saved = bay.folder / f"{B}.cmd.base"
    balance = (int(saved.read_text(encoding="utf-8-sig").split(",")[0]) if saved.exists()
               else bay.profile.read(bay.folder, B).credits)
    h.check(balance == total, "persisted balance", balance, total)


def run():
    root = bay.OUTPUT / "loot-bahia" / "L56"
    root.mkdir(parents=True, exist_ok=True)
    bay.folder = Path(tempfile.mkdtemp(prefix="bank-", dir=root))
    print("Logs", bay.folder, flush=True)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as port:
        port.bind(("127.0.0.1", bay.args.port))
    try:
        h.start_checked(HOST, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=1", f"-port={bay.args.port}",
                        "-MULTIHOME=127.0.0.1", "-ShadyportPolice", *FLAGS)
        bay.wait(HOST, "job=1 ", 300)
        ids[HOST] = int(h.command(HOST)["pid"])
        join(A)
        recover(*drill())
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
        for proc in bay.sessions.values():
            proc.wait(30)
        bay.sessions.clear()
    for who in ids:
        log = (bay.folder / f"{who}.log").read_text(encoding="utf8", errors="replace")
        h.check("Fatal error:" not in log and "Ensure condition failed" not in log, who)
        h.check(log.count("SHADYPORT_CITY notice=Alarm / Bay Bank") == int(who == HOST),
                "alarm recipients", who)
    print("PASS Bay Bank / late join, jam, death, gold recovery and sale", flush=True)


if __name__ == "__main__":
    run()
