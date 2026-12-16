"""Exercise vest and plate purchases and consumption on the Baía with three machines.

The thief buys and applies plates through the normal input on a remote client. The host
owns the rules and a second client watches the gesture. Both clients render offscreen.
"""
import re
import shutil
import socket
import tempfile
import time
from itertools import count

from economia import bay, place, state, tap

PLATE = 19
VESTS = {6: [25, 50, 75, 100], 7: [25, 50, 75, 100], 8: [33, 67, 100], 9: [50, 100], 10: [100]}
WATCH = re.compile(r"PLATE_WATCH (.*)")
sequence = count()
pushes, endings = [], []


def press(key):
    # The probe ignores a repeated command file. Each press needs a distinct suffix.
    tap(f"{key} {next(sequence)}")


def quick(who, action):
    """Send without the usual pause, to act inside the two seconds of an application."""
    pending = bay.folder / f"{who}.cmd.tmp"
    pending.write_text(f"{action} {next(sequence)}")
    deadline = time.monotonic() + 2
    while True:
        try:
            pending.replace(bay.folder / f"{who}.cmd")
            break
        except PermissionError:
            if time.monotonic() >= deadline:
                raise
            time.sleep(.01)
    time.sleep(.15)


def mark():
    return {who: (bay.folder / f"{who}.log").stat().st_size for who in ("thief", "civil")}


def seen(who, start):
    with (bay.folder / f"{who}.log").open("rb") as stream:
        stream.seek(start[who])
        text = stream.read().decode("utf8", "replace")
    samples = []
    for line in WATCH.findall(text):
        sample = dict(part.split("=") for part in line.split() if "=" in part)
        if "hud" in sample:
            samples.append({k: v if k == "mesh" else int(v) for k, v in sample.items()})
    return samples


def check(value, message, samples):
    if not value:
        raise AssertionError((message, *samples))


def during(use, first, last):
    """Samples whose previous frame was already inside the window: the log precedes the new pose."""
    return [now for old, now in zip(use, use[1:]) if old["phase"] >= first and now["phase"] <= last]


def begin():
    press("bag")
    state("bag=1")
    start = mark()
    quick("thief", "tap enter")
    end = time.monotonic() + 5
    while not any(s["item"] == PLATE for s in seen("thief", start)):
        if time.monotonic() > end:
            raise TimeoutError("plate gesture")
        time.sleep(.03)
    # Wait for the effect: a slow frame must not let the next command replace an unread one.
    quick("thief", "tap close")
    state("bag=0")
    return start


def verify(start, before, after, switched):
    """The same use on both screens. after is None when it was interrupted."""
    own, other = seen("thief", start), seen("civil", start)
    uses = [[s for s in view if s["item"] == PLATE] for view in (own, other)]
    for use in uses:
        check(len(use) > (2 if after is None else 5) and len({s["start"] for s in use}) == 1, "one gesture", use)
        check(all(s["armor"] == before for s in use[:-1]), "no early protection", use)
        held = during(use, 8, 74)
        check(held and all(s["mesh"] == "SM_Carvao" and not s["gun"] for s in held), "Carvao in hand", use)
    check(uses[0][0]["start"] == uses[1][0]["start"], "same start", uses)
    check(all(s["body"] and not s["view"] for s in during(uses[1], 8, 74)), "seen by other player", uses[1])
    # Exactly one of the two plates is visible to the owner, whichever view is active.
    check(all(s["body"] + s["view"] == 1 for s in during(uses[0], 8, 74)), "one plate for owner", uses[0])
    views = {s["first"] for s in uses[0]}
    check(not switched or views == {0, 1}, "camera switched during gesture", uses[0])
    for view in (own, other):
        check(view[-1]["item"] == 0 and not view[-1]["body"] and not view[-1]["view"] and
              view[-1]["mesh"] == "none", "hands released", view[-4:])
    if after is None:
        check(max(s["phase"] for use in uses for s in use) < 97, "gesture cut", uses[0][-3:])
        check(own[-1]["hud"] == own[-1]["armor"] * 10, "bar returned", own[-3:])
        return
    for use in uses:
        seated = during(use, 82, 200)
        check(not any(s["body"] or s["view"] for s in seated), "plate inside vest", use)
    if during(uses[1], 82, 200):
        endings.append(after)
    # The engine may skip pose updates of remote bodies in slow frames. Count the uses where
    # the push was really sampled; exercise() demands a minimum for the whole run.
    raised = [s["hand"] for s in uses[1] if 30 <= s["phase"] <= 60]
    lowered = [s["hand"] for s in uses[1] if s["phase"] >= 65]
    if raised and lowered and max(raised) - min(lowered) > 100:
        pushes.append(after)
    # The rig logs before this frame's HUD is drawn, so the bar belongs between the last two samples.
    for last, now in zip(uses[0], uses[0][1:]):
        low, high = (before + (after - before) * max(0, min(s["phase"], 100)) / 100 for s in (last, now))
        check(low - 2 <= now["hud"] / 10 <= high + 2, f"bar follows gesture {low}..{high}", [last, now])
    gaps = [max(b["phase"] - a["phase"] for a, b in zip(use, use[1:])) * 20 for use in uses]
    print(f"gesture {before}->{after}, longest gap {gaps[0]} ms owner / {gaps[1]} ms observer", flush=True)
    check(own[-1]["armor"] == other[-1]["armor"] == after and own[-1]["hud"] == after * 10, "confirmed armor", own[-2:])


