"""Stage 4. python Tools/RunTest.py -n 3 -- python -B Tests/heist_tier_three.py --development --port 18469"""
import re
import socket
import tempfile
import time
from pathlib import Path

import open_bay as bay
import heist_network as h

h.bay = bay
HOST, SECOND, COP = h.A, h.B, h.COP
FLAGS = ("-HeistTest", "-TradeTest", "-multiprocess", "-NoSaveConfig", "-NoAssetRegistryCacheWrite")
# ID, name, entry tool, opening seconds for each thief's independent target.
SITES = ((31, "Hospital", 105, (6, 1)), (32, "Jewelry Store", 101, (1, 1)),
         (33, "Dock Warehouse", 101, (2, 4)), (34, "Marina Yacht", 100, (1, 2)))
ids = {}


def decode(line, who, site, index):
    state = dict(re.findall(r"(\w+)=(\S+)", line))
    h.check(state["ok"] == "1" and (int(state["pid"]), int(state["site"]), int(state["index"]))
            == (ids[who], site, index), who, line)
    return state


def probe(who, site, index, op="read"):
    local = op in ("local", "south")
    peer = who if local else HOST
    seq = next(h.sequence)
    # Atomic like heist_network.publish. Do not sleep 600 ms with W held.
    path = bay.folder / f"{peer}.cmd"
    tmp = path.with_suffix(".pending")
    tmp.write_text(f"tier3 {seq} {op} {-1 if local else ids[who]} {site} {index}", encoding="ascii")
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
            if f"TIER3 seq={seq} " in line:
                return decode(line, who, site, index)
        time.sleep(.02)
    raise TimeoutError(("missing HeistTierThree.inl response", peer, seq, op, site, index))


def wait_for(who, site, index, predicate, op="read", seconds=8):
    end = time.monotonic() + seconds
    while True:
        state = probe(who, site, index, op)
        if predicate(state):
            return state
        if time.monotonic() >= end:
            raise TimeoutError((who, site, index, op, state))
        time.sleep(.08)


def cross(who, site, side, exiting=False):
    # The fixture ends 110 cm BEFORE the threshold. Only W can cross it.
    start = probe(who, site, side, "inside" if exiting else "outside")
    direction = (1 if side == 1 else -1) * (1 if exiting else -1)
    x, y, z = (int(start[k]) for k in ("gx", "gy", "gz"))

    def offset(s):
        return direction * (int(s["y"]) - y)

    def aligned(s):
        return abs(int(s["x"]) - x) < 40 and 50 < int(s["z"]) - z < 140

    h.until(who, lambda s: aligned(s) and -145 < offset(s) < -70, "at threshold")
    before = wait_for(who, site, side, lambda s: s["door"] == "1")
    h.check(aligned(before) and offset(before) < -60, "already through", before)
    try:
        if direction == 1:
            h.command(who, "enter")
        else:
            probe(who, site, side, "south")
        h.until(who, lambda s: aligned(s) and offset(s) >= 65, "walked through", 6)
    finally:
        h.command(who, "stop")
    after = wait_for(who, site, side, lambda s: aligned(s) and offset(s) >= 60)
    if exiting:
        h.check(before["status"] == after["status"] == "2" and before["alarm"] == after["alarm"]
                and after["alarm"] in ("2", "3"), "exit outside active alarm", before, after)
    print("PASS", who, site, "exit" if exiting else "entry", side, offset(after), flush=True)
    return after


def enter(who, site, tool):
    if site == 31:
        reception = cross(who, site, 0)
        h.check(reception["wanted"] == reception["alarm"] == "0", "public reception", reception)
        probe(who, site, 2, "outside")
        wait_for(who, site, 2, lambda s: s["door"] == "0")
        try:
            h.command(who, "enter")
            time.sleep(.8)
        finally:
            h.command(who, "stop")
        denied = probe(who, site, 2)
        h.check(denied["door"] == denied["wanted"] == denied["alarm"] == "0"
                and int(denied["y"]) < int(denied["gy"]), "medical gate bypass", denied)
    state = probe(who, site, 0)
    if not h.totals(h.items(state))[tool]:
        state = probe(who, site, 0, "tool")
    h.check(h.totals(h.items(state))[tool] == 1, "entry tool", state)
    crossed = cross(who, site, 2 if site == 31 else 0)
    if site == 31:
        wait_for(who, site, 2, lambda s: s["wanted"] == "1" and not h.totals(h.items(s))[tool])
    h.check(crossed["cameras"] == "1", "missing camera", crossed)


