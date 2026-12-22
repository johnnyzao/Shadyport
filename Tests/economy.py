"""Listen server and remote player. Purchases are covered by journey_rules.py."""
import re
import socket
import tempfile
import time
import open_bay as bay


def state(pattern, who="thief", seconds=35):
    end = time.monotonic() + seconds
    line = ""
    while time.monotonic() < end:
        if bay.sessions[who].poll() is not None:
            raise RuntimeError(f"{who} exited")
        lines = [s for s in bay.tail(who) if "TRADE_STATE" in s]
        if lines:
            line = lines[-1]
            if re.search(pattern, line):
                print(who, line, flush=True)
                return
        time.sleep(.15)
    raise TimeoutError((pattern, line))


def tap(action):
    bay.send("thief", "tap " + action)


def place(name):
    bay.send("police", "place " + name)
    time.sleep(.3)


def exercise_journey():
    old = bay.folder / "thief.cmd.base"
    old.write_text("1200,1,0,0")
    # Resume a saved shift with two seconds left, using the officer's own rifle.
    salary = 5000 if bay.args.original else 10000
    bay.profile.seed(bay.folder, "police", duty=1798, rifle=True)
    opts = ["-TradeTest", "-multiprocess", "-NoAssetRegistryCacheWrite", "-NoSaveConfig", "-NoShaderWorker"]
    bay.start("police", "/Game/Shadyport/Maps/PortoGaia?listen?Profile=1", f"-port={bay.args.port}",
              "-MULTIHOME=127.0.0.1", "-ShadyportPolice", *opts)
    state("ready=1", "police", 240)
    bay.wait("police", f"SHADYPORT_CITY salary id=.* pay={salary} remaining=")
    bay.wait("police", f"SHADYPORT_CITY payout=1 saved=1 credits={10000+salary} value={salary}")
    officer = bay.profile.read(bay.folder, "police")
    assert officer.credits == 10000 + salary and officer.duty < 30, officer
    bay.journey("police", "role=1 weapons=1 .*masked=0 loaded=30 ")
    bay.send("police", "press LeftMouseButton 1")
    bay.journey("police", r"role=1 .*masked=0 loaded=2\d ")
    bay.start("thief", bay.endpoint, *opts)
    state("ready=1 shop=0 bag=0 credits=10000 pack=0 vest=0 used=0 cap=30 goods=0 boxes=0", seconds=240)
    bay.journey("thief", "role=2 weapons=0 utilities=0 ammo=0 pouch=4")
    bay.wait("police", "job=1 players=2")
    assert not old.exists(), "obsolete wallet survived"
    bay.mask()
    place("deck")
    bay.wait("thief", "SHADYPORT_CITY payout=0 saved=1 credits=10000 value=0")
    bay.wait("police", "players=1 ", 120)
    bay.returned("thief")
    bay.retire("thief")
    bay.profile.seed(bay.folder, "thief", bag=1, plates=3, pills=2)
    bay.start("thief", bay.endpoint, *opts)
    state("ready=1 .*pack=1 ", seconds=240)
    bay.mask()
    state("credits=10000 pack=1 vest=0 used=0 cap=30")
    state("seen=1", "police")
    if bay.args.capture:
        state("meshes=1")
    bay.send("thief", "map on")
    bay.frame("Mapa")
    bay.send("thief", "map off")
    place("silk")
    bay.use("thief")
    state("used=1 cap=30 goods=450 boxes=0")
    bay.use("thief")
    bay.wait("thief", "SHADYPORT_CITY notice=Shop empty")
    place("card")
    place("arrest")
    bay.use("police")
    # Only the silk is seized. The legal backpack and its contents are retained.
    reward = 450 if bay.args.original else 90
    total = 10000 + salary + reward
    bay.wait("police", f"SHADYPORT_CITY arrest seized=450 reward={reward}")
    state(f"credits={total} pack=0", "police")
    bay.wait("thief", "SHADYPORT_CITY payout=-4 saved=1 .*end=2")
    bay.wait("police", "players=1 ", 120)
    bay.restart("thief", bay.endpoint, *opts)
    state("ready=1 .*credits=10000 pack=1 vest=0 used=0 cap=30 goods=0", seconds=240)
    bay.journey("thief", "role=2 weapons=0 utilities=0 ammo=0 pouch=4 .*plates=3 kept=2")
    bay.mask()
    # Keep the death box clear of the watch counter and its 60 s restock timer.
    place("safe")
    place("fall")
    bay.wait("police", "players=1 ", 120)
    bay.wait("thief", "SHADYPORT_CITY payout=-3 saved=1 .*end=1")
    bay.journey("police", "boxes=1 ")
    bay.restart("thief", bay.endpoint, *opts)
    state("ready=1 .*credits=10000 pack=0 vest=0 used=0 cap=30 goods=0", seconds=240)
    bay.journey("thief", "role=2 weapons=0 utilities=0 ammo=0 pouch=4 .*plates=0 kept=2")
    bay.mask()
    place("watch")
    bay.use("thief")
    state("used=2 cap=30 goods=950")
    tap("bag")
    state("bag=1")
    bay.frame("Carga")
    tap("close")
    place("quay")
    time.sleep(2.5)
    state("credits=10000 pack=0 .*goods=950")
    place("exchange")
    bay.wait("thief", "SHADYPORT_CITY payout=0 saved=1 credits=10950 value=950 pack=0")
    bay.wait("police", "players=1 .*locked=1", 100)
    bay.returned("thief")
    bay.restart("thief", bay.endpoint, *opts)
    state("ready=1 .*credits=10950 pack=0 vest=0 used=0 cap=30 goods=0 boxes=0", seconds=180)
    bay.wait("thief", "job=2 .*wanted=0")
    state(f"credits={total} pack=0", "police")
    assert not old.exists()
    assert bay.profile.read(bay.folder, "police").credits == total
    print("PASS / pay, police fire, old profile reset, raid, cooldown, arrest, death, drop, dock sale and reconnect")


