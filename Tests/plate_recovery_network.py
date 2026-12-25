"""Run via python Tools/RunTest.py -n 3 -- Tests/plate_recovery_network.py --development --port 21544 --lag-ms 80."""
import argparse
import hashlib
import statistics
import sys
import tempfile
import time

# Parse our option before open_bay consumes the shared command line.
parser = argparse.ArgumentParser(add_help=False, allow_abbrev=False)
parser.add_argument("--lag-ms", type=int, default=0, help="Outgoing delay per endpoint")
parser.add_argument("--loss", type=int, default=0, help="Outgoing packet loss percentage")
parser.add_argument("--under-fire", action="store_true", help="Hit an active plate, verify cancellation, then retry")
parser.add_argument("--deadline", action="store_true", help="Hit on the server tick that commits the plate")
parser.add_argument("--burst", action="store_true", help="Three MX7 torso hits during and at plate completion")
parser.add_argument("--jitter-ms", type=int, default=0, help="Extra delay on alternating packets")
parser.add_argument("--variance-ms", type=int, default=0, help="Random delay variation in either direction")
args, remaining = parser.parse_known_args()
if args.burst:
    args.deadline = True
if not 0 <= args.loss <= 100 or args.jitter_ms < 0 or not 0 <= args.variance_ms <= args.lag_ms:
    parser.error("Use 0-100 percent loss, nonnegative jitter and variance no greater than base delay")
sys.argv[1:] = remaining
from plates_network import bay, state, to_quay, place, seen, quick, mark, PLATE, VESTS

OPTIONS = ['-TradeTest','-ShadyportConsumeTest','-ShadyportPlateWatch','-multiprocess','-NoAssetRegistryCacheWrite','-NoSaveConfig','-NoShaderWorker','-ResX=480','-ResY=300','-dpcvars=r.ScreenPercentage=40,sg.ShadowQuality=0,sg.GlobalIlluminationQuality=0,sg.ReflectionQuality=0,sg.PostProcessQuality=0,sg.EffectsQuality=0']


# Unreal uses PktLagMin instead of PktLag when PktJitter is enabled.
settings = {"PktLagMin" if args.jitter_ms else "PktLag": args.lag_ms,
            "PktJitter": args.jitter_ms, "PktLagVariance": args.variance_ms, "PktLoss": args.loss}
OPTIONS.extend(f"-{k}={v}" for k, v in settings.items() if v)
if args.loss:
    OPTIONS.append("-LogCmds=LogNet VeryVerbose")
if args.deadline:
    OPTIONS.append("-ShadyportPlateDeadline")


def begin():
    start=mark()
    quick('thief','press Three')
    deadline=time.monotonic()+(18 if args.deadline else 6)
    while not any(s['item']==PLATE for s in seen('thief',start)):
        if time.monotonic()>deadline: raise TimeoutError("plate use")
        time.sleep(.04)
    return start



def finished(vest,armor,stock):
    segments=sum(armor>=step for step in VESTS[vest])
    expected=f"vest={vest} armor={armor} segments={segments} stock={stock} applying=0 down=0"
    deadline=time.monotonic()+(25 if args.deadline else 12)
    while time.monotonic()<deadline:
        rows=[line for line in bay.tail('thief') if 'PLATE_STATE' in line]
        if rows and expected in rows[-1]:
            time.sleep(.75)
            return
        time.sleep(.08)
    raise TimeoutError((expected,rows[-1:]))



def interrupt_plate(vest, armor, stock, damage):
    """Wait for both clients to see an active use before requesting server damage."""
    start = begin()
    deadline = time.monotonic() + 3
    while True:
        views = [seen(who, start) for who in ("thief", "civil")]
        if all(v and v[-1]["item"] == PLATE and v[-1]["phase"] >= 32 for v in views):
            break
        if time.monotonic() >= deadline:
            raise TimeoutError(("active plate on both clients", [v[-1:] for v in views]))
        time.sleep(.02)
    phases = [v[-1]["phase"] for v in views]
    assert max(phases) < 80 and all(v[-1]["armor"] == armor for v in views), views
    assert views[0][-1]["start"] == views[1][-1]["start"]
    hp = views[0][-1]["hp"]
    left = max(0, armor - damage)
    expected_hp = hp - max(0, damage - armor)
    quick("police", f"place hurt{damage}")
    # Check after the original deadline, so a delayed credit or debit cannot pass.
    time.sleep(2.4)
    finished(vest, left, stock)
    for who in ("thief", "civil"):
        samples = seen(who, start)
        last = samples[-1]
        assert (last["item"], last["armor"], last["hp"]) == (0, left, expected_hp), (who, samples[-5:])
        assert all(s["armor"] in (armor, left) for s in samples), (who, samples)
        assert all(a["armor"] >= b["armor"] for a, b in zip(samples, samples[1:])), (who, samples)
        if who == "thief":
            assert last["hud"] == left * 10, last
    print(f"PASS interrupted vest={vest} phases={phases} hit={damage} armor={armor}->{left} "
          f"hp={hp}->{expected_hp} stock={stock} kept", flush=True)
    return left


