"""Legacy vault rules only. python Tools/Testar.py -n 1 -- python -B Tests/heist_testzone.py --development"""
import itertools
import re
import tempfile
from pathlib import Path


def check(condition, *details):
    if not condition:
        raise AssertionError(details)


def exercise(action, player, revision):
    def step(op, choice=0, *, card=0, wanted=0, seal=0, code=0, solved=0, bag=0):
        state = action(op, choice)
        expected = dict(ready=1, lab=0, acted=1, card=card, wanted=wanted,
                        seal=seal, solved=solved, locked=1-bag, bag=bag, me=player,
                        owner=player if bag else -1, rev=revision+bag)
        if code is not None:
            expected["code"] = code
        for key, value in expected.items():
            check(int(state[key]) == value, op, key, value, state)
        remaining = float(state["timeout"])
        check((0 < remaining <= 90) if seal and not bag else remaining == 0, op, state)
        return int(state["code"])

    step("vault")  # no keycard
    step("card", card=1, wanted=1)
    step("vault", card=1, wanted=1, seal=1)
    cipher = step("vault", card=1, wanted=1, seal=1, code=None)
    check(re.fullmatch("[123]{3}", str(cipher)), "invalid cipher", cipher)
    first, second, third = map(int, str(cipher)[::-1])
    for symbol, progress in ((first, 1), (second % 3 + 1, 0), (first, 1), (second, 2)):
        step("vault", symbol, card=1, wanted=1, seal=1, code=cipher, solved=progress)
    step("vault", third, wanted=1, seal=1, bag=1)
    step("vault", wanted=1, seal=1, bag=1)  # no second pickup
    print("PASS TestZone VaultPractice: card, seal, wrong symbol, retry, single bag", flush=True)


def main():
    import baia_aberta as bay

    check(bay.args.development and not bay.args.executable and not bay.args.capture, "use --development")
    root = bay.OUTPUT / "loot-bahia" / "L57"
    root.mkdir(parents=True, exist_ok=True)
    bay.folder = Path(tempfile.mkdtemp(dir=root, prefix="testzone-"))
    print(bay.folder, flush=True)
    who = "testzone"
    sequence = itertools.count(1)

    def action(op, choice):
        seq = next(sequence)
        bay.send(who, f"testzonevault {seq} {op} {choice}")
        line = bay.wait(who, f"SHADYPORT_TESTZONE_VAULT seq={seq} op={op} choice={choice} .* end=1", 8)
        return dict(re.findall(r"(\w+)=(\S+)", line))

    import heist_network as h
    h.bay = bay
    h.start_checked(who, "/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=0?VaultPractice",
              "-HeistTest", "-multiprocess", "-NoSaveConfig", "-NoAssetRegistryCacheWrite")
    process = bay.sessions[who]
    try:
        line = bay.wait(who, r"SHADYPORT_TESTZONE_STATE map=TestZone city=1 mode=0 me=\d+ profile=0 .* humans=1 .* ms=\d{4,} ", 120)
        start = dict(re.findall(r"(\w+)=(\S+)", line))
        check(start["owner"] == "-1" and start["out"] == "-1", start)
        exercise(action, int(start["me"]), int(start["rev"]))
        bay.send(who, "quit now")
        check(process.wait(30) == 0, "unclean exit", bay.folder)
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(25)


if __name__ == "__main__":
    main()
