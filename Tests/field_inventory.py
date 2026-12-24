"""Plays the field inventory in the Unreal Bay via player-controller input."""

import argparse
import os
from pathlib import Path
from shadyport_editor import launch_game
import re
import shutil
import socket
import subprocess
import tempfile
import time
import winreg

from shadyport_output import OUTPUT, capture_directory
import journey_profile


ROOT = Path(__file__).resolve().parents[1]
# The boot scenario needs a garage vehicle in the city.
BAY = "/Game/Shadyport/Maps/PortoGaia?Profile=0?Garagem=11"
TESTZONE = "/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit"
PROBE_LINE = "SHADYPORT_FIELD_PROBE "
PILLS = 21  # ShadyportTrade::Pills. Slots 11, 12, 14, 15 and 16 are retired.


def engine_editor():
    root = os.environ.get("UE_ROOT")
    if not root:
        with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\EpicGames\Unreal Engine\5.9") as key:
            root = winreg.QueryValueEx(key, "InstalledDirectory")[0]
    return Path(root) / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"


class Probe:
    def __init__(self, process, directory):
        self.process = process
        self.command_file = directory / "field.cmd"
        self.log_file = directory / "field.log"
        self.sequence = 0

    def tail(self):
        if not self.log_file.exists():
            return ""
        with self.log_file.open("rb") as stream:
            stream.seek(max(0, self.log_file.stat().st_size - 48000))
            return stream.read().decode("utf8", errors="replace")

    def send(self, command):
        pending = self.command_file.with_suffix(".next")
        pending.write_text(command, encoding="utf8")
        deadline = time.monotonic() + 2
        while True:
            try:
                pending.replace(self.command_file)
                return
            except PermissionError:
                if time.monotonic() >= deadline:
                    raise
                time.sleep(.025)

    def run(self, action, timeout=10):
        self.sequence += 1
        self.send(f"field {self.sequence} {action}")
        tag = f"{PROBE_LINE}seq={self.sequence} "
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            if self.process.poll() is not None:
                raise RuntimeError(f"Unreal exited {self.process.returncode} during {action}")
            line = next((line for line in reversed(self.tail().splitlines()) if tag in line), "")
            if line:
                result = {key: int(value) for key, value in re.findall(r"([a-z0-9_]+)=(-?\d+)", line)}
                if not result["ok"]:
                    raise AssertionError((action, result))
                return result
            time.sleep(.05)
        raise TimeoutError(action)

    def until(self, condition, message, seconds=4):
        deadline = time.monotonic() + seconds
        state = self.run("state")
        while not condition(state):
            if time.monotonic() >= deadline:
                raise AssertionError((message, state))
            state = self.run("state")
        return state

    def key(self, key, held):
        return self.run(f"key {key} {'on' if held else 'off'}")

    def tap(self, key):
        self.key(key, True)
        return self.key(key, False)

    def point(self, zone, cell):
        return self.run(f"point {zone} {cell}")

    def drag(self, old_zone, old_cell, new_zone, new_cell):
        self.run(f"pointer {old_zone} {old_cell} on")
        highlighted = self.point(new_zone, new_cell)
        return highlighted, self.run(f"pointer {new_zone} {new_cell} off")

    def click(self, zone, cell):
        self.run(f"pointer {zone} {cell} on")
        return self.run(f"pointer {zone} {cell} off")

    def press(self, zone, cell, key):
        return self.run(f"press {zone} {cell} {key}")

    def screenshot(self, folder, name, slate=False):
        if not folder:
            return
        source = self.command_file.with_suffix(".cmd.png")
        source.unlink(missing_ok=True)
        self.send(f"{'shotui' if slate else 'shot'} {name}")
        deadline = time.monotonic() + 10
        while time.monotonic() < deadline:
            try:
                if source.exists() and source.read_bytes()[-8:-4] == b"IEND":
                    shutil.copyfile(source, folder / f"{name}.png")
                    return
            except PermissionError:
                pass  # Unreal is still writing it.
            time.sleep(.05)
        raise TimeoutError(f"screenshot {name}")


