"""python Tools/RunTest.py -n 3 -- Tests/shell_net.py output/<folder> [--project output/copies/2/Shadyport.uproject]

Dedicated server and two clients: one empties the R-880, loads the six shells and interrupts the second reload with a shot.
Confirms on the other client one pump per shot, the six consecutive cycles, the closing pump, the fall of the cut shell and the absence of jumps.
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time

import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument('folder', type=Path)
parser.add_argument('--project', type=Path, default=root / 'Shadyport.uproject')
parser.add_argument('--port', type=int, default=17983)
parser.add_argument('--lag', type=int, default=40, help='Simulated delay on each client (ms)')
parser.add_argument('--read', action='store_true', help='Re-evaluates the logs of a folder that was already filmed')
parser.add_argument('--blind', action='store_true', help='Does not film: captures stall the observer and hide cycles')
args = parser.parse_args()
out = args.folder.resolve()
if not (args.read or os.getenv('SHADYPORT_IN_QUEUE')) or not out.is_relative_to((root / 'output').resolve()):
    parser.error('Use Tools/RunTest.py and a new folder inside output/.')
shots = out / 'shots'
if not args.read:
    shots.mkdir(parents=True)
exe = Path(os.getenv('UE_ROOT') or 'E:/EpicGames/UE_5.9') / 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
common = ['-unattended', '-nosplash', '-nop4', '-NoSound', '-NoLiveCoding', '-NoAnalytics', '-NoSteam', '-NoSaveConfig',
          '-multiprocess', '-NoAssetRegistryCacheWrite', '-NoCrashDialog', '-NoShadyportBooking', '-NoShadyportFicha', '-NoBots',
          '-forcelogflush', '-ExecCmds=t.MaxFPS 60', '-ShadyportGestureNet', '-ShellNet', '-GesturePistol=2']
if args.project.resolve() == root / 'Shadyport.uproject':
    from shadyport_editor import launch_game as start
else:
    start = subprocess.Popen


def launch(name, url, *flags):
    log = out / f'{name}.log'
    return start([str(exe), str(args.project.resolve()), url, *common, f'-abslog={log}', f'-UserDir={out / name}', *flags],
                 cwd=root, creationflags=subprocess.CREATE_NO_WINDOW), log


def text(log):
    return log.read_text(encoding='utf-8', errors='replace') if log.exists() else ''


def wait(log, pattern, seconds):
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        if re.search(pattern, text(log)):
            return
        time.sleep(1)
    raise SystemExit(f'{log.name} did not reach {pattern}')


jobs = []
if not args.read:
    try:
        server = launch('server', '/Game/Shadyport/Maps/TestZone?Admin?Parque?Kit', '-server', '-NullRHI', f'-port={args.port}')
        jobs.append(server)
        wait(server[1], r'listening on port', 90)
        for name, profile in (('GestureA', 1), ('GestureB', 0)):
            jobs.append(launch(name, f'127.0.0.1:{args.port}?Profile={profile}?ShadyportName={name}?Name={name}?Kit', '-game', '-RenderOffscreen',
                               '-windowed', '-ResX=480', '-ResY=270', '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384', f'-PktLag={args.lag}',
                               *([f'-ShellNetShots={shots}'] if name == 'GestureB' and not args.blind else [])))
        wait(jobs[1][1], r'SHELL_NET role=owner .*falling=1', 150)
        time.sleep(3)
    finally:
        for process, _ in jobs:
            if process.poll() is None:
                process.terminate()
        for process, _ in jobs:
            try:
                process.wait(timeout=60)
            except subprocess.TimeoutExpired:
                print('Um processo do teste demorou a fechar:', process.pid)

failed = []
for name, role in (('GestureA', 'owner'), ('GestureB', 'proxy')):
    content = text(out / f'{name}.log')
    rows = []
    for line in re.findall(rf'SHELL_NET role={role} (.*)', content):
        r = dict(re.findall(r'(\w+)=(\S+)', line))
        rows.append({k: np.array([float(x) for x in v.split(',')]) if ',' in v else float(v) for k, v in r.items()})
    if 'Fatal error' in content or 'Ensure condition failed' in content:
        failed.append(name + ' ensure')
    runs, run = [], []
    for r in rows:
        if r['on']:
            run.append(r)
        elif run:
            runs.append(run)
            run = []
    if run:
        runs.append(run)
    full = max(runs, key=lambda run: run[-1]['clock'] - run[0]['clock'], default=[])
    shown = sum(bool(b['shown']) and not a['shown'] for a, b in zip(full, full[1:]))
    speed = [np.linalg.norm(b['wrist'] - a['wrist']) / max(b['clock'] - a['clock'], 1e-3) for a, b in zip(full, full[1:]) if b['clock'] - a['clock'] > .004]
    # The first shell may be lost at the stop where the observer creates the camera.
    cycles = int(max((r['shells'] for r in full), default=-1)) + 1
    pump = max((r['back'] for r in rows), default=0)
    # Five shots with shells still in the tube, the reload closing, another five and the shot that interrupts the second.
    pulled = [i for i, (a, b) in enumerate(zip(rows, rows[1:])) if a['back'] < 3 <= b['back']]
    strokes = len(pulled)
    # Between two shots in a row the weapon stays up. If it drops, the free hand leaves the fore-end for the hip.
    between = [r['shoot'] for i, j in zip(pulled, pulled[1:]) if rows[j]['clock'] - rows[i]['clock'] < 1.2 for r in rows[i:j]]
    low = min(between, default=0)
    # If the observer already saw the shell inside the weapon when the shot arrived, there is nothing to fall.
    # The phase counts on the time of the last frame, which captures can hold for up to 0.1 s.
    reached = runs[1][-1]['phase'] + (runs[1][-1]['clock'] - runs[1][-2]['clock']) / .55 if len(runs) == 2 and len(runs[1]) > 1 else 0
    fell = any(r['falling'] for r in rows) or (role == 'proxy' and reached >= .81)
    length = full[-1]['clock'] - full[0]['clock'] if full else 0
    print(f'{role}: {len(runs)} reloads, the longest with {cycles} cycles, {shown} shells seen in {length:.2f} s, {strokes} pumps up to {pump:.1f} cm, '
          f'fell={fell}, wrist up to {max(speed, default=0):.0f} cm/s, weapon at shoulder between shots {low:.2f}')
    if low < .99 or cycles != 6 or shown < 5 or len(runs) != 2 or not 3.1 < length < 3.6 or pump < 4 or strokes != 12 or not fell:
        failed.append(role)
if args.read:
    sys.exit('Falharam ' + ', '.join(failed) if failed else 0)
frames = sorted(shots.glob('*.png'))[:48]
if frames:
    sheet = Image.new('RGB', (8 * 240, (len(frames) + 7) // 8 * 135))
    for i, p in enumerate(frames):
        with Image.open(p) as image:
            sheet.paste(image.convert('RGB').resize((240, 135)), (i % 8 * 240, i // 8 * 135))
    sheet.save(out / 'proxy.jpg', quality=88)
elif not args.blind:
    failed.append('no images')
shutil.rmtree(shots)
for name in ('server', 'GestureA', 'GestureB'):
    shutil.rmtree(out / name, ignore_errors=True)
if failed:
    sys.exit('Falharam ' + ', '.join(failed))
print('SHADYPORT_TEST PASS shell_net')
