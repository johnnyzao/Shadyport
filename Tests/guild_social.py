"""Run with python Tools/RunTest.py -n 3 -- Tests/guild_social.py. Isolated identities and SQLite."""
import base64, json, os, re, socket, subprocess, sys, time, urllib.request, uuid
from pathlib import Path
from shadyport_editor import launch_game

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "output"
RUN = "guild" + uuid.uuid4().hex[:10]
REPORT = OUT / RUN
ENGINE = Path(os.environ.get("UE_ROOT") or "E:/EpicGames/UE_5.9")
EDITOR = ENGINE / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
PROCS = []
FILES = []

def port(kind):
    with socket.socket(type=kind) as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]

def wait(check, description, timeout=300):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        for proc in PROCS:
            if proc.poll() is not None:
                raise RuntimeError(f"Process {proc.pid} exited {proc.returncode} during {description}")
        if check():
            print("PASS", description, flush=True)
            return
        time.sleep(1)
    raise RuntimeError(f"Timeout: {description}")

def start(args):
    options = dict(cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW,
                   stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)
    if args[0] == "node":
        p = subprocess.Popen(["node", *args[1:]], **options)
    else:
        p = launch_game(args, **options)
    PROCS.append(p)
    return p

def stop(p):
    PROCS.remove(p)
    if p.poll() is None:
        p.terminate()
        p.wait(timeout=20)