def exercise(probe, capture):
    probe.run("state", timeout=180)
    probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
    probe.run("vest")
    print("PASS / vest keeps the worn plate", flush=True)
    probe.run("road")
    for key in ("E", "K"):
        assert probe.tap(key)["view"] == 0, key
    probe.tap("Escape")  # K opens the administrator menu in a local match.
    probe.run("bind O")
    assert probe.tap("B")["view"] == 0
    assert probe.tap("O")["view"] == 1
    assert probe.tap("O")["view"] == 0
    probe.run("bind B")
    probe.key("W", True)
    probe.key("shift", True)
    probe.until(lambda state: state["w"] and state["shift"] and state["pawn_speed"] > 560, "sprinting")
    state = probe.tap("B")
    assert state["view"] == 1 and state["cursor"] and state["w"] and state["shift"], state
    probe.until(lambda state: state["pawn_speed"] > 560, "sprint while inventory is open")
    state = probe.tap("Escape")
    assert state["view"] == 0 and not state["cursor"] and state["w"] and state["shift"], state
    assert state["pawn_speed"] > 560, state
    probe.key("W", False)
    state = probe.key("shift", False)
    ammo = state["ammo"]
    assert ammo > 0, state
    probe.key("left", True)
    probe.until(lambda state: state["ammo"] < ammo, "first click after inventory fires the weapon")
    probe.key("left", False)
    print("PASS / run, non-modal inventory and immediate click", flush=True)

    probe.run("arm 2 -1 48")  # The kit has no spare weapon: take a R-880 and go back to the KA-47.
    probe.run("arm 4 -1 120")
    state = probe.tap("B")
    weapon, old_primary = state["weapon"], state["primary"]
    assert state["view"] == 1 and weapon > 0 and old_primary > 0, state
    hover, state = probe.drag("pack", state["weapon_cell"], "equipment", 0)
    assert hover["dragged"] == weapon and hover["can_drop"], hover
    assert state["primary"] == weapon and state["design"] == 2, state
    assert state["pack"] == hover["pack"], state
    # The starter backpack unlocks two keys: the third shows an X and takes nothing.
    try:
        probe.point("hotbar", 2)
        raise AssertionError("hotbar key 3 should be locked with the starter backpack")
    except AssertionError as error:
        if "should be locked" in str(error):
            raise
    probe.screenshot(capture, "Jogador")
    state = probe.tap("Escape")
    assert state["view"] == 0 and state["hot3"] == 0, state
    print("PASS / weapon swap, drag assignment and closed Hotbar", flush=True)

    probe.run("house")
    assert probe.tap("B")["view"] == 1
    assert probe.tap("B")["view"] == 0
    state = probe.tap("E")
    assert state["view"] == 2 and state["external"] >= 15, state
    wide, original_cell = state["source_wide"], state["source_cell"]
    assert wide > 0 and (state["wide_w"], state["wide_h"]) == (2, 1), state
    fit, pack_count, source_count = state["pack_fit"], state["pack"], state["external"]
    assert fit >= 0, state
    probe.screenshot(capture, "Saque")
    for cell in (23, 0):
        hover, state = probe.drag("external", original_cell, "pack", cell)
        assert hover["dragged"] == wide and not hover["can_drop"], hover
        assert state["source_wide"] == wide and not state["pack_wide"], state
        assert (state["pack"], state["external"]) == (pack_count, source_count), state
    hover, state = probe.drag("external", original_cell, "pack", fit)
    assert hover["dragged"] == wide and hover["can_drop"], hover
    assert state["pack_wide"] == wide and state["pack_cell"] == fit and not state["source_wide"], state
    assert (state["pack"], state["external"]) == (pack_count + 1, source_count - 1), state
    assert state["pills"] > 0, state
    # Inventory study 01: a single click moves the object to the other side.
    state = probe.click("external", state["pills_cell"])
    assert (state["pack"], state["external"]) == (pack_count + 2, source_count - 2), state
    assert state["selected"] == 0, state
    probe.tap("Escape")
    print("PASS / E opens loot, 2×1 limits and collisions, drag and simple click picks up", flush=True)

    # The default E would close the open trunk instead of entering, so give the car its own key here.
    probe.run("carkey F")
    probe.run("carfront")
    assert probe.tap("E")["view"] == 0
    assert not probe.run("car")["boot_open"]
    state = probe.tap("X")
    assert state["view"] == 0 and not state["boot_open"], state
    state = probe.tap("E")
    assert state["view"] == 3 and state["boot_open"], state
    state = probe.tap("E")
    assert state["view"] == 0 and not state["boot_open"], state
    state = probe.tap("E")
    assert state["view"] == 3 and state["boot_open"] and not state["ride"], state
    state = probe.tap("F")
    assert state["ride"] and state["driver"] and state["view"] == 3, state
    probe.key("W", True)
    state = probe.until(lambda state: state["car_speed"] > 100, "car is moving")
    assert state["view"] == 3 and state["w"] and state["car_speed"] > 100, state
    from_cell, boot_cell = state["pack_cell"], state["source_fit"]
    assert state["pack_wide"] == wide and boot_cell >= 0, state
    hover, state = probe.drag("pack", from_cell, "external", boot_cell)
    assert hover["can_drop"] and hover["dragged"] == wide, hover
    assert state["source_wide"] == wide and state["source_cell"] == boot_cell and not state["pack_wide"], state
    assert state["w"] and state["car_speed"] > 100, state
    probe.screenshot(capture, "Bagageira")
    _, state = probe.drag("external", boot_cell, "pack", from_cell)
    assert state["pack_wide"] == wide and state["pack_cell"] == from_cell and not state["source_wide"], state
    state = probe.tap("Escape")
    assert state["view"] == 0 and state["w"] and state["car_speed"] > 100, state
    probe.key("W", False)
    state = probe.tap("E")
    assert state["view"] == 0 and state["ride"], state
    probe.run("carkey E")
    print("PASS / E only opens at the rear, loading and unloading with the car moving", flush=True)


