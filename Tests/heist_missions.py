"""Bahia stage 3. python Tools/Testar.py -n 3 -- python -B Tests/heist_missions.py --development --port 18463"""
from pathlib import Path
import re
import socket
import tempfile
import time

import baia_aberta as bay
import heist_network as h

h.bay = bay
HOST, CIV, COP, THIEF = h.COP, "civil", h.COP, h.A
FLAGS = ("-HeistTest", "-TradeTest", "-multiprocess", "-NoSaveConfig", "-NoAssetRegistryCacheWrite")
OFFERS = {
    THIEF: ("First Night", "Shopping List", "Quiet Hands"),
    COP: ("Patrol", "Alarm Response", "Patrol"),
    CIV: ("Pharmacy Run",) * 3,
}
ids = {}


def decode(line, pid):
    s = dict(re.findall(r"(\w+)=(\S+)", line))
    h.check(s["ok"] == "1" and int(s["pid"]) == pid, pid, line)
    for key in ("active", "progress", "n0", "n1", "n2", "d0", "d1", "d2"):
        s[key] = "" if s[key] == "-" else bytes.fromhex(s[key]).decode()
    # Moving towards a waypoint changes the local bearing even without objective progress.
    s["progress"] = re.sub(r"\s+·\s+\d+ m [NS], \d+ m [EW]$", "", s["progress"])
    return s


def probe(who, action="read", value=0, *, server=False):
    peer = HOST if server else who
    seq = next(h.sequence)
    bay.send(peer, f"missions {seq} {action} {ids[who] if server else -1} {value}")
    end = time.monotonic() + 8
    while time.monotonic() < end:
        h.check(bay.sessions[peer].poll() is None, peer, "exited", action)
        for line in reversed(bay.tail(peer)):
            if f"MISSIONS seq={seq} " not in line:
                continue
            return decode(line, ids[who])
        time.sleep(.05)
    raise TimeoutError((peer, seq, action, "missing HeistMissionsTest.inl acknowledgement"))


def expect(who, name, credits, *, prefix="", seconds=15):
    end = time.monotonic() + seconds
    while True:
        states = [probe(who, server=server) for server in (True, False)]
        if (not name or states[0]["progress"] == states[1]["progress"]) and all(
               s["active"] == name and int(s["credits"]) == credits and
               (not name or s["progress"]) and s["progress"].startswith(prefix) for s in states):
            print(who, name or "inactive", credits, [s["progress"] for s in states], flush=True)
            return states[1]["progress"]
        if time.monotonic() >= end:
            raise TimeoutError((who, name, credits, states))


def join(who, job, count):
    extra = ("-ShadyportPolice",) if who == COP else ()
    h.start_checked(who, bay.endpoint + f"?Profile={job}", *extra, *FLAGS, render=who == THIEF)
    bay.wait(who, "job=[02] " if who == THIEF else f"job={job} ", 300)
    ready = h.until(who, lambda s: s["ready"] == "1", "ready", 60)
    if who == THIEF and ready["job"] == "2":
        bay.mask(who)
    state = h.until(who, lambda s: int(s["job"]) == job, "profile")
    ids[who] = int(state["pid"])
    bay.wait(HOST, f"players={count} ", 60)
    h.check(len(set(ids.values())) == len(ids), ids)
    board = probe(who)
    h.check(tuple(board[f"n{i}"] for i in range(3)) == OFFERS[who] and
            all(board[f"d{i}"].strip() for i in range(3)) and not board["active"], who, board)
    return state


def choose(who, slot, credits):
    probe(who, "choose", slot)
    return expect(who, OFFERS[who][slot], credits)


def partial(who, action, site, prefix):
    probe(who, action, site, server=True)
    return expect(who, OFFERS[who][2], 0, prefix=prefix)


def unchanged(saved):
    for who, text in saved.items():
        current = expect(who, OFFERS[who][2], 0)
        h.check(text == current, who, "progress reset", text, current)


