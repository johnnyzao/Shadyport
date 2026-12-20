"""Percorre a pé e de carro as ruas do Porto/Gaia e da Marina.
python Tools/Testar.py -n 3 -- Tests/cidades_percursos.py [percurso ...]"""
import json,os,re,subprocess,sys,tempfile
from concurrent.futures import ThreadPoolExecutor
from math import ceil,cos,dist,radians,sin
from pathlib import Path
from shadyport_editor import run_game

root=Path(__file__).resolve().parents[1]
saida=root/"output/cidades"; saida.mkdir(parents=True,exist_ok=True)
ed=str(Path(os.environ.get("UE_ROOT",r"E:\EpicGames\UE_5.9"))/"Engine/Binaries/Win64/UnrealEditor-Cmd.exe")
PLANTA={c:json.loads((root/f"Assets/Mapas/{c}/planta.json").read_text(encoding="utf-8")) for c in ("PortoGaia","Marina")}
RUAS={c:{r["nome"]:r["pontos"] for r in p["ruas"]} for c,p in PLANTA.items()}


def troco(ps,a,b):
    """Parte da rua entre os pontos mais próximos de a e b."""
    d=[]
    for p,q in zip(ps,ps[1:]):
        n=max(1,ceil(dist(p,q)/4)); d+=[(p[0]+(q[0]-p[0])*k/n,p[1]+(q[1]-p[1])*k/n) for k in range(n)]
    d.append(tuple(ps[-1])); i,j=(min(range(len(d)),key=lambda k:dist(d[k],x)) for x in (a,b))
    return d[i:j+1] if i<=j else d[j:i+1][::-1]


A=radians(19.65382405805331); U=lambda u,v:(-180+u*cos(A)-v*sin(A),1012+u*sin(A)+v*cos(A))
def liga(*nomes):
    """Encadeia ruas (nome, de, até) em coordenadas locais da Marina."""
    r=[]
    for n,a,b in nomes: r+=troco(RUAS["Marina"][n],U(*a),U(*b))
    return r
poente_nascente=liga(("Alameda da Marina",(-215,85),(-14,83)),("Rotunda",(-14,83),(14,83)),("Alameda nascente",(14,83),(405,98)),("Rua da Encosta",(405,98),(255,200)),("Rua do Farol",(255,200),(258,302)),("Volta da Península",(258,302),(150,482)))
volta_ilha=liga(("Volta da Península",(150,482),(-242,302)),("Rua Poente",(-242,302),(-225,85)),("Entrada da ilha",(-225,85),(-280,6)),("Rua Norte",(-280,6),(362,14)))
iate=liga(("Alameda da Marina",(-30,83),(-93,87)),("Rampa da Lota",(-93,87),(-95,117)))+[U(-95,120),U(-75,122),U(-75,160)]
peninsula=liga(("Rua do Cais Sul",(-100,302),(-16,302)),("Travessa do Meio",(-16,302),(-62,496)))

PG=RUAS["PortoGaia"]; ferro,norte,sul=PLANTA["PortoGaia"]["cortes"]
MP=next(v for k,v in PG.items() if k.startswith("Marginal") and "Gaia" not in k); MG=PG["Marginal de Gaia"]
ilha=PG["Estrada da ilha"]
ponte=troco(MP,(-250,400),ferro[0])+troco(ferro,ferro[0],ferro[1])+troco(MG,ferro[1],(-300,600))
ilha_do_meio=troco(MP,(-200,400),norte[0])+troco(norte,norte[0],norte[-1])+troco(ilha,norte[-1],sul[0])+troco(sul,sul[0],sul[-1])+troco(PG["Rua das Caves"],sul[-1],(-150,755))
rd=PG["Rua Direita"]; rp=PG["Rua da Praça"]
porto=troco(rd,(-250,246),rp[1])+troco(rp,rp[1],rp[-1])

ROTAS={"carro-ponte":("PortoGaia",ponte,1),"carro-ilha":("PortoGaia",ilha_do_meio,1),"pe-porto":("PortoGaia",porto,0),
       "pe-gaia":("PortoGaia",troco(PG["Rua das Caves"],(40,760),(-150,755)),0),
       "carro-nascente":("Marina",poente_nascente,1),"carro-poente":("Marina",volta_ilha,1),"pe-iate":("Marina",iate,0),"pe-peninsula":("Marina",peninsula,0)}


def correr(item):
    nome,(mapa,ps,carro)=item; pasta=Path(tempfile.mkdtemp(prefix=nome+"-",dir=saida)); pts=[ps[0]]
    for p in ps:
        if dist(p,pts[-1])>=8: pts.append(p)
    (pasta/"route.txt").write_text("".join(f"X={x*100:.1f} Y={y*100:.1f} Z={5 if nome=="pe-iate" and k>len(pts)-7 else 402}\n" for k,(x,y) in enumerate(pts))); log=pasta/"game.log"
    cmd=[ed,str(root/"Shadyport.uproject"),f"/Game/Shadyport/Maps/{mapa}","-game","-RenderOffscreen","-unattended","-NoSound","-NoLiveCoding","-NoAnalytics","-NoSteam","-NoSplash",
      "-NoCrashDialog","-nop4","-multiprocess","-NoSaveConfig","-NoAssetRegistryCacheWrite","-windowed","-ResX=1280","-ResY=720","-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
      "-UseFixedTimeStep","-FPS=30","-HeistPerf","-HeistBaseline",f"-BayCrossing={pasta/'route.txt'}",f"-BayShots={pasta}",f"-abslog={log}",f"-UserDir={pasta}",f"-ModelContextProtocolPort={19480+list(ROTAS).index(nome)}"]
    if carro: cmd.append("-BayDrive")
    try: run_game(cmd,cwd=root,timeout=400,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,creationflags=subprocess.CREATE_NO_WINDOW)
    except subprocess.TimeoutExpired: pass
    t=log.read_text(encoding="utf-8",errors="replace") if log.exists() else ""
    n=len(re.findall(r"BAY_CROSS drive=\d point=",t)); ok="BAY_CROSS PASS" in t and n==len(pts)-1
    ruim=[l[-260:] for l in t.splitlines() if re.search(r"BAY_CROSS FAIL|BAHIA_ENTRY|missing usage flag|Default Material will|Fatal|Ensure cond|: Error:",l)]
    return nome,ok,f"{n}/{len(pts)-1}",str(pasta),ruim[:8]


esc=sys.argv[1:] or list(ROTAS)
with ThreadPoolExecutor(3) as ex:
    res=list(ex.map(correr,[(k,ROTAS[k]) for k in esc]))
for r in res: print(*r[:4]); print("   "+"\n   ".join(r[4]))
sys.exit(0 if all(r[1] for r in res) else 1)