def recover_drop(pid, amount, reserve):
    import heist_network as h
    # Fall on clear ground, then return after respawn to inspect the actual personal cache.
    h.command("police", "away", pid)
    bay.wait("thief", "wanted=1 .*x=14600 y=500 ")
    before = h.items(h.command("thief"))
    cash, = [row for row in before if row[1] == h.CASH]
    assert cash[2] == amount, cash
    place("fall")
    bay.wait("thief", "out=1 ")
    bay.wait("thief", "SHADYPORT_CITY payout=-2 saved=1 credits=1200 value=0 pack=1")
    bay.wait("thief", "job=0 .*wanted=0 .*out=0 ", 60)
    assert bay.wallet("thief") == (1200, 1, 0, 0, 2, 1, 0, 0, reserve)
    h.command("police", "away", pid)
    bay.wait("thief", "x=14600 y=500 ")
    bag = h.totals(h.items(h.command("thief")))
    assert not bag[h.CASH] and not bag[19], bag
    bay.use("thief")
    opened = h.until("thief", lambda s: s["mode"] == "2" and h.items(s, "ext"), "death drop")
    stock = h.items(opened, "ext")
    row, = [r for r in stock if r[1] == h.CASH]
    assert row[:3] == cash[:3] and h.totals(h.items(opened)) == bag, opened
    assert h.totals(stock)[19] == 3, stock
    h.click("thief", row, stock, bag)
    h.command("thief", "close")
    h.until("thief", lambda s: s["mode"] == "0", "drop closed")


def exercise():
    if bay.args.journey or not bay.args.original:
        return exercise_journey()
    import heist_network as h
    bay.join_city("police", 1, 1)
    bay.check_fire("police")
    # The four-field wallet is still valid. No cargo means no payout or travel.
    file = bay.folder / "thief.cmd.base"
    file.write_text("1200,1,0,0", encoding="ascii")
    bay.join_city("thief", 0, 2, 1200)
    state("ready=1 shop=0 bag=0 credits=1200 pack=0 vest=0 used=0 cap=30 goods=0 boxes=0 ")
    place("deck")
    time.sleep(3)
    bay.wait("thief", "job=0 players=2 .*wanted=0 .*out=0 ")
    assert bay.wallet("thief") == (1200, 1, 0, 0)
    bay.retire("thief")
    bay.wait("police", "players=1 ", 120)
    # Bica equipped, three plates in the backpack, two boxes of pills in reserve.
    plates, reserve = 3 << 32, 2 << 40
    file.write_text(f"1200,1,0,0,2,1,0,{plates},{reserve}", encoding="ascii")
    pid = bay.join_city("thief", 0, 2, 1200)
    state("credits=1200 pack=1 vest=0 used=1 cap=30 goods=0 ")
    state("seen=1", "police")
    if bay.args.capture:
        state("meshes=1")
        bay.send("thief", "map on")
        bay.frame("Mapa")
        bay.send("thief", "map off")
    assert h.totals(h.items(h.command("thief")))[19] == 3
    _, stock = bay.take_cash(pid, 0)
    bay.arrest(pid, stock)
    # An arrest confiscates the stolen stack. Only a death can drop the legal plates.
    saved = bay.wallet("thief")
    assert saved == (1200, 1, 0, 0, 2, 1, 0, plates, reserve), saved
    assert h.totals(h.items(h.command("thief")))[19] == 3
    bay.retire("thief")
    bay.wait("police", "players=1 ", 120)
    pid = bay.join_city("thief", 0, 2, 1200)
    bay.verify_stock(pid, 0, stock, 0)
    state("credits=1200 pack=1 vest=0 used=1 cap=30 goods=0 ")
    assert h.totals(h.items(h.command("thief")))[19] == 3
    amount, _ = bay.take_cash(pid, 1)
    tap("bag")
    state("bag=1")
    bay.frame("Carga")
    tap("close")
    state("bag=0 ")
    recover_drop(pid, amount, reserve)
    bay.sale(pid, amount, 1200, 2, desk=True)
    state(f"credits={1200+amount} pack=1 vest=0 used=0 cap=30 goods=0 boxes=0 ")
    assert bay.wallet("thief") == (1200+amount, 1, 0, 0, 2, 1, 0, 0, reserve)
    print("PASS / legacy wallet, police fire, arrest, persistence, H1, death drop and desk sale")


if __name__ == "__main__":
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", bay.args.port))
    with tempfile.TemporaryDirectory(prefix="economia-", dir=bay.OUTPUT) as tmp:
        bay.folder=bay.Path(tmp)
        if bay.args.capture:
            bay.args.capture.mkdir(parents=True, exist_ok=True)
        try:
            exercise()
        except Exception:
            for role in bay.sessions:
                print(role, "\n".join([s for s in bay.tail(role)
                      if re.search("BAY_STATE|SHADYPORT_CITY|Error:|Fatal|Failure|Travel:|LogNet:",s)][-10:]))
            raise
        finally:
            for process in bay.sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(30)
