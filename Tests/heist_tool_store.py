"""Tide House, existing menu keys, server debit and tool IDs in the pack."""
from heist_tier_one import HOST, bay, h, probe
from pathlib import Path
import tempfile
import time


def run():
    path = bay.folder / f"{HOST}.cmd.base"
    path.write_text("3500,1,0,0", encoding="ascii")
    h.start_checked(HOST, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=0", f"-port={bay.args.port}",
                    "-MULTIHOME=127.0.0.1", "-HeistTest", "-TradeTest", "-multiprocess",
                    "-NoSaveConfig", "-NoAssetRegistryCacheWrite", render=False)
    bay.wait(HOST, "job=0 players=1 ", 240)
    first = h.until(HOST, lambda s: s["ready"] == "1", "ready", 60)
    h.check(int(first["credits"]) == 3500, first)
    probe("market")
    bay.use(HOST)
    h.check(probe()["shop"] == "1", "shop closed")

    def tap(key):
        bay.send(HOST, "tap " + key)
        h.check(probe()["shop"] == "1", key)

    for key in ("tab", "tab", "right", "right", "right"):
        tap(key)
    balance = 3500
    for kind, cost in ((100, 100), (101, 400), (106, 3000)):
        if kind != 100:
            tap("right")
        time.sleep(.6)
        tap("enter")
        balance -= cost
        bay.wait(HOST, f"SHADYPORT_CITY payout=-2 saved=1 credits={balance} value={cost} ", 10)
        state = h.command(HOST)
        h.check(h.totals(h.items(state))[kind] == 1 and bay.wallet(HOST)[0] == balance, state)
    time.sleep(.6)
    tap("enter")
    state = h.command(HOST)
    h.check(h.totals(h.items(state))[106] == 1 and bay.wallet(HOST)[0] == 0, state)
    bay.send(HOST, "quit now")
    h.check(bay.sessions[HOST].wait(30) == 0, "unclean exit")
    print("PASS Tide House: three tools, balances, rejection at zero credits")


if __name__ == "__main__":
    root = bay.OUTPUT / "loot-bahia" / "store"
    root.mkdir(parents=True, exist_ok=True)
    bay.folder = Path(tempfile.mkdtemp(prefix="buy-", dir=root))
    print(bay.folder, flush=True)
    try:
        run()
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
            proc.wait(30)
