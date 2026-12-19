"""Leave a utility in hand for a weapon, ready and while it recharges, via player-controller input."""

import argparse
from pathlib import Path
import socket
import subprocess
import tempfile

from field_inventory import BAIA, ROOT, Probe, engine_editor
from shadyport_editor import launch_game
from shadyport_output import OUTPUT


def in_hand(probe):
    try:
        probe.run("idle")
        return True
    except AssertionError:
        return False


def exercise(probe):
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and s["view"] == 0, "inventory ready")
    probe.run("road")
    probe.run("supply 14")  # The large backpack opens the utility keys.
    probe.run("utilities")  # Binds Mist to key 3 and leaves it in hand.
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

    leave("One", 0)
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
    leave("One", 0)
    take()
    leave("Two", 1)
    print("PASS / utilitário em recarga: 1 e 2 sacam a arma", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--editor", type=Path, help="Override the Unreal Editor command-line executable")
    args = parser.parse_args()
    editor = (args.editor or engine_editor()).resolve(strict=True)
    OUTPUT.mkdir(exist_ok=True)
    with socket.socket() as reservation:
        reservation.bind(("127.0.0.1", 0))
        port = reservation.getsockname()[1]
    with tempfile.TemporaryDirectory(prefix="utility-switch-", dir=OUTPUT) as temporary:
        folder = Path(temporary)
        process = launch_game([
            str(editor), str(ROOT / "Shadyport.uproject"), BAIA, "-game", "-RenderOffscreen",
            "-NoSound", "-nosplash", "-nop4", "-NoLiveCoding", "-unattended", "-NoSteam",
            "-multiprocess", "-NoAssetRegistryCacheWrite", "-NoSaveConfig", "-NoAnalytics",
            "-NoCrashDialog", "-NoLogTimes", "-forcelogflush", "-windowed", "-ResX=1152", "-ResY=720",
            "-ExecCmds=t.MaxFPS 35", "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
            f"-ModelContextProtocolPort={port}", f"-UserDir={folder / 'user'}",
            f"-abslog={folder / 'field.log'}", f"-ShadyportBayProbe={folder / 'field.cmd'}", "-ShadyportFieldTest",
        ], cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            exercise(Probe(process, folder))
        finally:
            if process.poll() is None:
                process.terminate()
            process.wait(timeout=30)


if __name__ == "__main__":
    main()