def exercise_consumables(probe, capture):
    """Use real inventory inputs. Only the starting supplies, health and vehicle are fixtures."""
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and not s["view"], "inventory ready")
    probe.run("road")
    probe.run("health 100")
    probe.tap("One")  # Draw the primary before checking fire during the dose.
    time.sleep(.6)

    def select(kind):
        probe.run(f"supply {kind}")
        state = probe.tap("B")
        assert state["view"] == 1 and state["stock"] == 1 and state["supply"], state
        chosen = probe.click("pack", state["cell"])
        assert chosen["selected"] == state["supply"], chosen
        return chosen["selected"]

    def zoom():
        probe.key("right", True)
        try:
            state = probe.until(lambda s: s["zoom"] >= 95, "zoom after use")
            assert not any(state[k] for k in ("gesture", "applying", "meshes")), state
        finally:
            probe.key("right", False)

    def finish(kind, state):
        state = probe.until(lambda s: s["meshes"] == 1, "visible supply")
        assert state["gesture"] == state["applying"] == kind and state["meshes"] == 1, state
        if capture and not state["view"]:
            time.sleep(.35)
            probe.screenshot(capture, f"orbit-{kind}")
        state = probe.until(lambda s: not s["applying"] and not s["meshes"], "end of use", 9)
        assert not any(state[k] for k in ("stock", "gesture", "hot3", "supply", "selected")), state
        if state["view"]:
            probe.tap("Escape")
        zoom()
        print(f"PASS / supply {kind}, stock, cleanup and zoom", flush=True)
        return state

    select(19)
    probe.tap("Three")
    probe.tap("Escape")
    try:
        probe.key("W", True)
        probe.key("LeftShift", True)
        probe.until(lambda s: s["pawn_speed"] >= 600, "sprint before plate")
        probe.key("LeftControl", True)
        probe.until(lambda s: s["crouched"], "crouch before plate")
        plate = probe.key("Three", True)
        probe.key("Three", False)
        assert plate["crouched"] and plate["applying"] == 19, plate
        probe.key("LeftControl", False)
        probe.until(lambda s: not s["crouched"] and s["applying"] == 19, "plate after crouch")
    finally:
        probe.key("LeftControl", False)
        probe.key("LeftShift", False)
        probe.key("W", False)
    assert finish(19, plate)["armor"] == 25

    select(PILLS)
    full = probe.tap("Enter")
    assert not full["applying"] and full["stock"] == 1 and full["hp"] == 100, full
    assert not full["view"], full
    probe.run("health 60")
    state = probe.tap("B")
    probe.click("pack", state["cell"])
    active = probe.tap("Enter")
    assert active["gesture"] == PILLS, active
    probe.run("health 55")
    stopped = probe.until(lambda s: not s["applying"] and not s["meshes"], "cancel after damage")
    assert stopped["hp"] < active["hp"] and stopped["stock"] == 1, stopped
    zoom()
    state = probe.tap("B")
    probe.click("pack", state["cell"])
    probe.run("health 25")
    probe.tap("Three")
    probe.tap("Escape")
    probe.key("SpaceBar", True)
    start = probe.key("Three", True)
    probe.key("SpaceBar", False)
    probe.key("Three", False)
    assert start["vz"] and start["applying"] == PILLS, start
    interrupt_dose(probe, start, capture, "Pills")
    time.sleep(.6)
    start = probe.tap("Three")
    assert start["applying"] == PILLS, start
    finish(PILLS, start)
    exercise_healing(probe, start["hp"])

    probe.run("fieldbox")
    box = probe.tap("E")
    assert box["view"] == 2 and box["pills"], box
    taken = probe.click("external", box["pills_cell"])
    assert taken["pack"] == box["pack"] + 1 and not taken["stock"], taken
    probe.tap("Escape")
    bag = probe.tap("B")
    assert bag["supply"] == box["pills"], bag
    probe.click("pack", bag["cell"])
    probe.run("health 20")
    loot = probe.tap("Enter")
    finish(PILLS, loot)
    exercise_healing(probe, loot["hp"])

    select(17)
    probe.run("health 20")
    assert finish(17, probe.tap("Enter"))["hp"] == 100
    select(18)
    assert finish(18, probe.tap("Enter"))["cocaine"]
    probe.run("repairkitcar")
    # The repair kit only works from the hotbar.
    select(13)
    probe.tap("Three")
    probe.tap("Escape")
    assert finish(13, probe.tap("Three"))["integrity"] == 100

    exercise_dose_bar(probe, capture)


def interrupt_dose(probe, start, capture, name):
    probe.until(lambda s: s["meshes"] and s["applying"], "visible item before firing")
    probe.key("left", True)
    try:
        if name == "Medkit":
            stopped = probe.run("dosecheck 1")
        else:
            stopped = probe.until(lambda s: s["ammo"] < start["ammo"] and not s["applying"], "fire cancels use")
        probe.screenshot(capture, f"{name}-Interrupted")
    finally:
        probe.key("left", False)
    assert stopped["ammo"] < start["ammo"] and not stopped["applying"], stopped
    assert stopped["hot3"] == start["hot3"] and stopped["hot3"], stopped
    probe.until(lambda s: not s["gesture"] and not s["meshes"], "item removed from hand")


def exercise_slot_feedback(probe, capture):
    """Reject an incompatible mount, accept a shortcut and clear feedback on close."""
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and not s["view"], "inventory ready")
    probe.run(f"supply {PILLS}")
    opened = probe.tap("B")
    item, cell = opened["supply"], opened["cell"]
    assert item and cell >= 0 and opened["view"] == 1, opened
    hover, refused = probe.drag("pack", cell, "equipment", 0)
    assert not hover["can_drop"] and refused["refused"] == item, refused
    assert refused["supply"] == item and refused["cell"] == cell, refused
    probe.screenshot(capture, "Refused")
    probe.point("pack", cell)
    accepted = probe.key("Three", True)
    assert accepted["accepted"] == accepted["hot3"] == item and not accepted["refused"], accepted
    probe.screenshot(capture, "Accepted")
    probe.key("Three", False)
    assert not probe.tap("Escape")["view"]
    reopened = probe.tap("B")
    assert not reopened["accepted"] and not reopened["refused"] and reopened["hot3"] == item, reopened
    probe.screenshot(capture, "Reopened")
    print("PASS / slot feedback: refused drag, accepted key and clean reopen", flush=True)


def exercise_hands(probe):
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and not s["view"], "inventory ready")
    time.sleep(1)
    probe.run("hands")
    print("PASS / one action at a time: supply, grenade, weapon and reload", flush=True)


def exercise_dose_bar(probe, capture):
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and not s["view"], "inventory ready")
    time.sleep(1)
    probe.run("dosebar 0")
    assert probe.tap("Three")["applying"] == PILLS
    probe.until(lambda s: not s["applying"], "shortcut replacement", 6)
    probe.run("dosebar 1")
    probe.screenshot(capture, "Pills-Recovery")
    probe.run("health 10")
    probe.run("dosebar 2")
    probe.run("arm 4 30 0")
    time.sleep(.65)
    pills = probe.tap("Three")
    assert pills["applying"] == PILLS, pills
    interrupt_dose(probe, pills, capture, "Pills")
    time.sleep(.7)
    probe.run("dosecheck 0")
    kit = probe.tap("Three")
    assert kit["applying"] == 17, kit
    interrupt_dose(probe, kit, capture, "Medkit")
    time.sleep(.65)
    again = probe.tap("Three")
    assert again["applying"] == 17 and again["hot3"] == kit["hot3"], again
    print("PASS / independent waits, medkit interrupted by fire, retained and reusable", flush=True)
    print("PASS / silent refusals, spare stack, shortcut countdown and damage reset", flush=True)


def exercise_supply_keys(probe):
    """One press of a hotbar key starts each supply, without a click."""
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and not s["view"], "inventory ready")
    probe.run("road")
    for kind in (19, PILLS, 17, 18):
        probe.run("health 40")
        probe.run(f"supply {kind}")
        state = probe.tap("B")
        probe.click("pack", state["cell"])
        assert probe.tap("Three")["hot3"] == state["supply"], state
        assert not probe.tap("Escape")["view"]
        used = probe.key("Three", True)
        probe.key("Three", False)
        assert used["applying"] == used["gesture"] == kind, used
        done = probe.until(lambda s: not s["applying"], "end of use", 9)
        assert not any(done[k] for k in ("stock", "gesture", "hot3")), done
        print(f"PASS / one key press, supply {kind}", flush=True)