def loot(who, site, index, seconds):
    before = probe(who, site, index, "place")
    h.check(before["near"] == "1" and before["open"] == before["state"] == "0", "target", before)
    wait_for(who, site, index, lambda s: s["near"] == "1", "local")
    bag, stock = h.totals(h.items(before)), h.items(before, "stock")
    h.check(stock, "empty target", before)
    try:
        h.command(who, "use", 1)
        view = h.until(who, lambda s: s["mode"] == "2" and h.items(s, "ext") == stock,
                       "actual loot grid", seconds + 15)
    finally:
        h.command(who, "use", 0)
    opened = probe(who, site, index)
    h.check(opened["open"] == opened["state"] == opened["wanted"] == "1"
            # Under six seconds without a tool it opens with one press.
            and float(opened["progress"]) >= (seconds if seconds >= 6 else 0) and h.items(opened, "stock") == stock
            and h.totals(h.items(view)) == h.totals(h.items(opened)) == bag, "opening or auto-loot", opened, view)
    row = next((r for r in stock if r[1] == h.CASH), stock[0])
    h.click(who, row, stock, bag)
    h.command(who, "close")
    closed = h.until(who, lambda s: s["mode"] == "0", "closed")
    after = probe(who, site, index)
    h.check(h.items(after, "stock") == stock and after["state"] == ("1" if stock else "2")
            and h.items(after) == h.items(closed) and h.totals(h.items(after)) == bag,
            "server/client transfer", who, row, after, closed)
    print("PASS click", site, index, who, row, flush=True)


def exercise(thieves, police):
    for site, name, tool, seconds in SITES:
        initial = probe(HOST, site, 0)
        h.check(initial["status"] == initial["alarm"] == "0", "dirty site", initial)
        for index, who in enumerate(thieves):
            enter(who, site, tool)
            probe(who, site, index, "place")  # leave threshold clear for the next player
        for index, who in enumerate(thieves):
            loot(who, site, index, seconds[index])
        active = wait_for(HOST, site, 0, lambda s: s["status"] == "2", seconds=35)
        h.check(active["alarm"] == ("3" if site == 32 else "2"), "wrong alarm", active)
        if police:
            h.check(float(active["close"]) == 0, "lockdown with police", active)
            wait_for(COP, site, 0, lambda s: s["report"] == "1" and s["status"] == "2", "local")
            bay.wait(COP, "SHADYPORT_CITY notice=Alarm / " + re.escape(name), 5)
        else:
            h.check(0 < float(active["close"]) - float(active["time"]) <= 60.01, "deadline", active)
            probe(HOST, site, 0, "lock")
        for who in thieves:
            for side in ((2, 0, 1) if site == 31 else (0, 1)):
                cross(who, site, side, exiting=True)
            if not police:
                # Last, so moving to an inside fixture cannot look like a re-entry.
                side = 2 if site == 31 else 0
                if not h.totals(h.items(probe(who, site, side)))[tool]:
                    probe(who, site, side, "tool")
                probe(who, site, side, "outside")
                time.sleep(.8)
                wait_for(who, site, side, lambda s: s["door"] == "0" and s["status"] == "2")
            if who != thieves[-1]:
                h.command(HOST, "away", ids[who])  # clear the route for the other capsule
        print("PASS", name, "thieves", len(thieves), "police", police, flush=True)


def scenario(count, police):
    thieves = (HOST, SECOND)[:count]
    ids.clear()
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as port:
        port.bind(("127.0.0.1", bay.args.port))
    for who in thieves + ((COP,) if police else ()):
        job = int(who == COP)
        if who == HOST:
            h.start_checked(who, "/Game/Shadyport/Maps/Marina?listen?Profile=0", f"-port={bay.args.port}",
                            "-MULTIHOME=127.0.0.1", *FLAGS, render=True)
        else:
            extra = ("-ShadyportPolice",) if job else ()
            h.start_checked(who, bay.endpoint + f"?Profile={job}", *extra, *FLAGS, render=not job)
        bay.wait(who, "job=1 " if job else "job=[02] ", 300)
        state = h.until(who, lambda s: s["ready"] == "1", "ready", 60)
        if not job and state["job"] == "2":
            bay.mask(who)
        state = h.until(who, lambda s: int(s["job"]) == job, "profile")
        ids[who] = int(state["pid"])
    h.check(len(set(ids.values())) == len(ids) <= 3, "players", ids)
    bay.wait(HOST, f"players={len(ids)} ", 60)
    exercise(thieves, police)


def run():
    root = bay.OUTPUT / "loot-bahia" / "L46"
    root.mkdir(parents=True, exist_ok=True)
    run_dir = Path(tempfile.mkdtemp(prefix="tier3-", dir=root))
    print(run_dir, flush=True)
    for count in (2, 1):
        for police in (True, False):
            bay.folder = run_dir / f"thieves-{count}-police-{int(police)}"
            bay.folder.mkdir()
            try:
                scenario(count, police)
            finally:
                for proc in bay.sessions.values():
                    if proc.poll() is None:
                        proc.terminate()
                for proc in bay.sessions.values():
                    proc.wait(30)
                bay.sessions.clear()
            for who in ids:
                log = (bay.folder / f"{who}.log").read_text(encoding="utf8", errors="replace")
                h.check("Fatal error:" not in log and "Ensure condition failed" not in log, bay.folder, who)
    print("PASS tier 3 / 16 site scenarios / 24 loot clicks / 54 alarm exits", flush=True)


if __name__ == "__main__":
    run()