def wait_for_peers(vest, armor, hp=None):
    offsets = mark()
    expected = f"PLATE_PEER vest={vest} armor={armor} applying=0".encode()
    timeout = time.monotonic() + 40
    for who, offset in offsets.items():
        target = expected
        if hp is not None:
            target += f" hp={hp} ".encode()
            if who == "thief":
                target += f"hud={armor*10}".encode()
        with (bay.folder / f"{who}.log").open("rb") as stream:
            stream.seek(offset)
            consecutive = 0
            while consecutive < 3:
                for line in stream:
                    if b"PLATE_PEER " in line:
                        consecutive = consecutive + 1 if target in line else 0
                if time.monotonic() >= timeout:
                    raise TimeoutError((who, target))
                time.sleep(.1)


def deadline_case(vest, gain, initial, before):
    """The host injects 10 damage on either side of the real TradeTick call."""
    order = "hitfirst" if before else "platefirst"
    place(f"platekit vest={vest} stock=5 initial={initial} {order}")
    finished(vest, initial, 5)
    # Wait for a fresh controller update after setup, even across a long network stall.
    client = bay.folder / "thief.log"
    offset = client.stat().st_size
    timeout = time.monotonic() + 20
    while True:
        with client.open("rb") as stream:
            stream.seek(offset)
            updates = [line for line in stream if f"PLATE_STATE vest={vest} armor={initial} ".encode() in line
                       and b"stock=5 applying=0 down=0" in line]
        if len(updates) >= 3:
            break
        if time.monotonic() >= timeout:
            raise TimeoutError(("unstable setup", vest, initial))
        time.sleep(.1)
    wait_for_peers(vest, initial)
    server = bay.folder / "police.log"
    offset = server.stat().st_size
    expected_input = initial - 10 if before else initial
    output = expected_input if before else min(100, initial + gain)
    final = output if before else output - 10
    stock = 5 if before else 4
    sent = time.monotonic()
    start = begin()
    latency = (time.monotonic() - sent) * 1000
    finished(vest, final, stock)
    time.sleep(1)
    finished(vest, final, stock)
    wait_for_peers(vest, final)
    with server.open("rb") as stream:
        stream.seek(offset)
        rows = [line.split("PLATE_DEADLINE ")[1] for line in stream.read().decode("utf8", "replace").splitlines()
                if "PLATE_DEADLINE " in line]
    assert len(rows) == 1, rows
    event = dict(field.split("=") for field in rows[0].split())
    assert float(event["now"]) >= float(event["end"]), event
    expected = dict(vest=vest, before=int(before), initial=initial, input=expected_input,
                    output=output, final=final, stock=5, left=stock, applying=0)
    assert all(int(event[k]) == v for k, v in expected.items()), (expected, event)
    starts = set()
    for who in ("thief", "civil"):
        samples = seen(who, start)
        active = [s for s in samples if s["item"] == PLATE]
        assert active and active[0]["armor"] == initial, (who, samples[:3])
        starts.update(s["start"] for s in active)
        assert len(starts) == 1, starts
        assert all(s["hp"] == 100 for s in samples), (who, samples[-3:])
        assert all(s["armor"] in (initial, final) for s in samples), (who, samples[-5:])
        assert all(a["armor"] != final or b["armor"] == final for a,b in zip(samples,samples[1:])), who
        last = samples[-1]
        assert last["item"] == 0 and last["armor"] == final, (who, last)
        if who == "thief":
            assert last["hud"] == final * 10, last
    print(f"PASS owner=observer=hud {rows[0]}", flush=True)
    return latency


