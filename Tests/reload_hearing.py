"""Run with python Tools/RunTest.py -n 2 -- Tests/reload_hearing.py."""
import re
import tempfile
import time
from pathlib import Path
from unittest.mock import patch

import teams
from field_inventory import Probe, engine_editor
from landing_steps import launch, position


def events(player, offset):
    with player.log.open("rb") as stream:
        stream.seek(offset)
        return re.findall(rb"SHADYPORT_RELOAD_AUDIO event=(\w+) local=(\d+) design=(\d+) gain=([\d.]+)", stream.read())


def check(host, viewer, probe, cm, cancel=False):
    position(host, viewer, cm)
    ammo = probe.run("state")["ammo"]
    probe.tap("LeftMouseButton")
    probe.until(lambda s: s["ammo"] < ammo, "fire before reload")
    time.sleep(.45)
    local, remote = host.log.stat().st_size, viewer.log.stat().st_size
    state = probe.tap("R")
    assert state["reloading"], state
    if cm < 2000:
        teams.wait("remote start", lambda: events(viewer, remote), 4)
        time.sleep(.2)
        active = events(viewer, remote)
        assert [e[0] for e in active] == [b"start"], active
    if cancel:
        assert probe.run("state")["reloading"]
        assert not probe.tap("Two")["reloading"]
    else:
        probe.until(lambda s: not s["reloading"] and s["ammo"] == ammo, "reload completion", 6)
    time.sleep(.7)
    a, b = events(host, local), events(viewer, remote)
    print(cm, cancel, a, b, flush=True)
    assert viewer.check(humans=2)
    assert [e[3] for e in a if e[:2] == (b"start", b"1")] == [b"0.750000"]
    if cm >= 2000:
        assert not b
    else:
        # A normal server completion can arrive before the listener's clock reaches the deadline.
        assert [e[0] for e in b] in ([b"start"], [b"start", b"stop"])
        if cancel:
            assert b[-1][0] == b"stop"
        assert b[0][1:3] == (b"0", a[0][2])
        assert abs(float(b[0][3]) - .75 * (1 - cm / 2000)) < .001


def run(folder, port):
    players = []

    def peer(name, url, flags):
        player = teams.Player(engine_editor(), folder, name, url, True, flags + " -ShadyportReloadAudioProbe")
        players.append(player)
        teams.wait(name, lambda: player.read() and int(player.last["ms"]) > 500, 120)
        return player

    try:
        host = peer("host", teams.MAP + "?listen?MaxPlayers=3?ShadyportName=Host",
                    f"-port={port} -MULTIHOME=127.0.0.1 -ModelContextProtocolPort={port+1} "
                    "-ShadyportFieldTest -ChatTest -VoiceTest")
        viewer = peer("viewer", f"127.0.0.1:{port}?Profile=0?ShadyportName=Ines",
                      f"-ModelContextProtocolPort={port+2}")
        teams.wait("connected", lambda: viewer.check(humans=2), 40)
        time.sleep(2)
        probe = Probe(host.proc, folder)
        probe.command_file, probe.log_file = host.path, host.log
        for cm in (200, 1990, 2000, 2010):
            check(host, viewer, probe, cm)
        check(host, viewer, probe, 200, True)
        print("PASS reload distance, owner playback and interruption")
    finally:
        for player in reversed(players):
            try:
                player.leave()
            except Exception:
                player.stop()


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(dir=teams.OUTPUT, prefix="reload-") as tmp:
        with patch.object(teams, "launch_game", lambda cmd, **kw: launch(cmd, fps=35, **kw)):
            run(Path(tmp), 21871)
