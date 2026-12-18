"""Run three native Pátio players against the DebugGame editor on loopback."""
import argparse
import socket
import subprocess
import tempfile
import time
from pathlib import Path
from shadyport_output import OUTPUT

ROOT = OUTPUT.parent
parser = argparse.ArgumentParser()
parser.add_argument("--engine", type=Path, default=Path("E:/EpicGames/UE_5.9"))
parser.add_argument("--render", action="store_true")
args = parser.parse_args()
run = Path(tempfile.mkdtemp(prefix="chat-patio-", dir=OUTPUT))
print(run, flush=True)
with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
    sock.bind(("127.0.0.1", 0))
    port = sock.getsockname()[1]
players = {}


def wait_for(name, token, timeout=100):
    end = time.monotonic()+timeout
    log = run / (name+".log")
    while time.monotonic() < end:
        if players[name].poll() is not None:
            raise RuntimeError(f"{name} exited, see {log}")
        if log.exists() and token in log.read_text(encoding="utf-8", errors="replace"):
            return
        time.sleep(.25)
    raise RuntimeError(f"Missing {token} in {log}")


def start(name, host=False):
    url = ("/Game/Shadyport/Maps/Patio?Admin?Parque?Profile=1?listen?MaxPlayers=3" if host
           else f"127.0.0.1:{port}?Profile=0")
    render = host and args.render
    binary = "UnrealEditor-Win64-DebugGame" + (".exe" if render else "-Cmd.exe")
    flags = ["-RenderOffscreen", "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
             "-windowed", "-ResX=1600", "-ResY=900"] if render else ["-NullRHI"]
    if host:
        flags.extend([f"-port={port}", "-MULTIHOME=127.0.0.1"])
    players[name] = subprocess.Popen(
        [str(args.engine / "Engine/Binaries/Win64" / binary), str(ROOT / "Shadyport.uproject"),
         url+"?ShadyportName="+name, "-game", "-NoSound", "-NoSteam", "-NoAnalytics", "-unattended",
         "-nosplash", "-nop4", "-NoLiveCoding", "-NoCrashDialog", "-forcelogflush", "-multiprocess",
         "-ExecCmds=t.MaxFPS 30", f"-abslog={run/name}.log", f"-UserDir={run/name}",
         f"-ShadyportBayProbe={run/name}.txt", "-ChatTest", f"-ModelContextProtocolPort={19370+len(players)}", *flags],
        cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
    wait_for(name, "SHADYPORT_PATIO_STATE")
    print(name, "ready", flush=True)


def command(name, value):
    path = run / (name + ".txt")
    pending = path.with_suffix(".tmp")
    pending.write_text(value, encoding="utf-8")
    pending.replace(path)
    # The probe reads one command per timer tick. Wait for two further samples
    # even on a slow rendering host, then allow for the server send interval.
    log = run / (name+".log")
    samples = lambda: log.read_text(errors="replace").count("SHADYPORT_PATIO_STATE")
    target = samples()+2
    deadline = time.monotonic()+15
    while samples() < target:
        if time.monotonic()>deadline:
            raise RuntimeError(f"No probe ticks after {value} on {name}")
        time.sleep(.1)
    time.sleep(.65 if value.startswith("chatsend") else .1)


def report(name, tag, expected):
    command(name, "chatreport "+tag)
    wait_for(name, f"CHAT_REPORT {tag} {expected}", 8)


try:
    start("Domi", True)
    start("Vasco")
    start("Bia")
    wait_for("Domi", "humans=3")
    report("Domi", "solo", "channels=100 lines=")
    command("Domi", "chatsend 0")
    report("Vasco", "opponent", "channels=100 lines=03,")
    report("Bia", "opponent", "channels=100 lines=03,")
    command("Domi", "chatgroups setup")
    for name, mask in zip(players, ("111", "110", "101")):
        report(name, "start", f"channels={mask} lines=")
    for channel in range(3):
        command("Domi", f"chatsend {channel}")
        report("Domi", f"sent{channel}", "channels=111 lines=00,"+("00,10,20,"[:3*(channel+1)]))
    command("Vasco", "chatsend 1")
    command("Bia", "chatsend 2")
    for name, expected in {
        "Domi": "111 lines=00,00,10,20,11,22,",
        "Vasco": "110 lines=03,01,11,10,",
        "Bia": "101 lines=03,02,22,20,",
    }.items():
        report(name, "end", "channels="+expected)
        line = next(s for s in (run/(name+".log")).read_text(errors="replace").splitlines() if "CHAT_REPORT end " in s)
        assert line.rstrip().endswith(expected), line
        print(line, flush=True)
    if args.render:
        for action in ["press Enter", "chattype Hello", "chatkey Tab", "chattype Squad", "chatkey Tab",
                       "chattype Guild", "shotui chat", "chatkey Enter"]:
            command("Domi", action)
        report("Bia", "ui", "channels=101 lines=03,02,22,20,22,")
        for action in ["press Enter", "chatkey Tab", "chatkey Escape", "press Enter", "chatkey Enter"]:
            command("Domi", action)
        report("Vasco", "draft", "channels=110 lines=03,01,11,10,01,")
        report("Bia", "draft", "channels=101 lines=03,02,22,20,22,02,")
        assert (run/"Domi.txt.png").exists()
    print("PASS", flush=True)
finally:
    for proc in reversed(list(players.values())):
        if proc.poll() is None:
            proc.terminate()
            proc.wait(timeout=15)