def exercise_container_hotbar(probe):
    """Bind hotbar keys while a loot box or a car boot is open."""
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and s["view"] == 0, "inventory ready")
    probe.run("largepack")
    probe.run("grenadekit city")
    probe.run("arm 2 -1 48")  # The kit has no spare weapon: keep a R-880 in the backpack.
    probe.run("arm 4 -1 120")
    probe.run("carkey F")  # Keep vehicle entry separate from the boot interaction.
    for place, view in (("house", 2), ("car", 3)):
        probe.run(place)
        state = probe.tap("E")
        assert state["view"] == view and state["grenade"] and not state["hot5"], state
        grenade = state["grenade"]
        # From the backpack.
        hover, state = probe.drag("pack", state["grenade_cell"], "hotbar", 4)
        assert hover["dragged"] == grenade and hover["can_drop"], hover
        assert state["hot5"] == grenade and state["grenade"] != grenade, state
        # A weapon that is not equipped stays refused.
        hover, state = probe.drag("pack", state["weapon_cell"], "hotbar", 2)
        assert hover["dragged"] and not hover["can_drop"] and not state["hot3"], (hover, state)
        # Removed with the right button, then bound again with the key under the pointer.
        state = probe.press("hotbar", 4, "right")
        assert not state["hot5"] and state["grenade"] == grenade, state
        state = probe.press("pack", state["grenade_cell"], "Five")
        assert state["hot5"] == grenade
        if view == 2:
            # Any other object straight from the container: bound without occupying a backpack cell.
            item, count = state["pills"], state["pack"]
            hover, state = probe.drag("external", state["pills_cell"], "hotbar", 2)
            assert hover["can_drop"] and state["hot3"] == item and state["pack"] == count, (hover, state)
            assert not probe.press("hotbar", 2, "right")["hot3"]
        assert not probe.press("hotbar", 4, "right")["hot5"]
        probe.tap("Escape")
        print(f"PASS / hotbar with open container ({place})", flush=True)


def exercise_stacks(probe, capture):
    """Stack limits, whole stacks in and out of a box, and one stack dropped on another."""
    probe.run("state", timeout=180)
    probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
    probe.run("house")
    probe.run("stacks")
    assert probe.tap("B")["view"] == 1
    probe.screenshot(capture, "Pilhas")
    probe.tap("Escape")
    print("PASS / limits, transfer and stack merging", flush=True)


def exercise_cash(probe, capture):
    """Cash from the administrator menu: 50,000 per stack, one picture per tier, in and out of a box."""
    probe.run("state", timeout=180)
    probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
    probe.run("house")
    probe.run("cash")
    assert probe.tap("B")["view"] == 1
    probe.screenshot(capture, "Dinheiro")
    probe.tap("Escape")
    probe.run("cashmenu")
    time.sleep(1)
    probe.screenshot(capture, "Dinheiro-Admin", slate=True)
    print("PASS / money: limit, tiers, transfer and administrator menu", flush=True)


def exercise_healing(probe, initial):
    target = min(initial + 50, 100)
    middle = probe.until(lambda s: s["hp"] > initial, "first painkiller tick", 3)
    assert middle["hp"] < target, middle
    end = probe.until(lambda s: s["hp"] >= target, "last painkiller tick", 7)
    assert end["hp"] == target, end
    print(f"PASS / Painkillers {initial} -> {middle['hp']} -> {target}", flush=True)


def exercise_ammo(probe, capture):
    """Ammunition from the administrator menu: five calibres, their pictures and stacks, in and out of a box."""
    probe.run("state", timeout=180)
    probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
    probe.run("supplycards")
    probe.run("fieldbox")
    probe.run("ammo")
    assert probe.tap("B")["view"] == 1
    probe.point("pack", 17)  # Away from the pictures, so no tooltip covers them.
    time.sleep(.5)
    probe.screenshot(capture, "Ammo")
    probe.tap("Escape")
    probe.run("ammomenu")
    time.sleep(1)
    probe.screenshot(capture, "Ammo-Admin", slate=True)
    print("PASS / ammo: icons, stacks, transfer and administrator menu", flush=True)


MAGAZINES = (30, 12, 6, 1, 30, 32, 12, 32)
if 'TEXT("Desert Hawk")' in (ROOT / "Source/Shadyport/Gameplay/Equipment/ShadyportShipyard.h").read_text(encoding="utf-8"):
    MAGAZINES += (7,)


def exercise_car_reload(probe):
    """Use the equipped slots from both seats and keep the loaded rounds on exit."""
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and not s["view"], "inventory ready")
    probe.run("start")
    probe.run("carkey F")
    probe.run("repairkitcar")
    probe.run("board")
    primary = probe.run("arm 4 0 7")
    assert primary["reserve"] == 7, primary
    probe.until(lambda s: s["ride"] and s["driver"], "enter as driver")
    time.sleep(.9)
    sidearm = probe.tap("Two")
    assert sidearm["design"] == 1 and sidearm["driver"], sidearm
    time.sleep(.9)
    assert probe.tap("One")["design"] == 4
    time.sleep(.9)
    assert probe.tap("R")["reloading"]
    probe.tap("R")
    loaded = probe.until(lambda s: not s["reloading"], "driver reload")
    assert (loaded["design"], loaded["ammo"], loaded["reserve"]) == (4, 7, 0), loaded
    assert probe.tap("LeftMouseButton")["ammo"] == 7
    probe.tap("Q")
    probe.tap("Two")
    passenger = probe.until(lambda s: s["ride"] and not s["driver"], "change seat")
    assert passenger["design"] == 4, passenger
    probe.run("arm 4 1 4")
    assert probe.tap("R")["reloading"]
    loaded = probe.until(lambda s: not s["reloading"], "passenger reload")
    assert (loaded["ammo"], loaded["reserve"]) == (5, 0), loaded
    probe.key("F", True)
    probe.until(lambda s: not s["ride"], "exit with loaded weapon")
    state = probe.key("F", False)
    assert (state["design"], state["ammo"], state["reserve"]) == (4, 5, 0), state
    print("PASS / driver and passenger reload, seat priority, blocked fire and loaded exit", flush=True)


