"""Walks and drives the streets of Porto/Gaia and the Marina.
python Tools/RunTest.py -n 3 -- Tests/city_routes.py [percurso ...]"""
import json,os,re,subprocess,sys,tempfile
from concurrent.futures import ThreadPoolExecutor
from math import ceil,cos,dist,radians,sin
from pathlib import Path
from shadyport_editor import run_game

root=Path(__file__).resolve().parents[1]
leave=root/"output/cidades"; leave.mkdir(parents=True,exist_ok=True)
ed=str(Path(os.environ.get("UE_ROOT",r"E:\EpicGames\UE_5.9"))/"Engine/Binaries/Win64/UnrealEditor-Cmd.exe")
PLAN={c:json.loads((root/f"Assets/Maps/{c}/plan.json").read_text(encoding="utf-8")) for c in ("PortoGaia","Marina")}
STREETS={c:{r["nome"]:r["pontos"] for r in p["ruas"]} for c,p in PLAN.items()}


def stretch(ps,a,b):
    """Part of the street between the points closest to a and b."""
    d=[]
    for p,q in zip(ps,ps[1:]):
        n=max(1,ceil(dist(p,q)/4)); d+=[(p[0]+(q[0]-p[0])*k/n,p[1]+(q[1]-p[1])*k/n) for k in range(n)]
    d.append(tuple(ps[-1])); i,j=(min(range(len(d)),key=lambda k:dist(d[k],x)) for x in (a,b))
    return d[i:j+1] if i<=j else d[j:i+1][::-1]


A=radians(19.65382405805331); U=lambda u,v:(-180+u*cos(A)-v*sin(A),1012+u*sin(A)+v*cos(A))
def starts(*names):
    """Chains streets (name, from, to) in local Marina coordinates."""
    r=[]
    for n,a,b in names: r+=stretch(STREETS["Marina"][n],U(*a),U(*b))
    return r
west_east=starts(("Alameda da Marina",(-215,85),(-14,83)),("Rotunda",(-14,83),(14,83)),("Alameda nascente",(14,83),(405,98)),("Rua da Encosta",(405,98),(255,200)),("Rua do Farol",(255,200),(258,302)),("Volta da Península",(258,302),(150,482)))
island_lap=starts(("Volta da Península",(150,482),(-242,302)),("Rua Poente",(-242,302),(-225,85)),("Entrada da ilha",(-225,85),(-280,6)),("Rua Norte",(-280,6),(362,14)))
yacht=starts(("Alameda da Marina",(-30,83),(-93,87)),("Rampa da Lota",(-93,87),(-95,117)))+[U(-95,120),U(-75,122),U(-75,160)]
peninsula=starts(("Rua do Cais Sul",(-100,302),(-16,302)),("Travessa do Meio",(-16,302),(-62,496)))

PG=STREETS["PortoGaia"]; iron,north,south=PLAN["PortoGaia"]["cortes"]
MP=next(v for k,v in PG.items() if k.startswith("Marginal") and "Gaia" not in k); MG=PG["Marginal de Gaia"]
island=PG["Estrada da ilha"]
bridge=stretch(MP,(-250,400),iron[0])+stretch(iron,iron[0],iron[1])+stretch(MG,iron[1],(-300,600))
middle_island=stretch(MP,(-200,400),north[0])+stretch(north,north[0],north[-1])+stretch(island,north[-1],south[0])+stretch(south,south[0],south[-1])+stretch(PG["Rua das Caves"],south[-1],(-150,755))
rd=PG["Rua Direita"]; rp=PG["Rua da Praça"]
porto=stretch(rd,(-250,246),rp[1])+stretch(rp,rp[1],rp[-1])

ROUTES={"carro-ponte":("PortoGaia",bridge,1),"carro-ilha":("PortoGaia",middle_island,1),"pe-porto":("PortoGaia",porto,0),
       "pe-gaia":("PortoGaia",stretch(PG["Rua das Caves"],(40,760),(-150,755)),0),
       "carro-nascente":("Marina",west_east,1),"carro-poente":("Marina",island_lap,1),"pe-iate":("Marina",yacht,0),"pe-peninsula":("Marina",peninsula,0)}


def run(item):
    name,(level,ps,car)=item; folder=Path(tempfile.mkdtemp(prefix=name+"-",dir=leave)); pts=[ps[0]]
    for p in ps:
        if dist(p,pts[-1])>=8: pts.append(p)
    (folder/"route.txt").write_text("".join(f"X={x*100:.1f} Y={y*100:.1f} Z={5 if name=="pe-iate" and k>len(pts)-7 else 402}\n" for k,(x,y) in enumerate(pts))); log=folder/"game.log"
    cmd=[ed,str(root/"Shadyport.uproject"),f"/Game/Shadyport/Maps/{level}","-game","-RenderOffscreen","-unattended","-NoSound","-NoLiveCoding","-NoAnalytics","-NoSteam","-NoSplash",
      "-NoCrashDialog","-nop4","-multiprocess","-NoSaveConfig","-NoAssetRegistryCacheWrite","-windowed","-ResX=1280","-ResY=720","-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
      "-UseFixedTimeStep","-FPS=30","-HeistPerf","-HeistBaseline",f"-BayCrossing={folder/'route.txt'}",f"-BayShots={folder}",f"-abslog={log}",f"-UserDir={folder}",f"-ModelContextProtocolPort={19480+list(ROUTES).index(name)}"]
    if car: cmd.append("-BayDrive")
    try: run_game(cmd,cwd=root,timeout=400,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,creationflags=subprocess.CREATE_NO_WINDOW)
    except subprocess.TimeoutExpired: pass
    t=log.read_text(encoding="utf-8",errors="replace") if log.exists() else ""
    n=len(re.findall(r"BAY_CROSS drive=\d point=",t)); ok="BAY_CROSS PASS" in t and n==len(pts)-1
    bad=[l[-260:] for l in t.splitlines() if re.search(r"BAY_CROSS FAIL|BAY_ENTRY|missing usage flag|Default Material will|Fatal|Ensure cond|: Error:",l)]
    return name,ok,f"{n}/{len(pts)-1}",str(folder),bad[:8]


esc=sys.argv[1:] or list(ROUTES)
with ThreadPoolExecutor(3) as ex:
    res=list(ex.map(run,[(k,ROUTES[k]) for k in esc]))
for r in res: print(*r[:4]); print("   "+"\n   ".join(r[4]))
sys.exit(0 if all(r[1] for r in res) else 1)
