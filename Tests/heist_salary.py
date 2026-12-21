"""Run via python Tools/RunTest.py -n 2 -- python -B Tests/heist_salary.py --development --port 18492."""
import tempfile
import time
from pathlib import Path

import heist_missions as missions
from heist_missions import bay, h, ids, probe, FLAGS

HOST, COP = "civil", "police"
missions.HOST = HOST


def connect(conflict=False):
    h.start_checked(COP, bay.endpoint+"?Profile=1", "-ShadyportPolice", *FLAGS)
    bay.wait(COP, "job=1 ", 240)
    if conflict:
        bay.wait(COP, "SHADYPORT_CITY notice=Unresolved vault transaction", 60)
        state = h.command(COP)
        h.check(state["ready"] == "0" and state["credits"] == "0", "conflict accepted", state)
        return state
    state = h.until(COP, lambda s: s["ready"] == "1", "ready", 60)
    ids[COP] = int(state["pid"])
    bay.wait(HOST, "players=2 ", 60)
    return probe(COP, server=True)


def disconnect():
    proc = bay.sessions[COP]
    proc.terminate()
    proc.wait(30)
    bay.wait(HOST, "players=1 ", 100)
    (bay.folder / f"{COP}.cmd").unlink(missing_ok=True)
    (bay.folder / f"{COP}.log").rename(bay.folder / f"visit-{ids[COP]}.log")


def earn(saved):
    before = probe(COP, "salary", server=True)
    time.sleep(3)
    still = probe(COP, server=True)
    h.check(before["duty"] == still["duty"] == "1798.000", "idle", before, still)
    h.command(COP, "walk")
    try:
        bay.wait(COP, rf"SHADYPORT_CITY payout=-2 saved={int(saved)} credits={5000 if saved else 10000} value=-5000\b", 15)
    finally:
        h.command(COP, "stop")
    time.sleep(3)
    state = probe(COP, server=True)
    h.check(state["rejected"] == str(int(not saved)) and float(state["duty"]) < 20, state)
    log = (bay.folder / f"{COP}.log").read_text(encoding="utf8", errors="replace")
    h.check(log.count("value=-5000") == 1, "duplicate statement")
    print("PASS salary boundary", saved, state["credits"], state["duty"], flush=True)


def run():
    h.start_checked(HOST, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=2", f"-port={bay.args.port}",
                    "-MULTIHOME=127.0.0.1", "-SalaryTest", *FLAGS)
    bay.wait(HOST, "job=2 players=1 ", 240)
    h.check(connect()["credits"] == "0", "dirty profile")
    earn(True)
    vault = bay.folder / f"{COP}.cmd.base"
    data = vault.read_bytes()
    h.check(data.decode("utf-8-sig").split(",")[0] == "5000", "disk")
    disconnect()
    state = connect()
    h.check(state["credits"] == "5000" and float(state["duty"]) < 1, "rejoin", state)
    # Simulate another writer changing the isolated profile after login.
    changed = data.replace(b"5000,", b"5001,", 1)
    h.check(changed != data, "fixture")
    vault.write_bytes(changed)
    earn(False)
    h.check(vault.read_bytes() == changed, "overwrote concurrent revision")
    disconnect()
    pending = vault.with_suffix(".base.pending")
    receipt = pending.read_bytes()
    h.check(receipt.startswith(b"3|") and b"|5000," in receipt and b"|10000," in receipt, receipt)
    connect(conflict=True)
    h.check(vault.read_bytes() == changed and pending.read_bytes() == receipt, "conflict replayed")
    print("PASS police client, idle start, single deposit, reconnect and conflicting revision")


if __name__ == "__main__":
    bay.folder = Path(tempfile.mkdtemp(prefix="salary-", dir=bay.OUTPUT / "loot-bahia"))
    print(bay.folder, flush=True)
    try:
        run()
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
            proc.wait(30)