def burst_case(vest, gain, initial, timing):
    before = timing != "platefirst"
    order = "hitfirst" if before else "platefirst"
    place(f"platekit vest={vest} stock=5 initial={initial} burst {timing} {order}")
    finished(vest, initial, 5)
    wait_for_peers(vest, initial, 100)
    server = bay.folder / "police.log"
    offset = server.stat().st_size
    sent = time.monotonic()
    start = begin()
    latency = (time.monotonic() - sent) * 1000
    # Check every authoritative hit. The clients can coalesce intermediate updates.
    time.sleep(3)
    with server.open("rb") as stream:
        stream.seek(offset)
        rows = [line.split("PLATE_BURST ")[1] for line in stream.read().decode("utf8", "replace").splitlines()
                if "PLATE_BURST " in line]
    print(f"BURST {timing} {rows}", flush=True)
    assert len(rows) == 3, rows
    events = [dict(pair.split("=") for pair in row.split()) for row in rows]
    times = [float(e["now"]) - float(e["end"]) for e in events]
    assert all(b > a for a, b in zip(times, times[1:])), times
    if timing == "middle":
        assert times[0] < -.5 and times[-1] < 0, times
    elif timing == "crossing":
        assert times[0] < 0 <= times[-1], times
    else:
        assert times[0] >= 0, times
    armor, hp = initial, 100
    stock = 5 if before else 4
    for i, event in enumerate(events, 1):
        shield = min(100, armor + gain) if i == 1 and not before else armor
        hp -= max(0, 21 - shield)
        left = max(0, shield - 21)
        expected = dict(vest=vest, shot=i, design=5, initial=armor, input=left if before else armor,
                        output=left if before else shield, final=left, hp=hp, stock=stock, applying=0)
        assert all(int(event[k]) == v for k, v in expected.items()), (expected, event)
        armor = left
    finished(vest, armor, stock)
    wait_for_peers(vest, armor, hp)
    starts = set()
    for who in ("thief", "civil"):
        samples = seen(who, start)
        active = [s for s in samples if s["item"] == PLATE]
        assert active and active[0]["armor"] == initial and not samples[-1]["item"], (who, samples[-4:])
        starts.update(s["start"] for s in active)
    assert len(starts) == 1, starts
    finished(vest, armor, stock)
    print(f"PASS burst vest={vest} timing={timing} initial={initial} armor={armor} hp={hp} stock={stock} "
          "server=owner=observer hud=ok", flush=True)
    return latency


class BuildChanged(RuntimeError):
    """A shared build replaced the editor module before the last client launched."""