def first_night():
    choose(THIEF, 0, 0)
    # Only skip travel. Use the actual drawer, pointer hit-test, sale and return to base.
    stock = h.items(h.command(HOST, "drawer", ids[THIEF]), "box0")
    cash = next(row for row in stock if row[1] == h.CASH)
    before = h.until(THIEF, lambda s: s["near"] == "0", "H1 drawer")
    bag = h.totals(h.items(before))
    h.command(THIEF, "use", 1)
    try:
        h.until(THIEF, lambda s: s["mode"] == "2" and h.items(s, "ext") == stock, "H1 open", 45)
    finally:
        h.command(THIEF, "use", 0)
    h.click(THIEF, cash, stock, bag)
    h.command(THIEF, "close")
    expect(THIEF, "First Night", 0, prefix="Sell the stolen goods")
    probe(THIEF, "exchange", server=True)
    total = cash[2] + 500
    bay.wait(THIEF, rf"SHADYPORT_CITY payout=0 saved=1 credits={total} value={cash[2]}\b", 45)
    bay.returned(THIEF)
    bay.wait(HOST, "players=2 ", 60)
    saved = bay.folder / f"{THIEF}.cmd.base"
    fields = list(map(int, saved.read_text(encoding="utf-8-sig").split(",")))
    h.check(len(fields) == 11 and fields[0] == total and fields[10] == 3,
            "sale + First Night credits and pending picks", fields, total)
    return total


def fail(who, slot, balance):
    choose(who, slot, balance)
    probe(who, "fall", server=True)
    expect(who, "", balance, prefix="Mission failed")
    end = time.monotonic() + 60
    while probe(who)["out"] != "0":
        h.check(time.monotonic() < end, who, "did not respawn")
    if who == THIEF and h.command(who)["job"] == "2":
        bay.mask(who)


def cancel_all(balances):
    times = {}
    for who, balance in balances.items():
        choose(who, 1, balance)
        times[who] = float(probe(who, "cancel")["time"])
        expect(who, "", balance, prefix="Mission cancelled")
        probe(who, "choose", 0)
        expect(who, "", balance)
    # Use the actual server clock. A rejected RPC alone cannot prove the lock expires.
    for threshold in (114, 122):
        for who, balance in balances.items():
            end = time.monotonic() + 180
            while float(probe(who, server=True)["time"]) < times[who] + threshold:
                h.check(time.monotonic() < end, who, "server clock stalled")
                time.sleep(1)
            if threshold < 120:
                current = probe(who, "choose", 0)
                h.check(float(current["time"]) < times[who]+120, who, "missed cooldown window")
                expect(who, "", balance)
            else:
                choose(who, 0, balance)


def run():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as port:
        port.bind(("127.0.0.1", bay.args.port))
    h.start_checked(HOST, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=1", f"-port={bay.args.port}",
                    "-MULTIHOME=127.0.0.1", "-ShadyportPolice", *FLAGS)
    bay.wait(HOST, "job=1 players=1 ", 240)
    ids[COP] = int(h.until(COP, lambda s: s["ready"] == "1", "host ready", 60)["pid"])
    board = probe(COP)
    h.check(tuple(board[f"n{i}"] for i in range(3)) == OFFERS[COP], board)
    join(CIV, 2, 2)
    # Route.Plan uses physical houses, including vacant ones. Slot 2 covers H3-H6.
    route = (2, 3, 4, 5)
    choose(COP, 2, 0)
    patrol = partial(COP, "site", route[0], "1/4 visited")
    choose(CIV, 2, 0)
    partial(CIV, "dispatch", 0, "0/2 delivered")
    delivered = partial(CIV, "deliver", 4, "1/2 delivered")
    saved = {COP: patrol, CIV: delivered}
    join(THIEF, 0, 3)
    unchanged(saved)
    total = first_night()
    unchanged(saved)

    for done, site in enumerate(route[1:3], 2):
        partial(COP, "site", site, f"{done}/4 visited")
    for who, action, site, reward in ((COP, "site", route[-1], 600), (CIV, "deliver", 5, 1050)):
        probe(who, action, site, server=True)
        expect(who, "", reward, prefix="Mission complete")
        probe(who, action, site, server=True)
        expect(who, "", reward)

    bay.retire(THIEF)
    join(THIEF, 0, 3)
    h.until(THIEF, lambda s: int(s["credits"]) == total and h.totals(h.items(s))[h.PICK] == 3,
            "persisted First Night payout and picks", 30)
    fail(THIEF, 2, total)
    fail(COP, 1, 600)
    fail(CIV, 0, 1050)
    cancel_all({THIEF: total, COP: 600, CIV: 1050})
    for path in bay.folder.glob("*.log"):
        log = path.read_text(encoding="utf8", errors="replace")
        h.check("Fatal error:" not in log and "Ensure condition failed" not in log, path)
    print("PASS Bahia missions / police host and two remote profiles, join, sale, leave, failure, cancellation, cooldown")


if __name__ == "__main__":
    root = bay.OUTPUT / "loot-bahia" / "L36"
    root.mkdir(parents=True, exist_ok=True)
    bay.folder = Path(tempfile.mkdtemp(prefix="missions-", dir=root))
    print(bay.folder, flush=True)
    try:
        run()
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
        for proc in bay.sessions.values():
            proc.wait(30)
