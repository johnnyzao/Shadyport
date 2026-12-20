"""Observe the unmodified event draw and timers at a fixed simulation step."""
from pathlib import Path
import re
import tempfile
import time

import baia_aberta as bay
import heist_network as h

h.bay = bay
HOST = "civil"
PATTERN = re.compile(r"HEIST_CYCLE phase=(\w+) event=(-?\d+) time=([\d.]+) deadline=([\d.]+) lot=(-?\d+)")


def run():
    # Keep the simulated time step below the world delta clamp. No forced event or admin RPC.
    h.start_checked(HOST, "/Game/Shadyport/Maps/PortoGaia?listen?Profile=2", f"-port={bay.args.port}",
                    "-MULTIHOME=127.0.0.1", "-HeistCycleTest", "-UseFixedTimeStep", "-FPS=5",
                    "-multiprocess", "-NoSaveConfig", "-NoAssetRegistryCacheWrite", max_fps=0)
    bay.wait(HOST, "job=2 players=1 ", 240)
    completed = set()
    previous = None
    expected = "warn"
    stop = time.monotonic()+1200
    with (bay.folder / f"{HOST}.log").open(encoding="utf8", errors="replace") as stream:
        while time.monotonic() < stop:
            h.check(bay.sessions[HOST].poll() is None, "host exited")
            for line in stream:
                match = PATTERN.search(line)
                if not match:
                    continue
                print(match[0], flush=True)
                phase, number, clock, deadline, lot = match.groups()
                event, now, due = int(number), float(clock), float(deadline)
                h.check(phase == expected and 0 <= event < 5, "phase", line)
                if phase == "warn":
                    current = event
                    h.check(abs(due-now-60) < .01, "warning", line)
                    target = due
                    expected = "start"
                elif phase == "start":
                    h.check(event == current and abs(now-target) < .6, "transition", line)
                    h.check(previous is None or 719.5 <= now-previous <= 901, "gap", previous, line)
                    h.check(abs(due-now-(180 if event==1 else 600)) < .01, "duration", line)
                    if event in (3,4):
                        h.check(int(lot)>0, "missing event stock", line)
                    previous, target, expected = now, due, "finish"
                else:
                    h.check(event == current and abs(now-target) < .6, "end", line)
                    completed.add(event)
                    if len(completed)==5:
                        print("PASS five natural cycles", sorted(completed), now)
                        return
                    expected = "warn"
            time.sleep(.25)
    raise TimeoutError(("events completed", completed))


if __name__ == "__main__":
    bay.folder = Path(tempfile.mkdtemp(prefix="cycles-", dir=bay.OUTPUT / "loot-bahia"))
    print(bay.folder, flush=True)
    try:
        run()
    finally:
        for proc in bay.sessions.values():
            if proc.poll() is None:
                proc.terminate()
            proc.wait(30)
