"""Run with python Tools/RunTest.py -n 1 -- Tests/medical_kits.py output/medical-trial-art/field"""
import os
from pathlib import Path
from shadyport_editor import launch_game
import subprocess
import sys
import time

from field_inventory import ROOT, TESTZONE, Probe, engine_editor

out = Path(sys.argv[1]).resolve()
assert os.getenv('SHADYPORT_IN_QUEUE') and out.is_relative_to((ROOT/'output').resolve())
out.mkdir(parents=True)
command = [str(engine_editor()), str(ROOT/'Shadyport.uproject'), TESTZONE, '-game', '-RenderOffscreen',
           '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384', '-NoSound', '-nosplash', '-nop4',
           '-NoLiveCoding', '-unattended', '-NoSteam', '-multiprocess', '-NoAssetRegistryCacheWrite',
           '-NoSaveConfig', '-NoAnalytics', '-NoCrashDialog', '-NoLogTimes', '-forcelogflush',
           '-windowed', '-ResX=1600', '-ResY=900', '-ExecCmds=t.MaxFPS 35',
           '-ModelContextProtocolPort=19473', f'-UserDir={out / "user"}', f'-abslog={out / "field.log"}',
           f'-ShadyportBayProbe={out / "field.cmd"}', '-ShadyportFieldTest']
with open(out/'stdout.log','wb') as stdout:
    process = launch_game(command, cwd=ROOT, stdout=stdout, stderr=subprocess.STDOUT)
    probe = Probe(process, out)
    try:
        probe.run("state", timeout=200)
        probe.until(lambda s: s["ready"] and not s["view"], "inventory ready", 20)
        probe.run("road")
        time.sleep(3)
        def check(kind,action):
            return probe.run(f"trialkit {kind} {action}")
        def use(kind):
            state=check(kind,"use")
            assert state["applying"]==kind,state
        def finish():
            return probe.until(lambda s:not s["applying"],"application",35)
        probe.tap("K")
        probe.tap("Tab")
        probe.tap("Tab")
        time.sleep(3)
        probe.screenshot(out,"catalog",slate=True)
        probe.tap("Escape")
        check(22,"grant")
        check(23,"grant")
        probe.tap("B")
        time.sleep(4)
        probe.screenshot(out,"backpack")
        time.sleep(1)
        probe.screenshot(out,"backpack-ready")
        probe.tap("Escape")
        probe.run("health 100")
        assert not check(23,"use")["applying"]
        check(23,1)
        probe.run("health 50")
        use(23)
        probe.run("health 30")
        finish()
        check(23,1)
        probe.run("health 10")
        use(23)
        time.sleep(1)
        probe.screenshot(out,"regenerator")
        finish()
        check(23,0)
        mid=probe.until(lambda s:s["hp"]>=40,"regeneration",40)
        assert mid["hp"]<90,mid
        probe.until(lambda s:s["hp"]==90,"80 HP",60)
        print("PASS Regenerator 10 to 90, interruption, full HP, single spend",flush=True)
        probe.run("health 30")
        use(22)
        time.sleep(1)
        probe.screenshot(out,"adrenaline")
        state=finish()
        assert state["hp"]==55 and state["bonus"]==25,state
        check(22,0)
        probe.screenshot(out,"boost")
        check(22,"grant")
        assert not check(22,"use")["applying"]
        check(22,1)
        state=probe.until(lambda s:not s["bonus"],"expiry",120)
        assert state["hp"]==55 and not check(22,"use")["applying"],state
        print("PASS Adrenaline 30 to 55 + 25, expiry, cooldown",flush=True)
        # Keep the same life and the same item while the server cooldown runs out.
        probe.run("health 100")
        deadline=time.monotonic()+180
        while not check(22,"use")["applying"]:
            assert time.monotonic()<deadline, "Adrenaline never became available"
            time.sleep(1)
        state=finish()
        assert state["hp"]==100 and state["bonus"]==25,state
        state=check(22,"hit")
        assert state["hp"]==65 and not state["bonus"],state
        print("PASS 125 effective HP, 60 damage leaves 65",flush=True)
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(25)