def observer_frame(name):
    source = bay.folder / "civil.cmd.png"
    source.unlink(missing_ok=True)
    quick("civil", f"shot {name}")
    end = time.monotonic() + 8
    while not (source.exists() and source.read_bytes()[-8:-4] == b"IEND"):
        if time.monotonic() > end:
            raise TimeoutError(name)
        time.sleep(.05)
    shutil.copyfile(source, bay.args.capture / f"{name}.png")


def finished(vest, armor, total, used):
    plates = sum(armor >= step for step in VESTS[vest])
    state(f"vest={vest} (?=.*armor={armor} plates={plates}/{total}).*used={used} .*applying=0")
    time.sleep(.75)


def apply(vest, before, after, used, name=None):
    if name and bay.args.capture:
        quick("police", "place front")
        time.sleep(1)
    start = begin()
    old = seen("thief", start)[-1]["first"]
    quick("thief", "tap view")
    end = time.monotonic() + 1.2
    while seen("thief", start)[-1]["first"] == old and time.monotonic() < end:
        time.sleep(.03)
    if name and bay.args.capture:
        observer_frame(name + "-outro")
        bay.frame(name)
    finished(vest, after, len(VESTS[vest]), used)
    verify(start, before, after, True)


def interrupt(vest, before, damage, used):
    """Real server damage. The plate, the stock and any remaining protection stay."""
    start = begin()
    end = time.monotonic() + 1.5
    while seen("civil", start)[-1]["phase"] < 40 and time.monotonic() < end:
        time.sleep(.02)
    quick("police", f"place hurt{damage}")
    left = max(0, before - damage)
    finished(vest, left, len(VESTS[vest]), used)
    time.sleep(2)
    finished(vest, left, len(VESTS[vest]), used)
    verify(start, before, None, False)
    print(f"PASS / vest={vest}, {damage} damage interrupts and keeps the plate", flush=True)
    return left


def to_quay():
    place(f"quay {next(sequence)}")
    bay.wait("thief", "x=14600")
    bay.wait("civil", "x=14790")
    # Spawn protection lasts 2.5 s and would swallow the test damage.
    time.sleep(2.8)


