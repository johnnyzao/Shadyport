"""E interacts, enters the car, works the trunk with a tap and leaves with a hold.

python Tools/RunTest.py -n 1 -- Tests/car_key.py
"""
import os, re, subprocess, sys, tempfile, time
from pathlib import Path
from shadyport_editor import launch_game

ROOT = Path(__file__).resolve().parents[1]
engine = Path(os.environ.get("UE_ROOT", r"E:\EpicGames\UE_5.9"))
(ROOT / "output").mkdir(exist_ok=True)
out = Path(tempfile.mkdtemp(prefix="car-key-", dir=ROOT / "output"))
log = out / "run.log"
game = launch_game([str(engine / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"), str(ROOT / "Shadyport.uproject"),
                    "/Game/Shadyport/Maps/TestZone?Admin?Profile=1", "-game", "-NullRHI", "-unattended", "-nosplash", "-nop4",
                    "-NoSound", "-NoLiveCoding", "-NoAnalytics", "-NoSteam", "-multiprocess", "-ShadyportKeys",
                    "-NoAssetRegistryCacheWrite", "-NoCrashDialog", "-forcelogflush",
                    "-ExecCmds=t.MaxFPS 60,Shadyport.TestCarKey", f"-abslog={log}", f"-UserDir={out / 'user'}"],
                   cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
text, end = "", time.monotonic() + 400
try:
    while "CAR_KEY_TEST" not in text and game.poll() is None and time.monotonic() < end:
        time.sleep(1)
        text = log.read_text(encoding="utf-8-sig", errors="replace") if log.exists() else ""
finally:
    if game.poll() is None:
        game.kill()
print("\n".join(re.findall(r"CAR_KEY.*", text)) or f"no result, see {log}")
sys.exit("CAR_KEY_TEST PASS" not in text)