def exercise_reload(probe):
    """A reload takes its rounds from the backpack, for every weapon, and stops when there are none."""
    probe.run("state", timeout=180)
    probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
    probe.run("road")
    probe.run("start")

    def reload(design, inside, spare):
        probe.run(f"arm {design} {inside} {spare}")
        time.sleep(.6)  # The draw ends before the reload is accepted.
        probe.tap("R")
        time.sleep(1.7)
        return probe.run("state")

    for design, size in enumerate(MAGAZINES):
        state = reload(design, 0, size + 5)
        assert (state["design"], state["capacity"], state["ammo"], state["reserve"]) == (design, size, size, 5), state
    for design, inside, spare, expected in ((4, 20, 120, (30, 110)), (4, 2, 7, (9, 0)), (4, 0, 0, (0, 0)), (4, 30, 50, (30, 50))):
        state = reload(design, inside, spare)
        assert (state["ammo"], state["reserve"]) == expected, (design, inside, spare, state)
    print("PASS / each weapon fills the magazine and spends the backpack; few bullets, none and full magazine", flush=True)

    # The rounds stay inside a weapon that goes to the backpack.
    probe.run("arm 4 11 0")
    assert probe.run("arm 2 3 0")["ammo"] == 3
    assert probe.run("arm 4 -1 0")["ammo"] == 11
    assert probe.run("arm 2 -1 0")["ammo"] == 3
    # The two pistols share the second slot and its pool.
    assert probe.run("arm 1 11 0")["ammo"] == 11
    if len(MAGAZINES) > 8:
        assert probe.run("arm 8 4 0")["ammo"] == 4
        assert probe.run("arm 1 -1 0")["ammo"] == 11
        assert probe.run("arm 8 -1 0")["ammo"] == 4
    else:
        print("SKIP / Desert Hawk absent from Estaleiro", flush=True)
    print("PASS / each weapon keeps its own bullets when swapping", flush=True)

    # A swap in the middle of a reload cancels it and spends nothing.
    probe.run("arm 4 0 60")
    time.sleep(.6)
    assert probe.tap("R")["reloading"]
    probe.run("arm 2 1 10")
    time.sleep(1.7)
    state = probe.run("state")
    assert (state["ammo"], state["reserve"]) == (1, 10), state

    # R-880 loads one shell at a time. Every intermediate transfer conserves rounds.
    probe.run("arm 2 0 6")
    time.sleep(.6)
    probe.tap("R")
    partial = probe.until(lambda s: 0 < s["ammo"] < 6 and s["reloading"], "first R-880 shell")
    assert partial["ammo"] + partial["reserve"] == 6, partial
    probe.run("arm 4 1 10")
    time.sleep(1.7)
    interrupted = probe.run("arm 2 -1 0")
    assert partial["ammo"] <= interrupted["ammo"] < 6, (partial, interrupted)

    # Firing the last round reloads by itself while there are rounds left.
    probe.run("arm 4 1 4")
    time.sleep(.6)
    probe.key("left", True)
    probe.key("left", False)
    probe.until(lambda state: (state["ammo"], state["reserve"]) == (4, 0), "automatic reload")
    print("PASS / swapping mid-reload cancels and the last bullet reloads by itself", flush=True)


def exercise_shop(probe, capture):
    """The ammunition section of the TestZone shop and the starting kit of TestZone."""
    probe.run("state", timeout=180)
    probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
    probe.run("start")
    probe.screenshot(capture, "Kit")
    if capture:
        # The spent shell leaves the R-880 during the reload.
        probe.run("arm 2 1 48")
        time.sleep(.6)
        probe.tap("R")
        for frame in range(8):
            probe.screenshot(capture, f"R-880-{frame}")
    probe.run("shop")
    time.sleep(1)
    probe.screenshot(capture, "Loja-Balas", slate=True)
    print("PASS / kit inicial e balas na loja", flush=True)


def exercise_delete(probe, capture):
    probe.run("state", timeout=180)
    probe.until(lambda s: s["ready"] and not s["view"], "inventory ready")
    state = probe.tap("B")
    assert state["view"] == 1 and state["confirm_delete"] and state["primary"], state
    weapon = state["primary"]
    for key in ("Escape", "right", "left"):
        hover, state = probe.drag("equipment", 0, "ground", -2)
        assert hover["dragged"] == state["pending"] == weapon
        if capture and key == "Escape":
            time.sleep(.3)
            probe.screenshot(capture, "mare-delete")
        state = probe.tap(key)
        assert not state["pending"] and state["primary"] == weapon and state["view"] == 1
    # The open inventory shows weapons in equipment and shortcuts from key 3.
    shortcut = state["hot3"]
    hover, state = probe.drag("hotbar", 2, "ground", -2)
    assert shortcut and hover["dragged"] == state["pending"] == shortcut
    assert not probe.tap("E")["pending"]
    probe.run(f"unbound {shortcut}")
    _, state = probe.drag("equipment", 0, "ground", -2)
    assert state["pending"] == weapon
    assert not probe.tap("E")["pending"]
    probe.run(f"unbound {weapon}")
    assert not probe.run("toggledelete")["confirm_delete"]
    def saved(value):
        return any(f"confirminventorydelete={value}" in path.read_text(encoding="utf-8-sig").lower()
                   for path in probe.log_file.parent.rglob("GameUserSettings.ini"))
    assert saved("false"), "confirmation off was not saved in the isolated profile"
    hover, state = probe.drag("equipment", 1, "ground", -2)
    assert hover["dragged"] and not state["pending"]
    probe.run(f'unbound {hover["dragged"]}')
    assert probe.run("toggledelete")["confirm_delete"]
    assert saved("true"), "confirmation on was not saved in the isolated profile"
    print("PASS / inventory deletion, cancellation, hotbar and equipped weapons")


