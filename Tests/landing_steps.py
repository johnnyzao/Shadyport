"""Run with python Tools/RunTest.py -n 2 -- Tests/landing_steps.py from the project root."""
import argparse
import hashlib
import re
import tempfile
import time
from pathlib import Path
from unittest.mock import patch

import teams
from field_inventory import Probe, engine_editor
from shadyport_editor import launch_game


def launch(args, *, fps, **options):
    flags = [f"-ExecCmds=t.MaxFPS {fps}" if arg.startswith("-ExecCmds=t.MaxFPS ") else arg
             for arg in args[1:] if arg != "-NoSound"]
    return launch_game([args[0], str(teams.ROOT / "Shadyport.uproject"), *flags,
                        "-AudioMixer", "-NoDebugOutput", "-NoSaveConfig", "-multiprocess",
                        "-NoAssetRegistryCacheWrite", "-nop4", "-NoLiveCoding", "-CalderaTest",
                        "-ShadyportAudioProbeMovement", "-ShadyportArcProbe"], **options)


def read_events(player, offset):
    with player.log.open("rb") as stream:
        stream.seek(offset)
        data = stream.read()
    return re.findall(rb"SHADYPORT_MOVE M13_(\w+?)_", data), data.count(b"SHADYPORT_ARC type=0 ")


def position(host, viewer, cm):
    host.send(f"kit reset landing{cm}")
    time.sleep(1.3)
    host.send(f"voicerange {cm / 100:.2f}")
    time.sleep(1.3)
    x, y = map(float, host.read()["startxy"].split(","))
    vx, vy = map(float, viewer.read()["startxy"].split(","))
    assert abs(vx - x - cm) <= 1 and abs(vy - y) <= 1, (cm, x, y, vx, vy)


def check_drop(host, viewer, cm, height):
    position(host, viewer, cm)
    local, remote = host.log.stat().st_size, viewer.log.stat().st_size
    host.send(f"kit fall {height}")
    time.sleep(2)
    with host.log.open("rb") as stream:
        stream.seek(local)
        trace = stream.read()
    start = re.search(rb"SHADYPORT_DROP z=(-?[\d.]+)", trace)
    impacts = re.findall(rb"SHADYPORT_LANDING jumps=(\d+) speed=([\d.]+) z=(-?[\d.]+) drop=(-?[\d.]+)", trace)
    assert start and len(impacts) == 1, (start, impacts)
    jumps, speed, end, drop = impacts[0]
    distance = float(start[1]) - float(end)
    own, _ = read_events(host, local)
    heard, draws = read_events(viewer, remote)
    print("drop", height, "measured", float(drop), "speed", float(speed), "listener", cm, own, heard, draws, flush=True)
    assert viewer.check(humans=2) and jumps == b"0" and abs(distance - height) < 3
    assert abs(float(drop) - height) < .001, (height, drop)
    significant = height >= 15
    # Local playback still depends on the sampled fall speed.
    if height in (8, 120):
        assert own == ([b"Land"] if significant else []), own
    assert heard == ([b"Land"] if significant and cm < 1800 else []), heard
    assert bool(draws) == (significant and cm < 1200), draws


def check(host, viewer, probe, cm, crouch):
    position(host, viewer, cm)
    local, remote = host.log.stat().st_size, viewer.log.stat().st_size
    probe.key("SpaceBar", True)
    probe.until(lambda state: state["vz"] > 0, "jump")
    if crouch:
        probe.key("LeftControl", True)
    probe.key("SpaceBar", False)
    probe.until(lambda state: not state["vz"] and bool(state["crouched"]) == crouch, "landing")
    time.sleep(.9)
    own, _ = read_events(host, local)
    heard, draws = read_events(viewer, remote)
    print(cm, "crouched" if crouch else "standing", own, heard, draws, flush=True)
    assert viewer.check(humans=2)
    assert own.count(b"Jump") == own.count(b"Land") == 1, own
    assert heard == ([b"Land"] if cm < 1800 else []), heard
    assert bool(draws) == (cm < 1200), draws
    if crouch:
        remote = viewer.log.stat().st_size
        probe.key("D", True)
        probe.until(lambda s: s["crouched"] and s["pawn_speed"] > 100, "quiet steps")
        time.sleep(1.2)
        probe.key("D", False)
        time.sleep(.6)
        assert b"Crouch" in read_events(host, local)[0]
        assert read_events(viewer, remote) == ([], 0)
        probe.key("LeftControl", False)


def run(folder, port, fps):
    players = []
    hashes = set()

    def peer(name, url, flags):
        player = teams.Player(engine_editor(), folder, name, url, True, flags)
        players.append(player)
        teams.wait(name, lambda: player.read() and int(player.last["ms"]) > 500, 120)
        digest = hashlib.sha256(player.proc.shadyport_module.read_bytes()).hexdigest()
        hashes.add(digest)
        print(name, fps, digest, flush=True)
        assert len(hashes) == 1, "Development module changed between launches"
        return player

    try:
        host = peer("host", teams.MAP + "?listen?MaxPlayers=3?ShadyportName=Host",
                    f"-port={port} -MULTIHOME=127.0.0.1 -ModelContextProtocolPort={port+1} "
                    "-ShadyportFieldTest -ShadyportLandingProbe -ChatTest -VoiceTest")
        settings = folder / "viewer/Saved/Config/WindowsEditor/GameUserSettings.ini"
        settings.parent.mkdir(parents=True, exist_ok=True)
        settings.write_text("[Shadyport.MatchSettings]\nVisualSoundStyle=1\n", encoding="ascii")
        viewer = peer("viewer", f"127.0.0.1:{port}?Profile=0?ShadyportName=Ines",
                      f"-ModelContextProtocolPort={port+2} -ShadyportHUDProbe "
                      "-ini:GameUserSettings:[Shadyport.MatchSettings]:VisualSoundStyle=1")
        teams.wait("connected", lambda: viewer.check(humans=2), 40)
        time.sleep(2)
        probe = Probe(host.proc, folder)
        probe.command_file, probe.log_file = host.path, host.log
        check_drop(host, viewer, 200, 8)
        for _ in range(3):
            for height in (14.9, 15, 15.1):
                check_drop(host, viewer, 200, height)
        for cm in (200, 1190, 1200, 1790, 1800, 1810):
            check_drop(host, viewer, cm, 120)
        for cm in (1190, 1200, 1790, 1800, 1810, 200):
            check(host, viewer, probe, cm, cm == 200)
        print("PASS drops, small steps, jump landing audio, steps indicator and crouched follow-up")
    finally:
        for player in reversed(players):
            try:
                player.leave()
            except Exception:
                player.stop()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", type=int, default=21851)
    parser.add_argument("--fps", type=int, nargs="+", default=[35, 60])
    args = parser.parse_args()
    for index, fps in enumerate(args.fps):
        with tempfile.TemporaryDirectory(dir=teams.OUTPUT, prefix="landing-") as tmp:
            with patch.object(teams, "launch_game", lambda cmd, **kw: launch(cmd, fps=fps, **kw)):
                run(Path(tmp), args.port + index * 3, fps)
