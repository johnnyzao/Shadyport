"""Tier 1 solo acceptance. Run via Tools/Testar.py -n 1 -- python -B Tests/heist_tier_one.py --development --port 18462."""
import math
import re
import tempfile
import time
from pathlib import Path

import baia_aberta as bay
import heist_network as h

h.bay = bay
HOST = h.A
ROUTE = ((0, "house"), (7, "store"), (9, "gas station"))
LIMIT = 15 * 60


def probe(op="read", site=-1, slot=0):
    seq = next(h.sequence)
    bay.send(HOST, f"tier1 {seq} {op} {site} {slot}")
    deadline = time.monotonic() + (90 if op == "grid" else 12)
    while time.monotonic() < deadline:
        h.check(bay.sessions[HOST].poll() is None, "host exited", op)
        for line in reversed(bay.tail(HOST)):
            if f"TIER1 seq={seq} " in line:
                state = dict(re.findall(r"(\w+)=(\S+)", line))
                h.check(state["ok"] == "1", op, line)
                return state
        time.sleep(.05)
    raise TimeoutError(("missing HeistTierOne.inl acknowledgement", seq, op))


def at_box(site):
    state = probe()
    h.check((int(state["site"]), int(state["slot"])) == (site, 0), "wrong furniture", site, state)
    return state


def rob(site, label, bag):
    distance = float(probe("door", site)["distance"])
    door = h.command(HOST)
    h.command(HOST, "enter")
    try:
        h.until(HOST, lambda s: 180 <= int(s["y"]) - int(door["y"]) <= 650
                and abs(int(s["x"]) - int(door["x"])) < 55
                and abs(int(s["z"]) - int(door["z"])) < 50, f"entered {label}", 6)
    finally:
        h.command(HOST, "stop")
    distance += float(probe("place", site)["distance"])
    before = at_box(site)
    stock = h.items(before, "stock")
    cash = [row for row in stock if row[1] == h.CASH]
    h.check(len(cash) == 1 and before["credits"] == "0", label, before)
    h.command(HOST, "use", 1)
    try:
        opened = h.until(HOST, lambda s: s["mode"] == "2" and h.items(s, "ext") == stock, label)
    finally:
        h.command(HOST, "use", 0)
    h.check(h.totals(h.items(opened)) == bag, "automatic transfer", opened)
    h.click(HOST, cash[0], stock, bag)
    h.command(HOST, "close")
    h.until(HOST, lambda s: s["mode"] == "0", "closed")
    after = at_box(site)
    h.check(h.items(after, "stock") == stock and int(after["loot"]) == bag[h.CASH]
            and after["credits"] == "0", "stock or loot mismatch", label, after)
    print("PASS", label, "cash", cash[0][2], "remaining", stock, flush=True)
    return distance


def check_time(start, finish, wall, distance):
    # Placement skips navigation. Report a separate straight-line estimate at 5 m/s.
    elapsed = finish - start
    travel = distance / 500
    print(f"Server {elapsed:.3f}s, wall {wall:.3f}s, estimated travel {travel:.1f}s", flush=True)
    h.check(0 < elapsed < LIMIT and 0 < wall < LIMIT and max(wall, elapsed) + travel < LIMIT,
            "15 minute budget exceeded or invalid clock", elapsed, wall, travel)


def run():
    h.start_checked(HOST, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=0", f"-port={bay.args.port}",
                    "-MULTIHOME=127.0.0.1", "-HeistTest", "-TradeTest", "-multiprocess",
                    "-NoSaveConfig", "-NoAssetRegistryCacheWrite", render=True)
    bay.wait(HOST, "job=0 players=1 ", 240)
    first = h.until(HOST, lambda s: s["ready"] == "1", "ready", 60)
    start = time.monotonic()
    initial = probe()
    bag = h.totals(h.items(first))
    h.check(all(initial[k] == "0" for k in ("credits", "loot", "owned", "bag", "equipped"))
            and not any(kind >= h.PICK or kind == h.CASH for kind in bag), "dirty start", first, initial)
    price = int(initial["price"])
    distance = sum(rob(site, label, bag) for site, label in ROUTE)
    sale = bag[h.CASH]
    h.check(0 < price <= sale, "cannot afford first backpack", price, sale)

    here = h.command(HOST)
    quay = h.command(HOST, "quay", int(first["pid"]))
    distance += math.hypot(*(int(quay[k]) - int(here[k]) for k in ("x", "y")))
    h.command(HOST, "walk")
    try:
        bay.wait(HOST, r"x=15[0-4]\d\d ", 12)
    finally:
        h.command(HOST, "stop")
    bay.wait(HOST, rf"SHADYPORT_CITY payout=0 saved=1 credits={sale} value={sale} pack=0\b", 45)
    sold = probe()
    h.check(int(sold["credits"]) == sale and sold["loot"] == "0" and sold["owned"] == "0"
            and not h.totals(h.items(h.command(HOST)))[h.CASH], "incorrect sale", sold)

    distance += float(probe("market")["distance"])
    bay.use(HOST)
    h.check(probe()["shop"] == "1", "market did not open")
    probe("buy")
    balance = sale - price
    bay.wait(HOST, rf"SHADYPORT_CITY payout=-2 saved=1 credits={balance} value={price} pack=1\b")
    final = probe()
    h.check(all(final[k] == "1" for k in ("owned", "bag", "equipped"))
            and int(final["credits"]) == balance, "incorrect purchase", final)
    check_time(float(first["time"]), float(final["time"]), time.monotonic() - start, distance)
    print("PASS tier 1 solo with fixture travel", sale, price, balance, flush=True)


if __name__ == "__main__":
    root = bay.OUTPUT / "loot-bahia" / "L26"
    root.mkdir(parents=True, exist_ok=True)
    bay.folder = Path(tempfile.mkdtemp(prefix="tier1-", dir=root))
    print(bay.folder, flush=True)
    try:
        run()
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
            proc.wait(30)
