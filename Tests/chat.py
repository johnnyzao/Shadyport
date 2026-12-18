"""Run three native PÃ¡tio players against the editor on loopback."""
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
parser.add_argument("--orbits", action="store_true", help="Capture squad HUD on the host and a remote member (DebugGame)")
players = {}


def configure(options, prefix="chat-patio-"):
    global args, run, port
    args = options
    OUTPUT.mkdir(exist_ok=True)
    run = Path(tempfile.mkdtemp(prefix=prefix, dir=OUTPUT))
    print(run, flush=True)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]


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
    voice = getattr(args, "voice", False)
    mic_host = host and getattr(args, "microphone", False)
    url = ("/Game/Shadyport/Maps/Patio?Admin?Parque?Profile=1?listen?MaxPlayers=3" if host
           else f"127.0.0.1:{port}?Profile=0")
    if args.orbits:
        # Alpha enables the Pátio admin actions on a listen server.
        url += "?Alpha?Kit"
    elif voice:
        # Use the shared yard entrance. Alpha assigns opposing spawn points.
        url += "?Kit"
    render = (host or name=="Ines") if args.orbits else host and args.render
    if voice:
        render = host or (name=="Ines" and args.render)
    binary = "UnrealEditor" if getattr(args, "microphone", False) or getattr(args, "development", False) else "UnrealEditor-Win64-DebugGame"
    binary += ".exe" if render else "-Cmd.exe"
    flags = ["-RenderOffscreen", "-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384",
             "-windowed", "-ResX=1600" if host else "-ResX=1280", "-ResY=900" if host else "-ResY=720"] if render else ["-NullRHI"]
    # The interactive host shares Play Shadyport's profile. Automated peers stay isolated.
    profile_flags = ["-ExecCmds=t.MaxFPS 30", f"-UserDir={run/name}"]
    if mic_host:
        profile_flags = []
        flags = []
        size = ROOT / "Saved/LiveTestResolution.ini"
        if size.is_file():
            width, height = map(int, size.read_text(encoding="utf-8-sig").strip().lower().split("x"))
            flags.extend([f"-ResX={width}", f"-ResY={height}"])
    else:
        url += "?ShadyportName=" + name
    if host:
        flags.extend([f"-port={port}", "-MULTIHOME=127.0.0.1"])
    if mic_host:
        flags.append("-LogCmds=LogTemp Verbose,LogVoiceCapture Verbose")
    elif voice:
        flags.append("-VoiceTest")
    flags.append(f"-ModelContextProtocolPort={(19380 if voice else 19370)+len(players)}")
    players[name] = subprocess.Popen(
        [str(args.engine / "Engine/Binaries/Win64" / binary), str(ROOT / "Shadyport.uproject"),
         url, "-game", *([] if mic_host else ["-NoSound"]), "-NoSteam", "-NoAnalytics", "-unattended",
         "-nosplash", "-nop4", "-NoLiveCoding", "-NoCrashDialog", "-forcelogflush", "-multiprocess",
         *profile_flags, f"-abslog={run/name}.log",
         f"-ShadyportBayProbe={run/name}.txt", "-ChatTest", *flags],
        cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)
    wait_for(name, "SHADYPORT_PATIO_STATE")
    print(name, "ready", flush=True)


def write_command(name, value):
    path = run / (name + ".txt")
    pending = path.with_suffix(".tmp")
    pending.write_text(value, encoding="utf-8")
    pending.replace(path)


def command(name, value):
    write_command(name, value)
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


def check_orbits():
    from PIL import Image
    host = "Alexandre"

    def capture(label, who=host):
        command(who, "shotui "+label)
        raw = run / (who+".txt.png")
        deadline = time.monotonic()+15
        while True:
            try:
                with Image.open(raw) as image:
                    image.load()
                    assert image.size == ((1600, 900) if who==host else (1280, 720))
                    frame = image.convert("RGB")
                raw.replace(run / (label+".png"))
                print(label, flush=True)
                return frame
            except OSError:
                if time.monotonic() > deadline:
                    raise
                time.sleep(.1)

    start(host, True)
    start("Vasco")
    start("Ines")
    wait_for(host, "humans=3")
    command(host, "chatgroups setup")
    time.sleep(1)
    command(host, "orbit vest")
    time.sleep(1)
    trio = capture("trio")
    command("Vasco", "chatsend 1")
    capture("squad")
    command(host, "orbit damage")
    capture("damage")
    time.sleep(.8)
    capture("remote", "Ines")
    command(host, "orbit down")
    time.sleep(.75)
    capture("down")
    capture("remote-down", "Ines")
    command(host, "orbit rescue")
    time.sleep(1)
    capture("revive")
    capture("remote-revive", "Ines")
    time.sleep(3.5)
    capture("up")
    # Sample during the four-second regeneration delay following a revive.
    command(host, "orbit critical")
    critical = capture("critical")
    command(host, "orbit down")
    command(host, "orbit both")
    time.sleep(.8)
    both = capture("both")
    def orange(frame, area):
        crop = frame.crop(area)
        pixels = crop.load()
        count = 0
        for x in range(crop.width):
            for y in range(crop.height):
                r, g, b = pixels[x, y]
                count += r > 200 and 50 < g < 165 and b < 100
        return count

    for y in (712, 774):
        area = (32, y-24, 80, y+24)
        assert orange(trio, area) < 40 and orange(both, area) > 250, "Missing knockdown orbit"
    assert orange(critical, (93, 726, 264, 732)) > 120, "Missing critical health"


def check_chat():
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


def stop():
    for proc in reversed(list(players.values())):
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=15)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait(timeout=15)
    players.clear()


if __name__ == "__main__":
    configure(parser.parse_args())
    try:
        if args.orbits:
            check_orbits()
        else:
            check_chat()
        print("PASS", flush=True)
    finally:
        stop()