def exercise():
    elapsed = []
    hashes = {}

    def launch(who, url, *flags, render=False):
        bay.start(who, url, *flags, *OPTIONS, render=render)
        # A shared build can replace the module on disk between launches.
        module = bay.sessions[who].shadyport_module
        hashes[who] = hashlib.sha256(module.read_bytes()).hexdigest()

    launch('police', '/Game/Shadyport/Maps/PortoGaia?listen?Profile=1',
           f'-port={bay.args.port}', '-MULTIHOME=127.0.0.1', '-ShadyportPolice')
    state('ready=1','police',240)
    launch('civil', bay.endpoint+'?Profile=2', render=True)
    bay.wait('civil','job=2 players=2',300)
    launch('thief', bay.endpoint, render=True)
    state('ready=1',seconds=300)
    bay.wait('police','players=3 ')
    print('Modules',hashes,flush=True)
    if len(set(hashes.values())) != 1:
        raise BuildChanged(hashes)
    for who in bay.sessions:
        log = (bay.folder / f"{who}.log").read_text(encoding="utf8", errors="replace")
        for key, value in settings.items():
            if value:
                assert f"{key} set to {value}\n" in log, (who, key, value)
        print(f"PASS {who} {settings}", flush=True)
    to_quay()
    if args.under_fire or args.deadline:
        # Both remote pawns must become relevant after the server teleports them to the quay.
        time.sleep(6)
    offsets = {who: (bay.folder / f"{who}.log").stat().st_size for who in bay.sessions}
    scenarios = [(7,[25,-15,35,60,85,100]),(8,[33,-6,61,94,100]),(9,[50,-1,99,-72,77,100]),(10,[100,-73,100])]
    if args.under_fire:
        # A tuple is damage during use. The next number is the expected retry result.
        # Legendary needs a preparatory hit before each use because one plate fills it.
        scenarios = [(7, [25, (15,), 35, (40,), 25]),
                     (8, [33, (6,), 61, (66,), 33]),
                     (9, [50, (23,), 77, (82,), 50]),
                     (10, [100, -40, (33,), 100, -40, (65,), 100])]
    if args.deadline:
        scenarios = []
        for vest, gain in ((7, 25), (8, 33), (9, 50), (10, 100)):
            if args.burst:
                for initial, timing in ((75, "middle"), (27, "crossing"), (27, "hitfirst"),
                                        (27, "platefirst"), (95, "platefirst")):
                    elapsed.append(burst_case(vest, gain, initial, timing))
                continue
            for initial, before in ((27, True), (27, False), (95, False)):
                elapsed.append(deadline_case(vest, gain, initial, before))
    for vest,steps in scenarios:
        stock=5
        place(f'platekit vest={vest} stock={stock}')
        armor=0
        finished(vest,armor,stock)
        for target in steps:
            if isinstance(target, tuple):
                armor = interrupt_plate(vest, armor, stock, target[0])
                continue
            if target<0:
                quick('police',f'place hurt{-target}')
                armor+=target
                finished(vest,armor,stock)
                print('HIT',vest,armor,flush=True)
                continue
            sent = time.monotonic()
            start=begin()
            elapsed.append((time.monotonic() - sent) * 1000)
            stock-=1
            finished(vest,target,stock)
            starts = set()
            for who in ('thief','civil'):
                samples=seen(who,start)
                deadline = time.monotonic() + 3
                while (not samples or samples[-1]['item']) and time.monotonic() < deadline:
                    time.sleep(.05)
                    samples = seen(who, start)
                active=[s for s in samples if s['item']==PLATE]
                assert active and samples[-1]['item']==0 and samples[-1]['armor']==target,(who,samples[-4:])
                starts.update(s['start'] for s in active)
                assert len(starts) == 1, (who, starts)
                assert all(s['armor'] in (armor, target) for s in samples), (who, samples)
                assert all(a['armor'] <= b['armor'] for a,b in zip(samples,samples[1:])), (who, samples)
                assert all(s['armor']==armor for s in active[:-1]),(who,active[-4:])
                if who=='thief': assert samples[-1]['hud']==target*10,samples[-1]
            print(f'PASS vest={vest} {armor}->{target} stock={stock} owner=observer=hud',flush=True)
            armor=target
        if stock and armor == 100:
            start=mark()
            quick('thief','press Three')
            time.sleep(2.4)
            finished(vest,100,stock)
            assert not any(s['item'] for s in seen('thief',start))
            print('PASS full',vest,stock,flush=True)
    for who in bay.sessions:
        log = (bay.folder / f"{who}.log").read_text(encoding="utf8", errors="replace")
        assert "Fatal error:" not in log and "Ensure condition failed" not in log, who
        if args.loss:
            with (bay.folder / f"{who}.log").open("rb") as stream:
                stream.seek(offsets[who])
                drops = sum(b"Dropping outgoing packet at " in row for row in stream)
            print(f"{who} outgoing packets dropped during vest tests: {drops}", flush=True)
            assert drops > 0, (who, "no simulated losses recorded")
    print(f"Command to first local sample including probe polling: median {statistics.median(elapsed):.0f} ms")
    print('ALL PASS',flush=True)

def run_once():
    with tempfile.TemporaryDirectory(prefix="plate-recovery-", dir=bay.OUTPUT) as folder:
        bay.folder = bay.Path(folder)
        try:
            exercise()
        except Exception:
            for role in bay.sessions:
                print(role, bay.tail(role)[-5:], flush=True)
                path = bay.folder / f"{role}.log"
                if path.exists():
                    rows = [line.strip() for line in path.read_text(encoding="utf8", errors="replace").splitlines()
                            if "PLATE_WATCH " in line or "PLATE_STATE " in line]
                    print(role, "plate samples", len(rows), rows[-8:], flush=True)
            raise
        finally:
            for proc in bay.sessions.values():
                if proc.poll() is None:
                    proc.terminate()
                    proc.wait(30)
            bay.sessions.clear()


if __name__ == "__main__":
    for attempt in range(3):
        try:
            run_once()
            break
        except BuildChanged:
            if attempt == 2:
                raise
            print("Restarting all three peers after a module change before gameplay", flush=True)
