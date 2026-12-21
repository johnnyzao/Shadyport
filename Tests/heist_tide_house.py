"""Bahia listen host. Run with Tools/RunTest.py -n 1 -- python -B Tests/heist_tide_house.py --development."""
from pathlib import Path
import tempfile

from economy import state as trade_state
from heist_tier_one import HOST, bay, h, probe


def run():
    vault = bay.folder / f"{HOST}.cmd.base"
    balance = 4000
    vault.write_text(f"{balance},0,0,0", encoding="ascii")
    h.start_checked(HOST, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=0", f"-port={bay.args.port}",
                    "-MULTIHOME=127.0.0.1", "-HeistTest", "-TradeTest", "-multiprocess",
                    "-NoSaveConfig", "-NoAssetRegistryCacheWrite", render=True)
    bay.wait(HOST, "job=0 players=1 ", 240)
    first = h.until(HOST, lambda s: s["ready"] == "1", "ready", 60)
    bag = h.totals(h.items(first))
    h.check(not any(bag[k] for k in (100, 101, 106)), first)
    placed = probe("market")
    # During streaming several seconds can pass between reads of the command file.
    h.until(HOST, lambda s: float(s["time"]) >= float(placed["time"]) + .5, "at counter")
    h.command(HOST, "use", 1)
    h.command(HOST, "use", 0)
    trade_state("shop=1 .*tab=0 row=0 ", HOST)
    h.check(probe()["shop"] == "1", "Tide House did not open")

    def tap(key):
        # A distinct sequence also allows consecutive presses of the same key.
        bay.send(HOST, f"tap {key} {next(h.sequence)}")

    def verify():
        state = h.command(HOST)
        stock = h.items(state)
        h.check(h.totals(stock) == bag and int(state["credits"]) == balance, state, bag, balance)
        h.check(vault.read_text(encoding="utf-8-sig") == f"{balance},0,0,0", "incorrect vault snapshot")
        status = probe()
        h.check(status["shop"] == "1" and status["loot"] == "0", "tool became sellable", status)
        return stock

    for tab in (1, 2):
        tap("tab")
        trade_state(f"shop=1 .*tab={tab} row=0 ", HOST)
    for row in (1, 2, 3):
        tap("right")
        trade_state(f"shop=1 .*tab=2 row={row} ", HOST)
    tap("store")
    verify()
    for row, kind, price, count in ((3, 100, 100, 6), (4, 101, 400, 1), (5, 106, 3000, 1)):
        if row != 3:
            tap("right")
            trade_state(f"shop=1 .*tab=2 row={row} ", HOST)
        for _ in range(count):
            tap("enter")
            balance -= price
            bag[kind] += 1
            bay.wait(HOST, rf"SHADYPORT_CITY payout=-2 saved=1 credits={balance} value={price} pack=0\b")
            stock = verify()
    h.check(sorted(qty for _, kind, qty, _ in stock if kind == 100) == [1, 5], stock)
    tap("enter")
    bay.wait(HOST, "SHADYPORT_CITY notice=Insufficient balance")
    h.check(verify() == stock, "refusal changed inventory")
    # Wait for the Escape acknowledgement before replacing the probe command.
    h.command(HOST, "close")
    h.check(probe()["shop"] == "0", "Tide House stayed open")
    print("PASS Tide House / tools, stacking, reserve, balance, sale value and refusal")


if __name__ == "__main__":
    root = bay.OUTPUT / "loot-bahia" / "L81"
    root.mkdir(parents=True, exist_ok=True)
    bay.folder = Path(tempfile.mkdtemp(prefix="tide-house-", dir=root))
    print(bay.folder, flush=True)
    try:
        run()
    finally:
        for process in bay.sessions.values():
            if process.poll() is None:
                process.terminate()
            process.wait(30)
