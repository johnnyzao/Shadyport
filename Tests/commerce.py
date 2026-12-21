"""Run via python Tools/RunTest.py -n 1 -- Tests/commerce.py [--render]."""
from pathlib import Path
from shadyport_editor import run_game
import argparse, os, subprocess, sys, uuid, winreg

if os.environ.get('SHADYPORT_IN_QUEUE') != '1':
    sys.exit('Use python Tools/RunTest.py -n 1 -- Tests/commerce.py')
parser = argparse.ArgumentParser()
parser.add_argument('--render', action='store_true')
parser.add_argument('--size', default='1366x768')
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
out = root / 'output' / ('commerce-' + uuid.uuid4().hex[:12])
out.mkdir(parents=True)
print(out, flush=True)
engine = os.environ.get('UE_ROOT')
if not engine:
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'SOFTWARE\EpicGames\Unreal Engine\5.9') as k:
        engine = winreg.QueryValueEx(k, 'InstalledDirectory')[0]
log = out / 'commerce.log'
cmd = [str(Path(engine) / 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'), str(root/'Shadyport.uproject'),
       '/Game/Shadyport/Maps/Menu', '-game', '-unattended', '-nosplash', '-nop4', '-NoSound', '-NoLiveCoding',
       '-NoAnalytics', '-NoSteam', '-Multiprocess', f'-abslog={log}', f'-UserDir={out/"user"}',
       f'-SCProfile={out/"Wallet"}']
if args.render:
    w, h = map(int,args.size.split('x'))
    cmd += ['-TideProbe','-RenderOffscreen','-windowed',f'-ResX={w}',f'-ResY={h}',
            '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384', '-ExecCmds=t.MaxFPS 30']
else:
    cmd += ['-NullRHI', '-ExecCmds=Automation RunTests Shadyport.Commerce', '-TestExit=Automation Test Queue Empty']
with (out/'console.log').open('wb') as stream:
    run = run_game(cmd, cwd=root, stdout=stream, stderr=subprocess.STDOUT, timeout=360)
lines = log.read_text(encoding="utf-8", errors="replace").splitlines()
for line in lines:
    if any(t in line for t in ('SC_PROBE', 'Test Completed.', 'Fatal error:', 'Ensure condition failed', 'LogAutomationController: Error')):
        print(line)
if run.returncode or any(t in line for line in lines for t in ('SC_PROBE FAIL', 'Fatal error:', 'Ensure condition failed', 'LogAutomationController: Error','Result={Fail}')):
    sys.exit('Failed, inspect ' + str(log))
if args.render:
    expected = ['menu','store','packs','confirm','receipt','inspect','collection','admin','trial']
    if not any('SC_TRIAL id=1 ' in line for line in lines):
        sys.exit('Missing weapon trial')
    if not any('SC_PROBE DONE balance=500' in l for l in lines) or not all((out/(x+'.png')).exists() for x in expected):
        sys.exit('Incomplete SC probe')
else:
    for case in ('Flow', 'Persistence', 'Outfits'):
        if not any('Result={Success}' in l and 'Shadyport.Commerce.'+case in l for l in lines):
            sys.exit('Test did not pass: ' + case)
print('PASS')
