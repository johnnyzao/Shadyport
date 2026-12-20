"""Audita o Porto/Gaia e a Marina: acessos, entradas e viagem pelo mapa-mundo.
python Tools/Testar.py -n 3 -- Tests/cidades.py [ensaio ...]"""
import os,re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from shadyport_editor import run_game

root=Path(__file__).resolve().parents[1]
out=root/"output/cidades"; out.mkdir(parents=True,exist_ok=True)
ed=str(Path(os.environ.get("UE_ROOT",r"E:\EpicGames\UE_5.9"))/"Engine/Binaries/Win64/UnrealEditor-Cmd.exe")
JOGO=["-RenderOffscreen","-ResX=1920","-ResY=1080","-windowed"]
def viagem(nome,ponto): return ("Menu",[*JOGO,"-GalleryTest",f"-GalleryTravel={ponto}",f"-GalleryShots={out/nome}/",f"-BahiaReview={out/nome}"])
J={"auditoria-portogaia":("PortoGaia",["-nullrhi","-CityAudit"]),"auditoria-marina":("Marina",["-nullrhi","-CityAudit"]),
   "entradas-portogaia":("PortoGaia",["-nullrhi",f"-BahiaReview={out/'entradas-portogaia'}"]),
   "entradas-marina":("Marina",["-nullrhi",f"-BahiaReview={out/'entradas-marina'}"]),
   "viagem-marina":viagem("viagem-marina",1),"viagem-portogaia":viagem("viagem-portogaia",3)}


def correr(nome):
    mapa,extra=J[nome]; log=out/f"{nome}.log"; log.unlink(missing_ok=True); (out/nome).mkdir(exist_ok=True)
    cmd=[ed,str(root/"Shadyport.uproject"),f"/Game/Shadyport/Maps/{mapa}","-game","-unattended","-NoSound","-NoLiveCoding","-NoAnalytics","-NoSteam","-NoSplash","-NoCrashDialog","-nop4","-multiprocess",
      "-NoSaveConfig","-NoAssetRegistryCacheWrite","-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",f"-abslog={log}",f"-UserDir={out/('u-'+nome)}",f"-ModelContextProtocolPort={19510+list(J).index(nome)}",*extra]
    try: run_game(cmd,cwd=root,timeout=240,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,creationflags=subprocess.CREATE_NO_WINDOW)
    except subprocess.TimeoutExpired: print(nome,"TEMPO ESGOTADO")
    t=log.read_text(encoding="utf-8",errors="replace") if log.exists() else ""
    return nome,[re.sub(r"^\[.*?\]\[.*?\]","",l)[:330] for l in t.splitlines() if re.search(r"CITY_AUDIT|GALLERY_TEST|SHADYPORT_MAPA|LoadMap: /Game|BAHIA_(PAWN|CHECK|SIGHT|GUARD|MISMATCH)|Fatal|Ensure cond|: Error:|Failed to (load|find)",l)]

esc=sys.argv[1:] or list(J)
with ThreadPoolExecutor(3) as ex:
    for n,ls in ex.map(correr,esc): print("==",n); print("\n".join(ls[:90]))
