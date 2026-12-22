"""Photograph the loot gesture from the side and the front, and take every model once.

The object has to stay in the hand and outside the body.

python Tools/RunTest.py -n 3 -- Tests/loot_gesture.py
"""
import os
from pathlib import Path
import re
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor

from PIL import Image

from cash_cycle import PROJECT, ROOT, find_engine
from shadyport_editor import run_game
from shadyport_output import OUTPUT

if not os.environ.get("SHADYPORT_IN_QUEUE"):
    raise SystemExit("Use python Tools/RunTest.py -n 3 -- Tests/loot_gesture.py")
run = Path(tempfile.mkdtemp(prefix="loot-gesture-", dir=OUTPUT))
print("Loot gesture output:", run, flush=True)


def play(view):
    folder = run / view
    folder.mkdir()
    log = folder / "loot.log"
    done = run_game([
        str(find_engine() / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"), str(PROJECT),
        "/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit", "-game", "-unattended", "-nosplash", "-nop4", "-NoSound",
        "-NoLiveCoding", "-NoAnalytics", "-NoCrashDialog", "-NoSteam", "-NoSaveConfig", "-multiprocess",
        "-NoAssetRegistryCacheWrite", "-forcelogflush", "-UseFixedTimeStep", "-FPS=60", "-RenderOffscreen", "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
        "-windowed", "-ResX=960", "-ResY=720", f"-ExecCmds=t.MaxFPS 60,Shadyport.TestLoot {folder.as_posix()} {view}",
        f"-abslog={log}", f"-UserDir={folder / 'user'}"], cwd=ROOT, timeout=420, creationflags=subprocess.CREATE_NO_WINDOW)
    text = log.read_text(encoding="utf-8-sig", errors="replace")
    shots = {tuple(map(int, p.stem.split("-"))): p for p in folder.glob("*-*.png")}
    if shots:
        sheet = Image.new("RGB", (7 * 320, 6 * 240))
        for (row, column), path in shots.items():
            if row < 6:
                sheet.paste(Image.open(path).convert("RGB").resize((320, 240)), (column * 320, row * 240))
        sheet.save(folder / "sheet.png")
    good = not done.returncode and "LOOT_TEST PASS" in text and "Ensure condition failed" not in text
    return view, good, re.findall(r"LOOT_TEST .*", text), log


failed = False
with ThreadPoolExecutor(3) as pool:
    for view, good, lines, log in pool.map(play, ("side", "front", "items")):
        print(f"== {view}", *lines, sep="\n")
        if not good:
            failed = True
            print("Failed. See", log)
if failed:
    raise SystemExit("Loot gesture failed")
print("PASS loot gesture")
