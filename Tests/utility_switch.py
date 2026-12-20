"""Leave a utility in hand for a weapon, ready and while it recharges, via player-controller input."""

import argparse
from pathlib import Path
import socket
import subprocess
import tempfile

from field_inventory import BAIA, YARD, ROOT, Probe, engine_editor
from shadyport_editor import launch_game
from shadyport_output import OUTPUT, capture_directory


def in_hand(probe):
    try:
        probe.run("idle")
        return True
    except AssertionError:
        return False


def exercise(probe, primary=0):
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and s["view"] == 0, "inventory ready")
    if primary == 6:
        # The road probe uses Baia coordinates. Stay on the Patio spawn floor.
        probe.until(lambda s: s["vz"] == 0 and not s["sliding"], "grounded in Patio")
    else:
        probe.run("road")
    probe.run("supply 14")  # The large backpack opens the utility keys.
    # Bind the actual Mist card. The old "utilities" fixture needs seven
    # utility cards and fails on a yard kit with retired models removed.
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
        print("Basalt -> Mist via Three", flush=True)
    else:
        take()
    leave("One", primary)
    take()
    leave("Two", 1)
    print("PASS / utilitário pronto: 1 e 2 sacam a arma", flush=True)

    take()
    for _ in range(20):
        probe.tap("left")
        try:
            probe.run("thrown")
            break
        except AssertionError:
            pass
    else:
        raise AssertionError("Mist was not thrown")
    take()
    probe.tap("left")
    assert in_hand(probe), "a recharging utility must not be thrown"
    leave("One", primary)
    take()
    leave("Two", 1)
    print("PASS / utilitário em recarga: 1 e 2 sacam a arma", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--carry-layers", action="store_true", help="Exercise the B variant in Patio")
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
            str(editor), str(args.project.resolve(strict=True)), YARD if args.carry_layers else BAIA, "-game", "-RenderOffscreen",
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
            exercise(Probe(process, folder), 6 if args.carry_layers else 0)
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
