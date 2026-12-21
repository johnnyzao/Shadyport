"""Alarm Response, police listen host and remote thief. Run via Tools/RunTest.py -n 2."""
from pathlib import Path
import tempfile

from heist_missions import HOST, COP, THIEF, FLAGS, ids, join, choose, probe, expect, h, bay


def run():
    h.start_checked(HOST, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=1", f"-port={bay.args.port}",
                    "-MULTIHOME=127.0.0.1", "-ShadyportPolice", *FLAGS)
    bay.wait(HOST, "job=1 players=1 ", 240)
    ids[COP] = int(h.until(COP, lambda s: s["ready"] == "1", "ready", 60)["pid"])
    join(THIEF, 0, 2)
    probe(COP, "site", 4, server=True)
    choose(COP, 1, 0)
    h.command(HOST, "sensor")
    h.command(HOST, "left", ids[THIEF])
    h.until(THIEF, lambda s: s["near"] == "1", "wardrobe")
    h.command(THIEF, "use", 1)
    try:
        h.until(THIEF, lambda s: s["mode"] == "2", "wardrobe open", 45)
    finally:
        h.command(THIEF, "use", 0)
    pending = h.command(HOST)
    h.check(pending["alarm"] == "1", pending)
    active = h.until(HOST, lambda s: s["alarm"] == "2", "silent alarm", 35)
    h.check(float(active["time"]) >= float(pending["alarm_at"]), "early dispatch")
    state = probe(COP, server=True)
    h.check(state["active"] == "Alarm Response" and state["credits"] == "0", state)
    probe(COP, "site", 0, server=True)
    expect(COP, "", 500, prefix="Mission complete")
    probe(COP, "site", 0, server=True)
    expect(COP, "", 500)
    saved = bay.folder / f"{COP}.cmd.base"
    h.check(saved.read_text(encoding="utf-8-sig").split(",")[0] == "500", "disk")
    print("PASS Alarm Response, remote wardrobe, server alarm and single saved reward")


if __name__ == "__main__":
    bay.folder = Path(tempfile.mkdtemp(prefix="response-", dir=bay.OUTPUT / "loot-bahia"))
    print(bay.folder, flush=True)
    try:
        run()
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
            proc.wait(30)