def exercise_pouch(probe, capture):
    """The pouch in its three rarities: menu, box, spaces, what it refuses, and what it keeps after a death."""
    probe.run("state", timeout=180)
    probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
    probe.run("fieldbox")
    probe.run("pouch")
    assert probe.tap("B")["view"] == 1
    probe.point("pack", 29)  # Away from the pictures, so no tooltip covers them.
    time.sleep(.5)
    probe.screenshot(capture, "Pouch")
    probe.tap("Escape")
    probe.run("pouchmenu")
    time.sleep(1)
    probe.screenshot(capture, "Pouch-Admin", slate=True)
    print("PASS / pouch: rarities, icons, transfer and administrator menu", flush=True)
    for grade, name in enumerate(("Roxa", "Vermelha", "Dourada")):
        spaces = 2 * (grade + 1)
        probe.run(f"pouchkit {grade}")
        assert probe.tap("B")["view"] == 1
        probe.click("pack", 0)  # One click wears it.
        probe.run(f"pouchcount {spaces} 0")
        hover, _ = probe.drag("pack", 1, "pouch", 1)
        assert hover["dragged"] and hover["can_drop"], hover
        probe.run(f"pouchcount {spaces} 1")
        # A single box of pills blocks a two-cell kit in the smallest pouch.
        if grade == 0:
            hover, _ = probe.drag("pack", 2, "pouch", 0)
            assert hover["dragged"] and not hover["can_drop"], hover
        probe.click("pack", 2)
        probe.run(f"pouchcount {spaces} {1 if grade == 0 else 2}")
        probe.click("pouch", 1)
        probe.run(f"pouchcount {spaces} {0 if grade == 0 else 1}")
        if grade == 0:
            probe.click("pack", 2)
            probe.run("pouchcount 2 1")
        probe.point("pack", 29)
        time.sleep(.5)
        probe.screenshot(capture, f"Pouch-{name}-Medkit")
        # Either half of the kit returns the whole stack.
        probe.click("pouch", 1 if grade == 0 else 3)
        probe.run(f"pouchcount {spaces} 0")
        probe.key("LeftControl", True)
        probe.click("pack", 0)
        probe.key("LeftControl", False)
        probe.run(f"pouchcount {spaces} 1")
        probe.point("pack", 29)
        time.sleep(.5)
        probe.screenshot(capture, f"Pouch-{name}")
        probe.tap("Escape")
    probe.run("fieldbox")
    probe.run("pouchuse")
    print("PASS / pouch: slots, consumables only, stacks, reload, keys, box and death", flush=True)
    time.sleep(1)
    probe.run("pouchheal 0")
    probe.until(lambda s: not s["applying"], "painkiller dose", 8)
    exercise_healing(probe, 50)
    probe.run("pouchheal 1")
    probe.run("pouchheal 2")
    time.sleep(5.5)
    probe.run("pouchheal 3")
    print("PASS / pouch: pills and syringe used from it, with the backpack empty", flush=True)


def exercise_casings(probe, capture):
    """Every shot of every weapon throws out one empty case, which leaves the screen by itself."""
    probe.run("state", timeout=180)
    probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
    probe.run("casings 0")
    for design, size in enumerate(MAGAZINES):
        probe.run(f"arm {design} {size} 0")
        for _ in range(8):  # A slow machine is still drawing the weapon on the first click.
            time.sleep(.6)
            probe.key("left", True)
            if probe.key("left", False)["ammo"] < size:
                break
        probe.until(lambda state: state["ammo"] < size, f"shot {design}")
        probe.run("casings 1")
        for frame in range(3):
            probe.screenshot(capture, f"Capsula-{design}-{frame}")
    # A long burst stays inside the pool and then clears.
    probe.run("arm 4 30 0")
    time.sleep(.9)
    probe.key("left", True)
    probe.until(lambda state: state["ammo"] <= 20, "burst of ten", 8)
    probe.run("casings 8")
    probe.screenshot(capture, "Capsulas-rajada")
    probe.key("left", False)
    probe.until(lambda state: state["ammo"] < 30, "burst")
    time.sleep(5)
    probe.run("casings 0")
    print("PASS / each shot of the nine weapons drops a casing, which disappears by itself", flush=True)


def exercise_fast_move(probe):
    probe.run("state", timeout=180)
    probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
    probe.run("fieldbox")
    state = probe.tap("E")
    assert state["view"] == 2, state
    wide = state["source_wide"]
    assert wide > 0, state
    pack_count, source_count = state["pack"], state["external"]
    probe.key("LeftControl", True)
    # Atomic presses: between commands the pointer drifts, and with the button down that is a sweep.
    state = probe.press("external", state["source_cell"], "left")
    assert state["pack_wide"] == wide and state["pack"] == pack_count + 1, state
    assert not state["crouched"], state
    state = probe.press("pack", state["pack_cell"], "left")
    assert state["source_wide"] == wide and state["pack"] == pack_count, state
    state = probe.press("external", state["source_cell"], "left")
    probe.key("LeftControl", False)
    assert state["pack_wide"] == wide and state["external"] == source_count - 1, state
    probe.run("fast MouseScrollUp")
    probe.run("altfast MouseScrollDown")
    state = probe.run(f"wheel pack {state['pack_cell']} MouseScrollDown")
    assert state["source_wide"] == wide and state["pack"] == pack_count, state
    state = probe.run(f"wheel external {state['source_cell']} MouseScrollUp")
    assert state["pack_wide"] == wide and state["external"] == source_count - 1, state
    probe.tap("Escape")
    assert probe.tap("B")["view"] == 1
    probe.key("LeftControl", True)
    time.sleep(.25)
    state = probe.run("state")
    assert not state["crouched"], state
    probe.key("LeftControl", False)
    assert probe.tap("Escape")["view"] == 0
    probe.key("LeftControl", True)
    probe.until(lambda state: state["crouched"], "crouch after closing inventory")
    probe.key("LeftControl", False)
    probe.until(lambda state: not state["crouched"], "stand after releasing Ctrl")
    print("PASS / Ctrl + click, wheel, and crouch only outside the inventory", flush=True)


