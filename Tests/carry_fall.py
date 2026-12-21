"""Exercise the KA-47 carry during an actual fall, landing and shoulder change in TestZone.

python Tools/RunTest.py -n 1 -- Tests/carry_fall.py --output output/my-fall
The same capture can be passed to skin.py for the full surface check.
"""
import argparse
import os
from pathlib import Path
import socket
import struct
import subprocess
import sys
import tempfile
import time

from field_inventory import ROOT, TESTZONE, Probe, engine_editor
from shadyport_output import capture_directory


def fall(probe, shoulder, jump):
    # The Baia road probe places the player above lower ground in TestZone.
    # This is intentional here. A flat equipment-switch test must not use it.
    if jump:
        probe.key("SpaceBar", True)
        try:
            state = probe.until(lambda s: s["vz"] > 0, "jump did not start")
        finally:
            released = probe.key("SpaceBar", False)
    else:
        state = probe.run("road")
    if state["design"] != 4:
        raise AssertionError(("KA-47 expected", state))
    # A busy editor can already be descending when it acknowledges key-up.
    # Use that observed velocity before waiting for a later probe.
    falling = released if jump else state
    if falling["vz"] >= -100:
        falling = probe.until(lambda s: s["vz"] < -100, "fall did not start", seconds=8)
    probe.until(lambda s: s["vz"] == 0, "landing", seconds=12)
    time.sleep(.45)
    print(shoulder, "fall and landing", falling["vz"], flush=True)


def wait_skin(folder, process, frames):
    # Measure progress by bytes written, since fixed-step runs can be far
    # slower than wall time. Each frame includes all vertices and bones.
    topology = (folder / "skin_topology.txt").read_text().splitlines()
    size = 40 + 12 * sum(line.startswith("v ") for line in topology) + 48 * int(topology[0].split()[1])
    path = folder / "skin.bin"
    target = path.stat().st_size + frames * size
    deadline = time.monotonic() + 120
    while path.stat().st_size < target:
        if process.poll() is not None or time.monotonic() >= deadline:
            raise RuntimeError("Skin capture stalled")
        time.sleep(.05)


def check_models(folder, side):
    counts = {"switch": 0, "switch_l": 0}
    with (folder / "skin.bin").open("rb") as stream:
        while header := stream.read(32):
            case, design, _, _, size = struct.unpack("<16s4f", header)
            names = [stream.read(72)[:32].rstrip(b"\0") for _ in range(int(size))]
            for width in (12, 48):
                stream.seek(width * int(struct.unpack("<f", stream.read(4))[0]), 1)
            if design == 4 and b"SM_KA47" in names:
                counts[case.rstrip(b"\0").decode()] += 1
        if stream.tell() != (folder / "skin.bin").stat().st_size:
            raise ValueError("Incomplete frame")
    print("Visible KA-47 frames", counts, flush=True)
    expected = {"right": ["switch"], "left": ["switch_l"], "both": list(counts)}
    if min(counts[key] for key in expected[side]) < 4:
        raise AssertionError("Missing shoulder coverage")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=capture_directory, required=True)
    parser.add_argument("--project", type=Path, default=ROOT / "Shadyport.uproject")
    parser.add_argument("--control", action="store_true", help="Run the default A carry")
    parser.add_argument("--jump", action="store_true", help="Jump over the TestZone floor instead of the road drop")
    parser.add_argument("--fixed-step", action="store_true", help="Sample at 1/60 s even when rendering is slow")
    parser.add_argument("--handoff", action="store_true", help="Switch shoulders twice on flat ground at 60 Hz")
    parser.add_argument("--side", choices=["right", "left", "both"], default="both")
    args = parser.parse_args()
    if args.handoff:
        if args.jump or args.side != "both":
            parser.error("--handoff requires both shoulders and no jump")
        args.fixed_step = True
    if not os.environ.get("SHADYPORT_IN_QUEUE"):
        return subprocess.call([sys.executable, "-B", ROOT / "Tools/RunTest.py", "-n", "1", "--",
                                __file__, *sys.argv[1:]])
    folder = args.output
    folder.mkdir(parents=True, exist_ok=False)
    with socket.socket() as reservation:
        reservation.bind(("127.0.0.1", 0))
        port = reservation.getsockname()[1]
    with tempfile.TemporaryDirectory(dir=folder) as user:
        process = subprocess.Popen([
            engine_editor(), args.project.resolve(strict=True), TESTZONE, "-game", "-RenderOffscreen",
            f"-SwitchSkin={folder}", "-PoseFullSkin", *([] if args.control else ["-CarryLayers"]),
            f"-ini:GameUserSettings:[Shadyport.MatchSettings]:ShoulderSide={int(args.side == 'left')}",
            "-NoSound", "-nosplash", "-nop4", "-NoLiveCoding", "-unattended", "-NoSteam",
            "-multiprocess", "-NoAssetRegistryCacheWrite", "-NoSaveConfig", "-NoAnalytics",
            "-NoCrashDialog", "-NoLogTimes", "-forcelogflush", "-windowed", "-ResX=1152", "-ResY=720",
            *(["-UseFixedTimeStep", "-FPS=60", "-ExecCmds=t.MaxFPS 60"] if args.fixed_step
              else ["-ExecCmds=t.MaxFPS 35"]),
            "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
            f"-ModelContextProtocolPort={port}", f"-UserDir={user}", f"-abslog={folder / 'field.log'}",
            f"-ShadyportBayProbe={folder / 'field.cmd'}", "-ShadyportFieldTest",
        ], cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            probe = Probe(process, folder)
            probe.run("state", timeout=240)
            probe.until(lambda s: s["ready"] and s["view"] == 0, "inventory ready")
            if args.handoff:
                probe.until(lambda s: s["design"] == 4, "KA-47 missing")
                wait_skin(folder, process, 60)
                for _ in range(2):
                    probe.tap("N")
                    wait_skin(folder, process, 48)
            else:
                if args.jump:
                    time.sleep(.6)
                fall(probe, "left" if args.side == "left" else "right", args.jump)
                if args.side == "both":
                    probe.tap("N")
                    time.sleep(.5)
                    fall(probe, "left", args.jump)
        finally:
            if process.poll() is None:
                process.terminate()
            process.wait(timeout=30)
    check_models(folder, args.side)
    angles = subprocess.call([sys.executable, "-B", ROOT / "Tests/amplitudes.py", folder])
    if args.handoff:
        grip = subprocess.call([sys.executable, "-B", ROOT / "Tests/carry_handoff.py", folder])
        return grip or angles
    return angles


if __name__ == "__main__":
    sys.exit(main())
