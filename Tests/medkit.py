"""python Tools/RunTest.py -n 1 -- Tests/medkit.py output/posto-test [--speed 850 --heavy --skin]"""
import argparse
import os
from pathlib import Path
from shadyport_editor import run_game
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('folder', type=Path)
parser.add_argument('--speed', type=int, default=0, choices=[0, 250, 560, 850])
parser.add_argument('--heavy', action='store_true')
parser.add_argument('--skin', action='store_true')
parser.add_argument('--film', action='store_true', help='With --skin, records the skin without measuring it here')
parser.add_argument('--sex', type=int, choices=[0, 1], default=0)
parser.add_argument('--body', type=int, choices=[1, 2], default=2)
parser.add_argument('--mode', choices=['A', 'B', 'C'], default='C',
                    help='A original, B Costelas, C Ombro (o gesto do jogo)')
args = parser.parse_args()
out = args.folder.resolve()
if not os.getenv('SHADYPORT_IN_QUEUE') or not out.is_relative_to((root / 'output').resolve()):
    parser.error('Use Tools/RunTest.py and a new folder inside output/.')
out.mkdir(parents=True)
exe = Path(os.getenv('UE_ROOT') or 'E:/EpicGames/UE_5.9') / 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
command = [str(exe), str(root / 'Shadyport.uproject'), '/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit',
           '-game', '-unattended', '-nosplash', '-nop4', '-NoSound', '-NoLiveCoding', '-NoAnalytics',
           '-NoSteam', '-NoSaveConfig', '-multiprocess', '-NoAssetRegistryCacheWrite', '-NoCrashDialog',
           '-NoShadyportBooking', '-RenderOffscreen', '-windowed', '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384',
           '-UseFixedTimeStep', '-FPS=60', '-ResX=1280', '-ResY=720', '-ShadyportPoseMotionTest', '-PoseMedkit',
           '-PoseDrawn', '-StreetPick', '-LocomotionGASP', f'-StreetSex={args.sex}', f'-StreetBody={args.body}',
           f'-MedkitSpeed={args.speed}', f'-PoseShots={out}', f'-abslog={out / "run.log"}', f'-UserDir={out / "user"}',
           f'-ExecCmds=Shadyport.Medkit {"ABC".index(args.mode)}']
if args.heavy:
    command.append('-MedkitHeavy')
if args.skin:
    command.append(f'-PoseSkin={out}')
with (out / 'stdout.log').open('wb') as stdout:
    run_game(command, cwd=root, stdout=stdout, stderr=subprocess.STDOUT, timeout=360, check=True)
log = (out / 'run.log').read_text(encoding='utf-8', errors='replace')
rows = re.findall(r'POSE_MEDKIT shot=(\d+) age=([\d.]+) speed=([\d.]+) props=(\d+)', log)
print(rows, flush=True)
if len(rows) != 9 or len(list(out.glob('medkit_*.png'))) != 9:
    sys.exit('Missing captures or gesture phases')
if args.speed and max(float(r[2]) for r in rows) < args.speed * .85:
    sys.exit('Requested speed not reached')
expected = {'A': [0]*9, 'B': [4, 4, 4, 4, 3, 3, 2, 2, 0], 'C': [0, 4, 5, 5, 5, 5, 5, 0, 0]}[args.mode]
if [int(r[3]) for r in rows] != expected:
    sys.exit('Prop visibility incorrect')
failed = []
if args.skin and not args.film:
    for name in ('amplitudes', 'skin'):
        with (out / (name + '.log')).open('wb') as report:
            if subprocess.run([sys.executable, '-B', str(root / 'Tests' / (name + '.py')), str(out)],
                              stdout=report, stderr=subprocess.STDOUT).returncode:
                failed.append(name)
if failed:
    sys.exit('Falharam ' + ', '.join(failed))
print('SHADYPORT_TEST PASS medkit', args.mode)
