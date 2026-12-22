"""Run with python Tools/RunTest.py -n 1 -- Tests/armorplate.py output/ArmorPlate01/field"""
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
           '-ModelContextProtocolPort=18761', f'-UserDir={out / "user"}', f'-abslog={out / "field.log"}',
           f'-ShadyportBayProbe={out / "field.cmd"}', '-ShadyportFieldTest']
with open(out/'stdout.log','wb') as stdout:
    process = launch_game(command, cwd=ROOT, stdout=stdout, stderr=subprocess.STDOUT)
    probe = Probe(process, out)
    try:
        probe.run("state", timeout=200)
        probe.until(lambda s: s["ready"] and not s["view"], "inventory ready", 20)
        probe.run("road")
        probe.run("health 100")
        probe.run("supply 19")
        state = probe.tap("B")
        assert state["view"] == 1 and state["stock"] == 1 and state["armor"] == 0, state
        time.sleep(.5)
        probe.screenshot(out, "inventory")
        if state["supply"]:
            assert probe.click("pack", state["cell"])["selected"] == state["supply"]
            assert probe.tap("Three")["hot3"] == state["supply"]
        else:
            assert state["hot3"], state
        probe.tap("Escape")
        probe.tap("Three")
        probe.until(lambda s: s["gesture"] == 19 and s["meshes"] == 1, "plate in hand")
        time.sleep(.45)
        active = probe.run("state")
        assert active["gesture"] == 19 and active["armor"] == 0 and active["stock"] == 1, active
        probe.screenshot(out, "in-hand")
        state = probe.until(lambda s: not s["applying"] and not s["meshes"], "plate seated", 12)
        assert state["armor"] == 25 and not state["stock"], state
        probe.screenshot(out, "seated")
        probe.run("armorplatemenu")
        time.sleep(1)
        probe.screenshot(out, "admin", slate=True)
        print("SHADYPORT_TEST PASS ArmorPlate inventory, slot 3, application, 25 armor and K")
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(25)
