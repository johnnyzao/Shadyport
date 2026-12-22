"""Gaia H1. Run via python Tools/RunTest.py -n 3 -- python -B Tests/heist_network.py --development --port 18461."""
from collections import Counter
from itertools import count
from pathlib import Path
import re
import os
import socket
import tempfile
import time

COP, A, B = "police", "thief", "rival"
HOST = COP
CASH, PICK = 67, 100
sequence = count(1)


def check(condition, *details):
    if not condition:
        raise AssertionError(details)


def items(state, key="pack"):
    """Keep individual IDs and cells, even when two stacks have the same kind."""
    raw = state[key]
    rows = [] if raw == "-" else [tuple(map(int, row.split(":"))) for row in raw.rstrip(",").split(",")]
    check(len({row[0] for row in rows}) == len(rows), "duplicate ID", rows)
    check(all(uid > 0 and qty > 0 for uid, kind, qty, cell in rows), "invalid stack", rows)
    return sorted(rows)


def totals(rows):
    result = Counter()
    for uid, kind, qty, cell in rows:
        result[kind] += qty
    return result


def roll(state):
    drawers, wardrobe, safe = boxes = [items(state, f"box{i}") for i in range(3)]
    d, w, s = map(totals, boxes)
    check(len(drawers) == 2 and d[PICK] == 1 and 75 <= d[CASH] <= 225, drawers)
    check(len(wardrobe) in (2, 3) and 30 <= w[CASH] <= 90 and w[64]+w[15] == 1
          and (len(wardrobe) == 2 or 6 <= w[80] <= 12), wardrobe)
    check(len(safe) == 1+s[64]+s[65] and s[64] <= 1 and s[65] <= 1 and 200 <= s[CASH] <= 500, safe)
    ids = {row[0] for box in boxes for row in box}
    check(len(ids) == sum(map(len, boxes)), "shared stock ID", boxes)
    return boxes, ids


def publish(who, action="read", value=0, deadline=None):
    seq = next(sequence)
    path = bay.folder / f"{who}.cmd"
    tmp = path.with_suffix(".pending")
    suffix = f" {deadline}" if deadline else ""
    tmp.write_text(f"heist {seq} {action} {value}{suffix}", encoding="ascii")
    end = time.monotonic()+2
    while True:
        try:
            tmp.replace(path)
            return seq
        except PermissionError:
            if time.monotonic() >= end:
                raise
            time.sleep(.01)


def receive(who, seq):
    end = time.monotonic()+8
    while time.monotonic() < end:
        check(bay.sessions[who].poll() is None, who, "process exited", seq)
        for line in reversed(bay.tail(who)):
            if f"HEIST seq={seq} " in line:
                state = dict(re.findall(r"(\w+)=(\S+)", line))
                check(state["ok"] == "1", who, line)
                return state
        time.sleep(.02)
    raise TimeoutError((who, seq, "missing HeistNetwork.inl acknowledgement"))


def command(who, action="read", value=0):
    return receive(who, publish(who, action, value))


def until(who, predicate, label, seconds=15):
    end = time.monotonic()+seconds
    while True:
        state = command(who)
        if predicate(state):
            print(who, label, state, flush=True)
            return state
        if time.monotonic() >= end:
            raise TimeoutError((who, label, state))


LANDING = .4  # an item cannot be clicked while it flies to its cell


def click(who, row, stock, bag):
    time.sleep(LANDING)
    command(who, "down", row[0])
    command(who, "up", row[0])
    stock.remove(row)
    bag[row[1]] += row[2]
    until(who, lambda s: items(s, "ext") == stock and totals(items(s)) == bag, "single click")


def race(row):
    # Both controllers must press the same visible item before either releases it.
    time.sleep(LANDING)
    for who in (A, B):
        command(who, "down", row[0])
    deadline = 621355968000000000 + time.time_ns()//100 + 5_000_000  # UTC, Unreal ticks
    pending = {who: publish(who, "up", row[0], deadline) for who in (A, B)}
    times = []
    for who, seq in pending.items():
        receive(who, seq)
        line = next(line for line in bay.tail(who) if f"HEIST_RELEASE seq={seq} " in line)
        times.append(int(line.split("ticks=")[1].split()[0]))
    check(abs(times[0]-times[1]) <= 500_000, "releases over 50 ms apart", times)
    print("Release gap (ms)", abs(times[0]-times[1])/10000, flush=True)