def exercise_sweep(probe):
    """Ctrl + left button held: the pointer passes every object of the grid where the stroke began."""
    probe.run("state", timeout=180)
    probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
    probe.run("fieldbox")
    probe.run("largepack")
    before = probe.tap("E")
    assert before["view"] == 2 and before["external"] > 3, before
    total = before["pack"] + before["external"]

    # Without the modifier the same gesture still drags a single object.
    probe.run(f"pointer external {before['source_cell']} on")
    hover = probe.point("pack", 29)
    assert hover["dragged"] == before["source_wide"], hover
    probe.run(f"pointer external {before['source_cell']} off")

    state = probe.run("state")
    external, pack = state["external"], state["pack"]
    probe.key("LeftControl", True)
    probe.run(f"pointer external {state['pills_cell']} on")
    for cell in (0, 5, 6, 11, 12, 17):
        probe.point("external", cell)
        time.sleep(.1)
    time.sleep(1.6)  # One object every 0.15 s.
    swept = probe.run("state")
    assert swept["external"] <= external - 3 and swept["pack"] > pack and not swept["dragged"], swept
    # Crossing the destination grid with the button still down returns nothing.
    for cell in (0, 5, 6, 11):
        probe.point("pack", cell)
        time.sleep(.1)
    same = probe.run("state")
    assert (same["external"], same["pack"]) == (swept["external"], swept["pack"]), same
    probe.run("pointer pack 29 off")
    # Released: moving over the grid again does nothing.
    for cell in (0, 5, 0):
        probe.point("pack", cell)
        time.sleep(.1)
    same = probe.run("state")
    assert (same["external"], same["pack"]) == (swept["external"], swept["pack"]), same
    probe.key("LeftControl", False)
    print(f"PASS / sweep: {external - swept['external']} objects in one stroke of {total}, none back", flush=True)

    # Letting go drops the queue: a stroke over the backpack released at once moves only its first objects.
    cells = [state["pack_cell"]] if (state := same)["pack_wide"] else [0]
    probe.key("LeftControl", True)
    probe.run(f"pointer pack {cells[0]} on")
    for cell in (0, 5, 6, 11):
        probe.point("pack", cell)
    probe.run("pointer pack 29 off")
    probe.key("LeftControl", False)
    dropped = probe.run("state")
    time.sleep(1)
    later = probe.run("state")
    assert (dropped["external"], dropped["pack"]) == (later["external"], later["pack"]), (dropped, later)
    assert later["external"] > same["external"], later

    # Put everything back, then "Take all" passes one object at a time without a button held.
    for cell in range(18):
        probe.press("pack", cell, "left")
    state = probe.run("state")
    count = state["external"]
    assert count >= 3, state
    probe.press("action", 0, "left")
    start = time.monotonic()
    seen = []
    while time.monotonic() - start < 4:
        left = probe.run("state")["external"]
        if not seen or left != seen[-1][1]:
            seen.append((round(time.monotonic() - start, 2), left))
        if not left:
            break
    assert not left, seen
    assert seen[-1][0] >= (count - 2) * .15 and all(a[1] - b[1] <= 2 for a, b in zip(seen, seen[1:])), (count, seen)
    print(f"PASS / take all: {count} objects, one at a time {seen}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--journey", action="store_true", help="Use the separate saved profile and mask flow")
    parser.add_argument("--slot-feedback", action="store_true", help="Check inventory move feedback")
    parser.add_argument("--dose-bar", action="store_true", help="Check silent refusals and shortcut recovery")
    parser.add_argument("--hands", action="store_true", help="Supply, grenade, weapon and reload never overlap")
    parser.add_argument("--consumables", action="store_true", help="Exercise inventory use and cleanup after zoom")
    parser.add_argument("--capture", type=capture_directory)
    parser.add_argument("--editor", type=Path, help="Override the Unreal Editor command-line executable")
    parser.add_argument("--dual", action="store_true")
    parser.add_argument("--fast-move", action="store_true")
    parser.add_argument("--sweep", action="store_true", help="Hold the quick move and pass over several objects")
    parser.add_argument("--supply-keys", action="store_true", help="Use each supply with one hotbar key press")
    parser.add_argument("--pack-limits", action="store_true", help="Fill the TestZone backpack through the admin menu")
    parser.add_argument("--stacks", action="store_true", help="Exercise stack limits and transfers")
    parser.add_argument("--cash", action="store_true", help="Exercise cash stacks and their pictures")
    parser.add_argument("--painkillers", action="store_true", help="Check gradual recovery and the medical hotbar")
    parser.add_argument("--ammo", action="store_true", help="Exercise ammunition stacks and their pictures")
    parser.add_argument("--pouch", action="store_true", help="Exercise the pouch in its three rarities")
    parser.add_argument("--testzone-death", action="store_true", help="What a death takes in the TestZone")
    parser.add_argument("--delete-items", action="store_true")
    parser.add_argument("--reload", action="store_true", help="Reload every weapon from the backpack")
    parser.add_argument("--car-reload", action="store_true", help="Select and reload weapons inside a car")
    parser.add_argument("--casings", action="store_true", help="Every shot throws out an empty case")
    parser.add_argument("--shop", action="store_true", help="Starting kit and ammunition section in the TestZone")
    parser.add_argument("--container-hotbar", action="store_true", help="Bind hotbar keys with loot or a boot open")
    args = parser.parse_args()
    editor = (args.editor or engine_editor()).resolve(strict=True)
    if args.capture:
        args.capture.mkdir(parents=True, exist_ok=True)
    OUTPUT.mkdir(exist_ok=True)
    with socket.socket() as reservation:
        reservation.bind(("127.0.0.1", 0))
        probe_port = reservation.getsockname()[1]
    with tempfile.TemporaryDirectory(prefix="field-inventory-", dir=OUTPUT) as temporary:
        folder = Path(temporary)
        # The tagged FieldTestHouse used by the pouch, drag and stack tests is spawned in Bahia.
        testzone = args.hands or args.dose_bar or args.pack_limits or args.shop or args.casings or args.testzone_death or args.delete_items or args.reload
        testzone = testzone or args.car_reload
        if not testzone and args.journey:
            journey_profile.seed(folder, "field", rifle=True, utility=True)
        command = [
            str(editor), str(ROOT / "Shadyport.uproject"), TESTZONE if testzone else BAY, "-game", "-RenderOffscreen",
            "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
            "-ini:Engine:[SystemSettings]:r.ScreenPercentage=40",
            "-ini:Engine:[SystemSettings]:r.ShadowQuality=0",
            "-NoSound", "-nosplash", "-nop4", "-NoLiveCoding", "-unattended", "-NoSteam",
            "-multiprocess", "-NoAssetRegistryCacheWrite", "-NoSaveConfig",
            "-NoAnalytics", "-NoCrashDialog", "-NoLogTimes", "-forcelogflush",
            "-windowed", "-ResX=1152", "-ResY=720", "-ExecCmds=t.MaxFPS 35",
            f"-ModelContextProtocolPort={probe_port}", f"-UserDir={folder / 'user'}",
            f"-abslog={folder / 'field.log'}", f"-ShadyportBayProbe={folder / 'field.cmd'}", "-ShadyportFieldTest",
        ]
        if args.car_reload:
            command[command.index("-RenderOffscreen")] = "-NullRHI"
        if args.delete_items:
            command[command.index("-NoSaveConfig")] = "-MultiprocessSaveConfig"
            command.append(f"-GameUserSettingsINI={folder / 'GameUserSettings.ini'}")
        if args.dual:
            command.append("-ShadyportKeys")
        process = launch_game(command, cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
        probe = Probe(process, folder)
        try:
            if not testzone and args.journey:
                probe.run("state", timeout=180)
                probe.until(lambda s: s["ready"], "profile ready", 30)
                probe.tap("I")
                time.sleep(2.5)
            elif not testzone:
                # Bahia supplies the kit directly. A mask toggle belongs only to Journey.
                probe.run("state", timeout=180)
                probe.until(lambda s: s["ready"] and s["view"] == 0, "Bahia kit", 30)
                probe.run("start")
                ready = probe.tap("B")
                assert ready["view"] == 1 and not ready["grenade"] and ready["primary"], ready
                assert probe.tap("B")["view"] == 0
            if args.dual:
                probe.run("state", timeout=180)
                probe.until(lambda state: state["ready"], "inventory ready")
                probe.run("road")
                probe.run("dual")
                assert probe.tap("RightControl")["view"] == 1
                assert probe.tap("B")["view"] == 0
                probe.key("O", True)
                probe.until(lambda state: state["pawn_speed"] > 100, "secondary movement")
                probe.key("W", True)
                probe.key("O", False)
                time.sleep(.4)
                assert probe.run("state")["pawn_speed"] > 100
                probe.key("W", False)
                print("PASS / dual slots, reload, inventory and movement")
            elif args.container_hotbar:
                exercise_container_hotbar(probe)
            elif args.supply_keys:
                exercise_supply_keys(probe)
            elif args.pack_limits:
                probe.run("state", timeout=180)
                probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
                probe.run("grenadekit testzone")
                probe.run("grenadelimits", timeout=60)
                probe.run("packlimits", timeout=60)
                print("\n".join(line for line in probe.tail().splitlines() if "SHADYPORT_PACK_LIMIT" in line))
                print("PASS / all supply stacks, full grid and profile round trip", flush=True)
            elif args.stacks:
                exercise_stacks(probe, args.capture)
            elif args.cash:
                exercise_cash(probe, args.capture)
            elif args.painkillers:
                probe.run("supplycards")
                probe.run("supply 17")
                state = probe.tap("B")
                probe.click("pack", state["cell"])
                probe.tap("Four")
                probe.tap("Escape")
                time.sleep(.5)
                probe.screenshot(args.capture, "MedicKit-Hotbar")
                probe.run("pouchheal 0")
                probe.until(lambda s: not s["applying"], "ingestion", 8)
                exercise_healing(probe, 50)
                probe.run("pouchheal 1")
                probe.run("pouchheal 0")
                probe.until(lambda s: not s["applying"] and 50 < s["hp"] < 100, "active dose", 8)
                probe.run("pouchheal 4")
                probe.run("health 30")
                time.sleep(.35)
                assert probe.run("state")["hp"] == 30
                probe.run("pouchheal 5")
                probe.until(lambda s: not s["applying"], "second ingestion", 8)
                exercise_healing(probe, 30)
            elif args.ammo:
                exercise_ammo(probe, args.capture)
            elif args.pouch:
                exercise_pouch(probe, args.capture)
            elif args.car_reload:
                exercise_car_reload(probe)
            elif args.reload:
                exercise_reload(probe)
            elif args.casings:
                exercise_casings(probe, args.capture)
            elif args.delete_items:
                exercise_delete(probe, args.capture)
            elif args.testzone_death:
                probe.run("state", timeout=180)
                probe.until(lambda state: state["ready"] and state["view"] == 0, "inventory ready")
                probe.run("testzonedeath")
                print("PASS / death in the TestZone: only the pouch stays, the kit returns on restart", flush=True)
            elif args.shop:
                exercise_shop(probe, args.capture)
            elif args.fast_move:
                exercise_fast_move(probe)
            elif args.sweep:
                exercise_sweep(probe)
            elif args.slot_feedback:
                exercise_slot_feedback(probe, args.capture)
            elif args.dose_bar:
                exercise_dose_bar(probe, args.capture)
            elif args.hands:
                exercise_hands(probe)
            elif args.consumables:
                exercise_consumables(probe, args.capture)
            else:
                exercise(probe, args.capture)
        except Exception:
            log_lines = [line for line in probe.tail().splitlines()
                         if any(marker in line for marker in (PROBE_LINE, "Error:", "Fatal", "SHADYPORT_CITY", "FIELD_POUCH"))]
            print("\n".join(log_lines[-12:] or probe.tail().splitlines()[-24:]), flush=True)
            raise
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(15)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait(5)


if __name__ == "__main__":
    main()