def exercise():
    # Old format, Mareta and credits only. All other items come from the shop.
    (bay.folder / "thief.cmd.base").write_text("100000,0,0,0,16,4,0,0,0")
    opts = ["-TradeTest", "-ShadyportConsumeTest", "-ShadyportPlateWatch", "-multiprocess",
            "-NoAssetRegistryCacheWrite", "-NoSaveConfig", "-NoShaderWorker",
            *(["-ResX=800", "-ResY=500"] if bay.args.capture else
              # Measuring needs frames, not looks. Leave the GPU to any open game.
              ["-ResX=480", "-ResY=300", "-dpcvars=r.ScreenPercentage=40,sg.ShadowQuality=0,"
               "sg.GlobalIlluminationQuality=0,sg.ReflectionQuality=0,sg.PostProcessQuality=0,sg.EffectsQuality=0"])]
    bay.start("police", "/Game/Shadyport/Maps/Baia?listen?Profile=1", f"-port={bay.args.port}",
              "-MULTIHOME=127.0.0.1", *opts)
    state("ready=1", "police", 240)
    bay.start("thief", bay.endpoint + "?Profile=0", *opts, render=True)
    state("ready=1 (?=.*armor=0 )(?=.*used=0 ).*pack=4 vest=0 ", seconds=300)
    bay.start("civil", bay.endpoint + "?Profile=2", *opts, render=True)
    bay.wait("civil", "job=2 players=3", 300)
    for vest, amounts in VESTS.items():
        place(f"market{vest}")
        bay.wait("thief", "x=-9095")
        bay.use("thief")
        state("shop=1")
        press("right")
        for _ in range(vest - 6):
            press("down")
        press("enter")
        state(f"vest={vest} (?=.*armor=0 ).*applying=0")
        press("right")
        press("right")
        press("up")
        # One spare for the partial refill of Lota and for the refusal with a full Ribeira.
        stock = len(amounts) + int(vest in (6, 10))
        for n in range(1, stock + 1):
            press("enter")
            state(f"used={n} ")
        press("close")
        state("shop=0")
        to_quay()
        armor = 0
        if vest == 6:
            armor = interrupt(vest, armor, 10, stock)
        if vest == 10:
            start = begin()
            quick("police", "place hurt500")
            state("out=1")
            state(f"ready=1 (?=.*armor=0 )(?=.*used={stock} )(?=.*applying=0 ).*out=0 ")
            time.sleep(.75)
            check(not any(s["item"] for s in seen("civil", start)[-1:]), "death clears gesture", seen("civil", start)[-3:])
            print("PASS / elimination cancels the gesture and keeps the plate", flush=True)
            to_quay()
        for n, expected in enumerate(amounts):
            stock -= 1
            apply(vest, armor, expected, stock, f"colete-{vest}-gesto" if n == 0 else None)
            armor = expected
            if vest == 6 and n == 1:
                # Losing protection also interrupts. The next plate completes the damaged segment.
                armor = interrupt(vest, armor, 10, stock)
                assert armor == 40
                stock -= 1
                apply(vest, armor, 50, stock)
                armor = 50
        if vest == 10:
            press("bag")
            state("bag=1")
            press("enter")
            bay.wait("thief", "SHADYPORT_CITY notice=Protection full")
            state("vest=10 (?=.*armor=100 ).*used=1 .*applying=0")
            press("close")
            state("bag=0")
            if bay.args.capture:
                # The fracture lasts 600 ms. Take it as soon as the loss reaches the thief.
                quick("police", "place hurt20")
                state("armor=80 plates=0/1")
                bay.frame("placa-fratura")
        print(f"PASS / vest={vest}, {len(amounts)} plates, 100 protection, gesture on both screens", flush=True)
        place(f"fall{vest}")
        state("out=1")
        state("ready=1 (?=.*armor=0 ).*out=0 ")
    # Slow frames can hide the end of a gesture. Most of them must still be measured.
    check(min(len(pushes), len(endings)) >= 8, "insertion measured", [pushes, endings])
    print(f"PASS / other player: push seen in {len(pushes)} of 15 uses, empty hands in {len(endings)}", flush=True)


if __name__ == "__main__":
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", bay.args.port))
    with tempfile.TemporaryDirectory(prefix="placas-rede-", dir=bay.OUTPUT) as tmp:
        bay.folder = bay.Path(tmp)
        if bay.args.capture:
            bay.args.capture.mkdir(parents=True, exist_ok=True)
        try:
            exercise()
        except Exception:
            for role in bay.sessions:
                print(role, *[s for s in bay.tail(role) if re.search("SHADYPORT_CITY|TRADE_STATE|PLATE_WATCH|Error:|Fatal", s)][-8:], sep="\n")
            raise
        finally:
            for process in bay.sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(30)
