"""Verify the actual on-disk reward and server inventory across two fresh sessions."""
from pathlib import Path
import tempfile

from heist_tier_one import HOST, bay, h


def visit(number, expected):
    h.start_checked(HOST, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=0",
                    f"-port={bay.args.port + number}", "-MULTIHOME=127.0.0.1",
                    "-HeistTest", "-TradeTest", "-multiprocess", "-NoSaveConfig",
                    "-NoAssetRegistryCacheWrite")
    process = bay.sessions[HOST]
    try:
        bay.wait(HOST, "job=0 players=1 ", 180)
        state = h.until(HOST, lambda s: s["ready"] == "1", "ready", 40)
        h.check(h.totals(h.items(state))[100] == expected, number, state)
        h.check(int(state["credits"]) == 735, state)
        bay.send(HOST, "quit now")
        h.check(process.wait(30) == 0, "unclean exit")
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(25)
    for ext in ("log", "cmd"):
        (bay.folder / f"{HOST}.{ext}").rename(bay.folder / f"visit-{number}.{ext}")


if __name__ == "__main__":
    root = bay.OUTPUT / "loot-bahia" / "L77"
    root.mkdir(exist_ok=True, parents=True)
    bay.folder = Path(tempfile.mkdtemp(prefix="picks-", dir=root))
    print(bay.folder, flush=True)
    wallet = bay.folder / f"{HOST}.cmd.base"
    wallet.write_text("735,0,0,0,0,0,0,0,0,0,3", encoding="ascii")
    for number, expected in enumerate((3, 0)):
        visit(number, expected)
        h.check(wallet.read_text(encoding="utf-8-sig") == "735,0,0,0", wallet.read_bytes())
    print("PASS one delivery of three mission picks across two visits")
