"""Imports the basement sounds of Assets/Interface/Menu/Basement/Audio into /Game/Shadyport/Audio/Menu.

The bar and the Settings panel also play in a match, so their quieter menu takes live apart, in InMenu.

UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=<this file> -NullRHI -unattended -nosplash -nop4 -NoSound
"""
from pathlib import Path
import re
import unreal as u

FOLDER = Path(__file__).resolve().parents[2] / "Assets/Interface/Menu/Basement/Audio"
TARGET = "/Game/Shadyport/Audio/Menu"
NAMES = ("Cave_Room", "Cave_Steps", "Cave_Door", "Cave_Street",
         "Cave_Ring", "Cave_Key", "Cave_Lift", "Cave_Down", "Cave_Pencil", "Cave_Lamp", "Cave_Roll", "Cave_Coin", "Cave_FileOpen", "Cave_FileShut", "Cave_FilePage",
         *(f"Cave_Shelf{name}" for name in ("Take", "Glass", "Metal", "Wood", "Lighter")),
         *(f"Cave_Guild{name}{take}" for name in ("Key", "Bunch", "Latch", "Door", "Brush", "Card") for take in (1, 2, 3)),
         *(f"Cave_Store{name}{take}" for name in ("Latch", "Open", "Shut", "Stamp", "Coin", "Pencil", "Weapon", "Tape", "Tag", "Return", "Page", "Pass")
           for take in (1, 2, 3)),
         *(f"Cave_Panel{name}{take}" for name in ("Breaker", "Button", "Lever") for take in (1, 2, 3)),
         *(f"Cave_Panel{name}" for name in ("Paper", "Tape", "Latch", "Lamp", "Stop", "Shut")))
QUIET = (*(f"Cave_Panel{name}{take}" for name in ("Breaker", "Button", "Lever") for take in (1, 2, 3)),
         *(f"Cave_Panel{name}" for name in ("Paper", "Tape", "Latch", "Lamp", "Stop", "Shut")),
         *(f"Drum_Turn{take}" for take in (1, 2, 3, 4)), *(f"Drum_Value{take}" for take in (1, 2, 3)),
         *(f"Drum_{name}{take}" for name in ("Tab", "Start", "Fire") for take in (1, 2)), "Drum_Lap", "Drum_Target")
# -only=Cave_Panel imports the names that start like that.
if only := re.search(r"-only=(\w+)", u.SystemLibrary.get_command_line()):
    NAMES, QUIET = (tuple(name for name in names if name.startswith(only[1])) for names in (NAMES, QUIET))

SOUNDS = [(FOLDER, TARGET, name) for name in NAMES] + [(FOLDER / "InMenu", TARGET + "/InMenu", name) for name in QUIET]
tasks = []
for folder, target, name in SOUNDS:
    task = u.AssetImportTask()
    task.automated = True; task.replace_existing = True; task.save = False
    task.filename = str(folder / f"{name}.wav"); task.destination_path = target
    tasks.append(task)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for _, target, name in SOUNDS:
    wave = u.EditorAssetLibrary.load_asset(f"{target}/{name}")
    if not isinstance(wave, u.SoundWave):
        raise RuntimeError(f"Did not import {name}")
    wave.set_editor_property("looping", name in ("Cave_Room", "Cave_Roll"))
    if not u.EditorAssetLibrary.save_loaded_asset(wave, only_if_is_dirty=False):
        raise RuntimeError(f"Did not save {name}")
    print("MENU_SOUND", target.rsplit("/", 1)[1], name, round(wave.get_editor_property("duration"), 2), wave.get_editor_property("looping"))
