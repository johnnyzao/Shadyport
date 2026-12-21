"""Run via python Tools/RunTest.py -n 1 -- Tools/Atelier/RunUrusLabImport.py."""
from datetime import datetime
import os
from pathlib import Path
import subprocess

root=Path(__file__).resolve().parents[2]
if not os.environ.get("SHADYPORT_IN_QUEUE"):
    raise SystemExit("Reserve one Unreal with Tools/RunTest.py")
engine=Path(os.environ.get("UE_ROOT","E:/EpicGames/UE_5.9"))/"Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
out=root/"output"/datetime.now().strftime("urus-lab-import-%Y%m%d-%H%M%S-%f")
out.mkdir(parents=True)
log=out/"import.log"
print(out,flush=True)
script=Path(__file__).with_name("ImportUrusLab.py")
subprocess.run([engine,root/"Shadyport.uproject","-run=pythonscript",f"-script={script}",
    "-NullRHI","-unattended","-nosplash","-nop4","-NoSound","-NoLiveCoding","-NoAnalytics",
    "-NoSteam","-NoCrashDialog","-multiprocess","-NoAssetRegistryCacheWrite",
    f"-UserDir={out/'Profile'}",f"-abslog={log}"],check=True,cwd=root)
if "URUS_LAB_IMPORT PASS" not in log.read_text(encoding="utf-8-sig",errors="replace"):
    raise SystemExit(f"Missing material import confirmation in {log}")
