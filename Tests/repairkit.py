"""Run with python Tools/RunTest.py -n 1 -- Tests/repairkit.py output/repairkit-ue-v3/field"""
import os
from pathlib import Path
import subprocess
import sys
import time

from field_inventory import ROOT, TESTZONE, Probe, engine_editor
from shadyport_editor import launch_game

out = Path(sys.argv[1]).resolve()
assert os.getenv('SHADYPORT_IN_QUEUE') and out.is_relative_to((ROOT/'output').resolve())
out.mkdir(parents=True)
command = [str(engine_editor()), str(ROOT/'Shadyport.uproject'), TESTZONE, '-game', '-RenderOffscreen',
           '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384', '-NoSound', '-nosplash', '-nop4',
           '-NoLiveCoding', '-unattended', '-NoSteam', '-multiprocess', '-NoAssetRegistryCacheWrite',
           '-NoSaveConfig', '-NoAnalytics', '-NoCrashDialog', '-NoLogTimes', '-forcelogflush',
           '-windowed', '-ResX=1600', '-ResY=900', '-ExecCmds=t.MaxFPS 35',
           '-ModelContextProtocolPort=18647', f'-UserDir={out / "user"}', f'-abslog={out / "field.log"}',
           f'-ShadyportBayProbe={out / "field.cmd"}', '-ShadyportFieldTest']
with open(out/'stdout.log','wb') as stdout:
    process = launch_game(command, cwd=ROOT, stdout=stdout, stderr=subprocess.STDOUT)
    probe = Probe(process, out)
    try:
        probe.run("state", timeout=200)
        probe.until(lambda s: s["ready"] and not s["view"], "inventory ready", 20)
        time.sleep(2)
        probe.run("repairkitcar")
        probe.run("supply 13")
        state = probe.tap("B")
        assert state["view"] == 1 and state["stock"] == 1 and state["supply"], state
        probe.run("repairkit icon")
        time.sleep(.5)
        probe.screenshot(out, "inventory")
        assert probe.click("pack", state["cell"])["selected"] == state["supply"]
        assert probe.tap("Three")["hot3"] == state["supply"]
        probe.tap("Escape")
        probe.run("repairkit clear")
        time.sleep(.5)
        probe.screenshot(out, "hotbar")
        probe.tap("Three")
        probe.until(lambda s: s["applying"] == s["gesture"] == 13 and s["meshes"] == 1, "repair started")
        time.sleep(1.3)
        probe.run("repairkit active")
        probe.screenshot(out, "repair")
        state = probe.until(lambda s: not s["applying"] and not s["meshes"], "repair finished", 12)
        assert state["integrity"] == 100 and not any(state[k] for k in ("stock","gesture","hot3","supply")), state
        probe.run("repairkit clear")
        probe.run("repairkitmenu")
        time.sleep(1)
        probe.screenshot(out, "admin", slate=True)
        print("SHADYPORT_TEST PASS RepairKit inventory, slot 3, case, driver, 45 -> 100, consumption, cleanup and K")
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(25)
