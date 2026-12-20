"""Short packaged-game frame sample. No changes to the player's Saved folder."""
import argparse
import csv
from pathlib import Path
import re
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]


def check_menu_idle(app):
    """Keep the automated visitor in the menu long enough to trigger the real idle timer."""
    if app.resolve().name.lower() != "shadyport.exe":
        raise ValueError("This test requires packaged Shadyport.exe")
    output = ROOT / "output"
    output.mkdir(exist_ok=True)
    for mode, seconds, flags in (("manual", 15, ["-ExecCmds=t.MaxFPS 30"]),
                                 ("resume", 24, ["-GalleryTest", "-ExecCmds=slomo 0.1"])):
        with tempfile.TemporaryDirectory(prefix="menu-idle-", dir=output) as temp:
            log = Path(temp) / "game.log"
            args = [str(app.resolve()), "-game", "-NoSound", "-unattended", "-NoSteam",
                    "-NoAnalytics", "-NoCrashDialog", "-NoSplash", "-NoLiveCoding",
                    "-windowed", "-ResX=1280", "-ResY=720", "-RenderOffscreen", "-forcelogflush",
                    f"-UserDir={temp}", f"-abslog={log}", f"-seconds={seconds}", *flags]
            subprocess.run(args, cwd=ROOT, timeout=seconds+60, check=True,
                           creationflags=subprocess.CREATE_NO_WINDOW)
            text = log.read_text(encoding="utf-8", errors="replace")
            play = text.split("FPlatformMisc::RequestExit(", 1)[0]
            if "SHADYPORT_GALLERY clips=" not in play or re.search(
                    r"GALLERY_TEST FAIL|Fatal error|Ensure condition failed|: Error:", text):
                raise RuntimeError(f"Menu failed during {mode} check")
            if mode == "manual":
                if 't.MaxFPS = "30"' not in play or "SHADYPORT_MENU idle=" in play:
                    raise RuntimeError("The menu did not respect an explicit frame limit")
            else:
                # The gallery sends Down and Enter after the catalogue check. EndPlay alone
                # would also clear the cap, so require recovery before the first exit request.
                if not re.search(r"SHADYPORT_MENU idle=1 limit=60\.0.*GALLERY_TEST menu art="
                                 r".*SHADYPORT_MENU idle=0 limit=0\.0", play, re.DOTALL):
                    raise RuntimeError("Missing idle cap or recovery during navigation")
            print("Menu", mode, "PASS")


def sample(app, frames, scene="PortoGaia"):
    if app.resolve().name.lower() != "shadyport.exe":
        raise ValueError("This test requires packaged Shadyport.exe")
    output = ROOT / "output"
    output.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="frames-", dir=output) as temp:
        log = Path(temp) / "game.log"
        route = {"PortoGaia": "PortoGaia", "Marina": "Marina", "Menu": "Menu", "Base": "Menu?Base"}[scene]
        args = [str(app.resolve()), "/Game/Shadyport/Maps/" + route, "-game",
                "-NoSound", "-unattended", "-NoSteam", "-NoAnalytics", "-NoCrashDialog",
                "-NoSplash", "-NoLiveCoding", "-windowed", "-ResX=1920", "-ResY=1080",
                "-RenderOffscreen", "-forcelogflush", "-ExecCmds=t.MaxFPS 0",
                f"-csvCaptureFrames={frames}", f"-UserDir={temp}", f"-abslog={log}"]
        if scene in ("PortoGaia", "Marina"):
            args.append("-ShadyportWalkthrough")
        startup = subprocess.STARTUPINFO()
        startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = subprocess.SW_HIDE
        proc = subprocess.Popen(args, cwd=ROOT, startupinfo=startup)
        try:
            expiry = time.monotonic() + 90
            while proc.poll() is None and time.monotonic() < expiry:
                time.sleep(.5)
                text = log.read_text(encoding="utf-8", errors="replace") if log.exists() else ""
                if "SHADYPORT_TEST FAIL" in text or "Fatal error" in text:
                    raise RuntimeError(text[-700:])
                if "CSV finalize time" in text:
                    break
            else:
                raise RuntimeError("CSV not finalized before exit or timeout")
        finally:
            if proc.poll() is None:
                proc.terminate()
            proc.wait(timeout=10)
        csv.field_size_limit(4_000_000)
        with next(Path(temp).rglob("*.csv")).open(encoding="utf-8-sig") as src:
            rows = list(csv.reader(src))
        header = rows[-2] if "FrameTime" in rows[-2] else rows[0]
        if len(rows) < frames:
            raise RuntimeError("Incomplete CSV")
        level = route.split("?")[0]
        load = re.search(r"Took ([\d.]+) seconds to LoadMap\(/Game/Shadyport/Maps/" + level + r"\)", text)
        if not load or (scene not in ("PortoGaia", "Marina") and "SHADYPORT_GALLERY clips=" not in text):
            raise RuntimeError("The expected scene did not load")
        print(app, scene, "1080p, uncapped, offscreen, no audio", f"map_load_ms={1000*float(load[1]):.1f}")
        for key in ("FrameTime", "GameThreadTime", "RenderThreadTime", "GPUTime", "RHI/DrawCalls"):
            if key == "RHI/DrawCalls" and key not in header:
                continue
            index = header.index(key)
            values = sorted(float(r[index]) for r in rows[121:frames+1] if len(r) > index)
            if len(values) != frames-120:
                raise RuntimeError("Missing frame data")
            middle, p95, p99 = (values[int((len(values)-1)*q)] for q in (.5,.95,.99))
            timing = "" if key == "RHI/DrawCalls" else f" ms >16.67ms={sum(t > 16.67 for t in values)}"
            print(f"{key} n={len(values)} median={middle:.2f} p95={p95:.2f} p99={p99:.2f}{timing}")
        print("material fallbacks", text.count("missing usage flag"),
              "renderer switches", text.count("Set new viewmode"),
              "first plate", "SHADYPORT_TEST step=1 " in text)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("game", type=Path, help="internal Shadyport/Binaries/Win64/Shadyport.exe")
    parser.add_argument("--frames", type=int, default=1200)
    parser.add_argument("--scene", choices=["PortoGaia", "Marina", "Menu", "Base", "MenuIdle"], default="PortoGaia",
                        help="MenuIdle tests idle and recovery without recording a CSV")
    options = parser.parse_args()
    if not 360 <= options.frames <= 3600:
        parser.error("Use 360 to 3600 frames")
    if options.scene == "MenuIdle":
        check_menu_idle(options.game)
    else:
        sample(options.game, options.frames, options.scene)
