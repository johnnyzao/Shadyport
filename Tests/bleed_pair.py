"""Run with Tools/RunTest.py -n 2. Stagger the knocks to detect a squad wipe."""
from datetime import datetime
import re
import time
import chat
from revive_net import HOST, REMOTE, observe


def sample(name, key):
    token = f"REVIVE_NET {key} "
    chat.wait_for(name, token, 6)
    if name == HOST:
        chat.wait_for(name, f"REVIVE_STOCK {key} ", 3)
    data = (chat.run / (name + ".log")).read_text(errors="replace")
    if name == HOST and f"REVIVE_STOCK {key} host=0 remote=0" not in data:
        raise RuntimeError("Unexpected syringe at " + key)
    line = next(row for row in reversed(data.splitlines()) if token in row)
    stamp = datetime.strptime(line[1:24], "%Y.%m.%d-%H.%M.%S:%f")
    match = re.search(r"squad=1 self=(\d+,\d,\d) peer=(\d+,\d,\d) linked=0", line)
    if not match:
        raise RuntimeError(line)
    return stamp, match.groups() if name == HOST else match.groups()[::-1]


def run():
    chat.start(HOST, host=True)
    chat.start(REMOTE)
    for name in (HOST, REMOTE):
        chat.wait_for(name, "humans=2")
    chat.command(HOST, "revivenet setup")
    observe("ready", "100,0,0", "100,0,0")
    down, dead = "0,1,0", "0,0,1"
    starts = []
    for key in ("host", "remote"):
        chat.write_command(HOST, "revivenet " + key)
        stamp, states = sample(HOST, key)
        if states != (down, "100,0,0" if key == "host" else down):
            raise RuntimeError((key, states))
        starts.append(stamp)
        if key == "host":
            time.sleep(1.5)
    expected = [(down, down), (dead, down), (dead, dead)]
    phases = {HOST: -1, REMOTE: -1}
    deadline = time.monotonic() + 85
    for index in range(400):
        key = f"bleed-{index}"
        for name in phases:
            chat.write_command(name, "revivenet " + key)
        for name, previous in phases.items():
            stamp, states = sample(name, key)
            phase = expected.index(states)
            if phase != previous:
                print(name, stamp, states, flush=True)
                if phase != previous + 1:
                    raise RuntimeError("Skipped or reversed knock state")
                if phase:
                    elapsed = (stamp - starts[phase-1]).total_seconds()
                    print(name, "bleed seconds", elapsed, flush=True)
                    if not 59 <= elapsed <= 63:
                        raise RuntimeError("Unexpected elimination time")
                phases[name] = phase
        if min(phases.values()) == 2:
            print("PASS independent bleed-outs on both peers", index+1, "samples per peer")
            return
        if time.monotonic() > deadline:
            break
    raise RuntimeError("Missing bleed-out")


if __name__ == "__main__":
    chat.configure(chat.parser.parse_args(), "bleed-pair-")
    try:
        run()
    finally:
        chat.stop()