def winner(initial, actual, row):
    gain = Counter({row[1]: row[2]})
    winners = [who for who in (A, B) if actual[who] == initial[who]+gain]
    check(len(winners) == 1 and all(actual[w] == initial[w] for w in (A, B) if w not in winners),
          "lost, split or duplicated item", initial, actual, row)
    return winners[0]


def start_checked(*args, **kwargs):
    import ctypes
    import json
    def available():
        if not bay.args.development or bay.args.executable:
            return True
        folder = bay.ROOT / "Binaries" / "Win64"
        try:
            dll = json.loads((folder / "UnrealEditor.modules").read_text(encoding="utf-8-sig"))["Modules"]["Shadyport"]
            return (folder / dll).is_file()
        except (OSError, ValueError, KeyError):
            return False

    status = (ctypes.c_ulonglong * 8)()
    status[0] = ctypes.sizeof(status)
    deadline = time.monotonic() + 180
    while True:
        if not ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(status)):
            raise ctypes.WinError()
        if status[2] >= 5 * 1024**3 and available():
            return bay.start(*args, **kwargs)
        if time.monotonic() >= deadline:
            if not available():
                raise RuntimeError("Missing Shadyport Development module")
            raise RuntimeError("Less than 5 GiB available before starting " + args[0])
        time.sleep(3)


