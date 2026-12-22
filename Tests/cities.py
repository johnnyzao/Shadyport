"""Audits Porto/Gaia and the Marina: access points, entrances and travel through the world map.
python Tools/RunTest.py -n 3 -- Tests/cities.py [ensaio ...]"""
import os,re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from shadyport_editor import run_game

root=Path(__file__).resolve().parents[1]
out=root/"output/cidades"; out.mkdir(parents=True,exist_ok=True)
ed=str(Path(os.environ.get("UE_ROOT",r"E:\EpicGames\UE_5.9"))/"Engine/Binaries/Win64/UnrealEditor-Cmd.exe")
GAME=["-RenderOffscreen","-ResX=1920","-ResY=1080","-windowed"]
def trip(name,point): return ("Menu",[*GAME,"-GalleryTest",f"-GalleryTravel={point}",f"-GalleryShots={out/name}/",f"-BayReview={out/name}"])
J={"auditoria-portogaia":("PortoGaia",["-nullrhi","-CityAudit"]),"auditoria-marina":("Marina",["-nullrhi","-CityAudit"]),
   "entradas-portogaia":("PortoGaia",["-nullrhi",f"-BayReview={out/'entradas-portogaia'}"]),
   "entradas-marina":("Marina",["-nullrhi",f"-BayReview={out/'entradas-marina'}"]),
   "viagem-marina":trip("viagem-marina",1),"viagem-portogaia":trip("viagem-portogaia",3)}


def run(name):
    level,extra=J[name]; log=out/f"{name}.log"; log.unlink(missing_ok=True); (out/name).mkdir(exist_ok=True)
    cmd=[ed,str(root/"Shadyport.uproject"),f"/Game/Shadyport/Maps/{level}","-game","-unattended","-NoSound","-FullHouses","-NoLiveCoding","-NoAnalytics","-NoSteam","-NoSplash","-NoCrashDialog","-nop4","-multiprocess",
      "-NoSaveConfig","-NoAssetRegistryCacheWrite","-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",f"-abslog={log}",f"-UserDir={out/('u-'+name)}",f"-ModelContextProtocolPort={19510+list(J).index(name)}",*extra]
    try: run_game(cmd,cwd=root,timeout=240,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,creationflags=subprocess.CREATE_NO_WINDOW)
    except subprocess.TimeoutExpired: print(name,"TEMPO ESGOTADO")
    t=log.read_text(encoding="utf-8",errors="replace") if log.exists() else ""
    return name,[re.sub(r"^\[.*?\]\[.*?\]","",l)[:330] for l in t.splitlines() if re.search(r"CITY_AUDIT|GALLERY_TEST|SHADYPORT_MAP|LoadMap: /Game|BAY_(PAWN|CHECK|SIGHT|GUARD|MISMATCH)|Fatal|Ensure cond|: Error:|Failed to (load|find)",l)]

esc=sys.argv[1:] or list(J)
with ThreadPoolExecutor(3) as ex:
    for n,ls in ex.map(run,esc): print("==",n); print("\n".join(ls[:90]))
