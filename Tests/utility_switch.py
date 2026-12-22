"""Switch weapons and throw consecutive smokes through player-controller input."""

import argparse
from pathlib import Path
import socket
import subprocess
import tempfile
import time

from field_inventory import BAY, TESTZONE, ROOT, Probe, engine_editor
from shadyport_editor import launch_game
from shadyport_output import OUTPUT, capture_directory


def in_hand(probe):
    try:
        probe.run("idle")
        return True
    except AssertionError:
        return False


def exercise(probe, primary=4):
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and s["view"] == 0, "inventory ready")
    # Use the actual spawn. The retired road fixture can put the player below the city.
    probe.until(lambda s: s["vz"] == 0, "grounded at spawn", 20)
    probe.run("grenadekit testzone" if primary == 6 else "grenadekit city")
    probe.run("supply 21")  # The large backpack opens the utility keys.
    inventory = probe.tap("B")
    assert inventory["view"] == 1 and inventory["grenade"], inventory
    bound = probe.press("pack", inventory["grenade_cell"], "Three")
    assert bound["hot3"] == inventory["grenade"], bound
    assert probe.tap("Escape")["view"] == 0  # With the inventory open the number keys bind shortcuts.

    def leave(key, design):
        assert in_hand(probe), "utility in hand"
        probe.tap(key)
        state = probe.until(lambda s: s["design"] == design, f"weapon of key {key}")
        assert not in_hand(probe), (key, state)
        ammo = state["ammo"]
        probe.key("left", True)
        try:
            probe.until(lambda s: s["ammo"] < ammo, f"key {key} draws a weapon that fires")
        finally:
            probe.key("left", False)

    def take():
        for _ in range(20):
            if in_hand(probe):
                return
            probe.tap("Three")
        raise AssertionError("Mist did not come to the hand")

    if primary == 6:
        # Closing the inventory may clear the selection. Equip the actual drum
        # weapon before testing the shortcut, independent of the default kit.
        state = probe.run("arm 6 6 0")
        assert state["design"] == primary and not in_hand(probe), state
        take()
        assert in_hand(probe)
        print("GR-12 -> Mist via Three", flush=True)
    else:
        take()
    leave("One", primary)
    take()
    leave("Two", 1)
    print("PASS / utility ready: 1 and 2 draw the weapon", flush=True)

    for remaining in range(4 if primary == 6 else 1, -1, -1):
        take()
        deadline = time.monotonic() + 3
        while in_hand(probe) and time.monotonic() < deadline:
            probe.tap("left")
        probe.run("thrown")
        assert bool(probe.run("state")["hot3"]) == bool(remaining)
        if remaining:
            probe.run(f"grenadenext {remaining}")
            first = time.monotonic()
    elapsed = time.monotonic() - first
    assert elapsed < 5, elapsed
    print(f"PASS / consecutive smokes in {elapsed:.2f}s without a countdown", flush=True)
    probe.tap("Three")
    assert not in_hand(probe)
    assert not probe.tap("B")["grenade"]
    print("PASS / smoke esgotada, atalho limpo", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--carry-layers", action="store_true", help="Exercise the B variant in TestZone")
    parser.add_argument("--project", type=Path, default=ROOT / "Shadyport.uproject")
    parser.add_argument("--skin", type=capture_directory, help="Record every vertex during the real input sequence")
    parser.add_argument("--output", type=capture_directory, help="Keep the Unreal log under output/")
    parser.add_argument("--editor", type=Path, help="Override the Unreal Editor command-line executable")
    args = parser.parse_args()
    if args.skin:
        args.skin.mkdir(parents=True, exist_ok=False)
    editor = (args.editor or engine_editor()).resolve(strict=True)
    OUTPUT.mkdir(exist_ok=True)
    with socket.socket() as reservation:
        reservation.bind(("127.0.0.1", 0))
        port = reservation.getsockname()[1]
    with tempfile.TemporaryDirectory(prefix="utility-switch-", dir=OUTPUT) as temporary:
        folder = Path(temporary)
        process = launch_game([
            str(editor), str(args.project.resolve(strict=True)), TESTZONE if args.carry_layers else BAY, "-game", "-RenderOffscreen",
            *([f"-SwitchSkin={args.skin}", "-PoseFullSkin"] if args.skin else []),
            *(["-CarryLayers"] if args.carry_layers else []),
            "-NoSound", "-nosplash", "-nop4", "-NoLiveCoding", "-unattended", "-NoSteam",
            "-multiprocess", "-NoAssetRegistryCacheWrite", "-NoSaveConfig", "-NoAnalytics",
            "-NoCrashDialog", "-NoLogTimes", "-forcelogflush", "-windowed", "-ResX=1152", "-ResY=720",
            "-ExecCmds=t.MaxFPS 35", "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
            f"-ModelContextProtocolPort={port}", f"-UserDir={folder / 'user'}",
            f"-abslog={folder / 'field.log'}", f"-ShadyportBayProbe={folder / 'field.cmd'}", "-ShadyportFieldTest",
        ], cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            exercise(Probe(process, folder), 6 if args.carry_layers else 4)
        finally:
            if process.poll() is None:
                process.terminate()
            process.wait(timeout=30)
            if args.output and (folder / "field.log").is_file():
                import shutil
                args.output.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(folder / "field.log", args.output / (folder.name + ".log"))


if __name__ == "__main__":
    main()