def exercise():
    lag = int(os.environ.get("SHADYPORT_HEIST_LAG_MS", "0"))
    check(lag in (0, 60, 120), "unsupported simulated delay", lag)
    flags = ("-HeistTest", "-TradeTest", "-multiprocess", "-NoSaveConfig", "-NoAssetRegistryCacheWrite")
    if lag:
        flags += (f"-PktLag={lag}",)
    start_checked(HOST, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=1", f"-port={bay.args.port}",
              "-MULTIHOME=127.0.0.1", "-ShadyportPolice", *flags)
    bay.wait(COP, "job=1 ", 240)
    ids, bags = {}, {}
    for who in (A, B):
        start_checked(who, bay.endpoint+"?Profile=0", *flags, render=True)
        bay.wait(who, "job=[02] ", 300)
        state = until(who, lambda s: s["ready"] == "1", "inventory ready", 60)
        if state["job"] == "2":
            bay.mask(who)
        state = until(who, lambda s: s["job"] == "0", "can rob")
        ids[who] = int(state["pid"])
        bags[who] = totals(items(state))
        check(not bags[who][PICK] and not bags[who][CASH], "unexpected starting loot", state)
    check(ids[A] != ids[B], ids)
    credits = int(command(A)["credits"])
    bay.wait(HOST, "players=3 ", 60)
    start = command(HOST, "sensor")
    (drawers, wardrobe, safe), old_ids = roll(start)
    check(start["locks"] == "000" and start["alarm"] == "0" and command(COP)["report"] == "0", start)

    def place(who, point, index):
        command(HOST, point, ids[who])
        until(who, lambda s: int(s["near"]) == index and 480 <= int(s["z"]) <= 515, point)

    def open_box(who, stock, consume=False):
        before = command(who, "use", 1)
        if consume:
            bags[who].subtract({PICK: 1})
        try:
            state = until(who, lambda s: s["mode"] == "2" and s["furniture"] == "1" and items(s, "ext") == stock
                          and totals(items(s)) == bags[who], "open without auto-loot", 45)
        finally:
            command(who, "use", 0)
        if consume:
            check(float(state["time"])-float(before["time"]) >= 4.5, "safe opened early", state)

    def close(who):
        command(who, "close")
        until(who, lambda s: s["mode"] == "0", "closed")

    command(HOST, "door", ids[A])
    until(A, lambda s: abs(int(s["y"])-77045)<20 and abs(int(s["x"])+500)<20, "outside H1")
    command(A, "enter")
    until(A, lambda s: 77220 <= int(s["y"]) <= 77780 and 480 <= int(s["z"]) <= 515, "through door", 6)
    command(A, "stop")
    place(A, "left", 1)
    open_box(A, wardrobe)
    pending = command(HOST)
    check(pending["alarm"] == "1" and pending["locks"] == "010", pending)
    for row in list(wardrobe):
        if row[1] != CASH:
            click(A, row, wardrobe, bags[A])
    check(len(wardrobe) == 1 and items(command(HOST), "box1") == wardrobe, wardrobe)
    place(B, "right", 1)
    open_box(B, wardrobe)
    race(wardrobe[0])
    seen = {who: until(who, lambda s: s["mode"] == "2" and s["furniture"] == "2"
                       and not items(s, "ext"), "empty wardrobe")
            for who in (A, B)}
    actual = {who: totals(items(seen[who])) for who in (A, B)}
    print("Race winner", winner(bags, actual, wardrobe[0]), flush=True)
    bags = actual
    authority = command(HOST)
    check(not items(authority, "box1"), authority)
    for who in (A, B):
        check(items(authority, f"bag{ids[who]}") == items(seen[who]), "server disagreement", who)
        close(who)
    police = until(COP, lambda s: s["report"] == "1", "Gaia dispatch", 30)
    check(0 <= float(police["dispatched"])-float(pending["alarm_at"]) <= 2, "wrong dispatch time", police, pending)
    notice = "SHADYPORT_CITY notice=Silent alarm / Small House"
    bay.wait(COP, notice, 5)
    check(command(HOST)["alarm"] == "2", "silent alarm missing")
    for who in (A, B):
        check(command(who)["report"] == "0", "thief notified", who)

    place(A, "safe", 2)
    command(A, "use", 1)
    bay.wait(A, "SHADYPORT_CITY notice=Lockpick required", 8)
    command(A, "use", 0)
    check(command(A)["mode"] == "0" and items(command(HOST), "box2") == safe, "safe bypass")
    place(A, "drawer", 0)
    open_box(A, drawers)
    click(A, next(r for r in drawers if r[1] == PICK), drawers, bags[A])
    close(A)
    place(A, "safe", 2)
    open_box(A, safe, consume=True)
    for row in list(safe):
        click(A, row, safe, bags[A])
    close(A)
    taken = command(HOST)
    check(taken["locks"] == "111" and 570 < float(taken["due"]) <= 600
          and items(taken, "box0") == drawers and not items(taken, "box2"), taken)
    sale = bags[A][CASH]+450*bags[A][64]+950*bags[A][65]
    command(HOST, "quay", ids[A])
    until(A, lambda s: abs(int(s["x"])-14600)<25 and totals(items(s)) == bags[A], "quay approach")
    command(A, "walk")
    bay.wait(A, r"x=15[0-4]\d\d ", 12)
    command(A, "stop")
    bay.wait(A, rf"SHADYPORT_CITY payout=0 saved=1 credits={credits+sale} value={sale}\b", 45)
    bay.returned(A)
    saved = bay.folder / f"{A}.cmd.base"
    balance = (int(saved.read_text(encoding="utf-8-sig").split(",")[0]) if saved.exists()
               else bay.profile.read(bay.folder, A).credits)
    check(balance == credits+sale, "persisted balance", balance, sale)
    bay.wait(HOST, "players=2 ", 60)
    check(command(B)["near"] == "1", "rival left house")
    expired = command(HOST, "expire")
    blocked = until(HOST, lambda s: float(s["time"])-float(expired["time"]) >= 2.2, "occupied house")
    check(blocked["locks"] == "111" and not items(blocked, "box1") and items(blocked, "box0") == drawers, blocked)
    command(HOST, "away", ids[B])
    fresh = until(HOST, lambda s: s["locks"] == "000" and s["alarm"] == "0", "refilled")
    boxes, new_ids = roll(fresh)
    check(old_ids.isdisjoint(new_ids), "reused IDs", fresh)
    place(B, "right", 1)
    until(B, lambda s: s["furniture"] == "0", "wardrobe reset")
    open_box(B, boxes[1])
    close(B)
    for who in bay.sessions:
        log = (bay.folder / f"{who}.log").read_text(encoding="utf8", errors="replace")
        check("Fatal error:" not in log and "Ensure condition failed" not in log, who)
        if lag:
            check(f"PktLag set to {lag}" in log, "Unreal did not confirm lag", who, lag)
        check(log.count(notice) == int(who == COP), "alarm recipients", who)
    print("PASS Gaia H1 / two remote thieves, police dispatch, sale, occupied and vacant refill")


if __name__ == "__main__":
    import open_bay as bay

    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", bay.args.port))
    bay.folder = Path(tempfile.mkdtemp(prefix="heist-network-", dir=bay.OUTPUT))
    print("Logs", bay.folder, flush=True)
    try:
        exercise()
    finally:
        for process in bay.sessions.values():
            if process.poll() is None:
                process.terminate()
        for process in bay.sessions.values():
            process.wait(30)