def run():
    assert "--service-only" in sys.argv or os.environ.get("SHADYPORT_IN_QUEUE"), "Use Tools/RunTest.py -n 3"
    REPORT.mkdir(parents=True)
    print(REPORT, flush=True)
    api, game = port(socket.SOCK_STREAM), port(socket.SOCK_DGRAM)
    url = f"http://127.0.0.1:{api}"
    server = start(["node", "Services/Guilds/local/server.mjs", "--port", str(api), "--data", str(REPORT/"service")])
    def call(path, who=None, body=None):
        headers = {"Content-Type": "application/json"}
        if who:
            headers["Authorization"] = "Bearer " + who["secret"]
        req = urllib.request.Request(url+"/v1/"+path, None if body is None else json.dumps(body).encode(), headers)
        with urllib.request.urlopen(req, timeout=5) as res:
            return json.load(res)
    def ready():
        try:
            return call("key")["ed25519"]
        except OSError:
            return False
    wait(ready, "local service", 20)
    people = [call("players", body={"alias": n}) for n in ("FozAna","FozRui","FozEva","FozLeo")]
    lead = people[0]
    code = "CLA1." + base64.urlsafe_b64encode(b'[2,1,2,0,"FozTest","FOZ"]').decode().rstrip("=")
    gid = call("guilds",lead,{"name":"FozTest","tag":"FOZ","emblem":code,"open":False})["guild"]["id"]
    for p in people[1:]:
        call(f"guilds/{gid}/invites",lead,{"player":p["alias"]+"#"+p["tag"]})
        inv = call("me",p)["incoming"][0]["id"]
        call(f"guild-invites/{inv}/accept",p,{})
    squad = call("squads",lead,{"side":2})["squad"]["id"]
    for p in people[1:3]:
        call(f"squads/{squad}/invites",lead,{"player":p["id"]})
        call(f"squads/{squad}/accept",p,{})
    address = f"127.0.0.1:{game}"
    call(f"squads/{squad}/launch",lead,{"address":address})
    assert "address" not in call("me",lead)["squad"]["launch"]
    ticket = call(f"squads/{squad}/ticket",lead)["ticket"]
    def log(i):
        path = REPORT/f"p{i}.log"
        return path.read_text(encoding="utf-8",errors="replace") if path.exists() else ""
    hud = "--hud" in sys.argv
    def launch(i):
        p = people[i]
        slot = RUN+str(i)
        file = OUT/slot/"Guild.json"
        file.parent.mkdir()
        FILES.append(file)
        file.write_text(json.dumps({**p,"key":ready(),"url":url}),encoding="utf-8")
        target = "/Game/Shadyport/Maps/TestZone?listen?Admin?Parque" if i==0 else address
        args = ["-NullRHI"]
        if hud:
            args = ["-RenderOffscreen","-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
                    "-windowed","-ResX=1280","-ResY=720",f"-ShadyportBayProbe={REPORT}/hud{i}.txt"]
            target += f"?Profile={i}?ShadyportName="+p["alias"]
        else:
            target += "?Profile=2?ShadyportName="+p["alias"]+"?Squad="+ticket+"?Player="+p["id"]
        return start([str(EDITOR),str(ROOT/"Shadyport.uproject"),target,"-game",*args,f"-ModelContextProtocolPort={port(socket.SOCK_STREAM)}","-unattended","-nosplash",
            "-nop4","-NoSound","-NoLiveCoding","-NoAnalytics","-NoSteam","-NoSaveConfig","-NoShadyportBooking",
            "-multiprocess","-NoAssetRegistryCacheWrite","-NoCrashDialog","-forcelogflush","-ExecCmds=t.MaxFPS 30",
            f"-port={game}" if i==0 else "-NoSplash",f"-GuildTestSlot={slot}",f"-UserDir={REPORT/slot}",
            f"-abslog={REPORT}/p{i}.log"])
    # Exercise the actual Gallery navigation on a fifth, initially guildless identity.
    visitor = call("players", body={"alias":"FozMenu"})
    for p in people[:3]:
        result = call("presence",p,{"location":"testzone","availability":0,"profile":2,"roomSize":3})
        assert result["revision"]
    assert sum(m["size"]==3 and m["profile"]==2 for m in call("me",lead)["guild"]["members"])==3
    assert "ticket" in call("identity/ticket",lead,{"challenge":uuid.uuid4().hex})
    print("PASS HTTP closed guild, direct invites, launch privacy, proof and Civil squad",flush=True)
    if "--service-only" in sys.argv:
        return
    # Reset synthetic heartbeats. Only the game processes can make this assertion pass again.
    for p in people[:3]:
        call("presence",p,{"location":"menu","availability":0})
    if hud:
        people[1] = visitor
        def command(i, cmd):
            (REPORT/f"hud{i}.txt").write_text(cmd,encoding="utf-8")
            time.sleep(2)
        launch(0)
        wait(lambda: "SHADYPORT_SOCIAL verified=1 guild=1 squad=0 profile=0" in log(0), "thief verified")
        launch(1)
        wait(lambda: "SHADYPORT_SOCIAL verified=1 guild=0 squad=0 profile=1" in log(0), "police verified")
        time.sleep(5)
        command(0,"tab on")
        command(0,"shot sender")
        command(0,"press Enter 1")
        wait(lambda: call("me",visitor)["incoming"], "cross-profile Tab invite", 25)
        command(0,"tab off")
        time.sleep(23)
        command(1,"tab on")
        command(1,"shot receiver")
        command(1,"press Enter 2")
        wait(lambda: (call("me",visitor).get("guild") or {}).get("id")==gid, "Tab acceptance", 25)
        return
    menu_file = OUT/(RUN+"m")/"Guild.json"
    menu_file.parent.mkdir()
    FILES.append(menu_file)
    menu_file.write_text(json.dumps({**visitor,"key":ready(),"url":url}),encoding="utf-8")
    menu = start([str(EDITOR),str(ROOT/"Shadyport.uproject"),"/Game/Shadyport/Maps/Menu","-game","-RenderOffscreen",
        "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384","-windowed","-ResX=1280","-ResY=720",
        "-unattended","-nosplash","-nop4","-NoSound","-NoLiveCoding","-NoAnalytics","-NoSteam","-NoSaveConfig",
        "-NoShadyportBooking","-NoCrashDialog","-forcelogflush","-GuildMenuTest",f"-GuildTestSlot={RUN}m",
        f"-UserDir={REPORT}/menu",f"-abslog={REPORT}/pm.log"])
    def menu_done():
        steps = re.findall(r"SHADYPORT_GUILD_MENU step=(\d+) ok=(\d)",log("m"))
        assert not any(ok=="0" for _,ok in steps), steps
        return len(steps)==12
    wait(menu_done, "12 menu actions, guild creation, Civil squad, edit and recovery")
    for image in ("create.png","civil.png","members.png"):
        assert (menu_file.parent/image).stat().st_size>10000
        (menu_file.parent/image).replace(REPORT/image)
    stop(menu)
    host = launch(0)
    pattern = r"SHADYPORT_SOCIAL verified=1 guild=1 squad=([1-9]\d*) profile=2"
    wait(lambda: re.search(pattern,log(0)), "Civil host verified in TestZone")
    first_client = launch(1)
    launch(2)
    def replicated():
        return all(len(json.loads(f.read_text(encoding="utf-8-sig")).get("recent",[]))==2 for f in FILES[1:])
    wait(replicated, "each of three Unreal clients received two verified peers")
    ids = re.findall(pattern,log(0))
    assert len(ids)>=3 and len(set(ids))==1, ids
    assert all("secret" not in json.loads(f.read_text(encoding="utf-8-sig")) for f in FILES[1:])
    assert all(p["secret"] not in log(i) for p in people for i in range(3))
    wait(lambda: sum(m["location"]=="testzone" and m["profile"]==2 and m["size"]==3
                     for m in call("me",lead)["guild"]["members"])==3, "three Civil heartbeats", 35)
    print("PASS shared squad, Civil presence, protected credentials",flush=True)
    stop(first_client)
    fourth = launch(3)
    wait(lambda: "You are not in this squad." in log(0) or "You are not in this squad." in log(3),
         "fourth identity refused by the room even with a valid group ticket", 120)
    stop(fourth)
    stop(server)
    wait(lambda: "SHADYPORT_SOCIAL offline" in log(0), "service loss without ending match", 50)
    assert host.poll() is None

if __name__=="__main__":
    try:
        run()
    finally:
        for p in PROCS[:][::-1]:
            stop(p)
        for f in FILES:
            f.unlink(missing_ok=True)
            if not any(f.parent.iterdir()): f.parent.rmdir()
        for name in ("guilds.sqlite","guilds.sqlite-wal","guilds.sqlite-shm","signing-key.jwk"):
            (REPORT/"service"/name).unlink(missing_ok=True)
