"""python Tools/RunTest.py -n 1 -- Tests/plate_gesture.py output/placa-test [--mode A]

Films the plate gesture in the TestZone (standing and running, from the front, side and over the shoulder), measures the
joints and the skin and leaves a contact sheet per state. Without --mode it uses the default variant.
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys

from PIL import Image, ImageDraw
from shadyport_editor import run_game

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument('folder', type=Path)
parser.add_argument('--mode', choices=['A', 'B'])
parser.add_argument('--kit', action='store_true', help='Films the medical kit (5 s) instead of the plate')
parser.add_argument('--gesture', choices=['repair', 'cocaine', 'vest', 'pills'], help='Films another gesture that stows and draws the weapon')
parser.add_argument('--film', action='store_true', help='Records the skin without measuring it here')
parser.add_argument('--face', action='store_true', help='Films the head and hand up close, without measuring the skin')
parser.add_argument('--sex', type=int, help='Personagem de rua: 0 homem, 1 mulher')
parser.add_argument('--no-raven', action='store_true', help='Run without the private Raven base: a female profile shows the Inmate')
parser.add_argument('--raven-from', type=Path, help='FitLab.uplugin of a copy of Raven, to view it without touching the original')
parser.add_argument('--exec', default='', help='Comandos de consola extra')
args = parser.parse_args()
out = args.folder.resolve()
if not os.getenv('SHADYPORT_IN_QUEUE') or not out.is_relative_to((root / 'output').resolve()):
    parser.error('Use Tools/RunTest.py and a new folder inside output/.')
shots, skin = out / 'shots', out / 'skin'
shots.mkdir(parents=True)
skin.mkdir()
exe = Path(os.getenv('UE_ROOT') or 'E:/EpicGames/UE_5.9') / 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
command = [str(exe), str(root / 'Shadyport.uproject'), '/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit',
           '-game', '-unattended', '-nosplash', '-nop4', '-NoSound', '-NoLiveCoding', '-NoAnalytics', '-NoSteam',
           '-NoSaveConfig', '-multiprocess', '-NoAssetRegistryCacheWrite', '-NoCrashDialog', '-NoShadyportBooking', '-NoBots',
           '-RenderOffscreen', '-windowed', '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384',
           '-UseFixedTimeStep', '-FPS=30', '-ResX=640', '-ResY=360', '-ShadyportPoseMotionTest', '-PosePlate', '-PoseDrawn',
           f'-PoseShots={shots}', f'-PoseSkin={skin}', f'-abslog={out / "run.log"}', f'-UserDir={out / "user"}']
if args.kit:
    command += ['-PoseSupply=17', '-PoseSupplySeconds=5']
OTHERS = {'repair': (13, 6., (.15, .28, .7, 1.4, 3.5, 5.1, 5.6, 5.95)), 'cocaine': (18, 3.2, (.15, .28, .7, 1.2, 1.6, 2.4, 2.98, 3.15)),
          'vest': (6, 2., (.15, .28, .5, .9, 1.3, 1.6, 1.79, 1.95)),
          'pills': (21, 2., (.15, .28, .45, .62, .8, 1., 1.18, 1.45, 1.79, 1.95))}
times = (.25, 1., 2.6, 4.3, 4.6, 4.9) if args.kit else (.25, .65, 1.1, 1.5, 1.72, 1.9)
if args.gesture:
    supply, seconds, times = OTHERS[args.gesture]
    command += [f'-PoseSupply={supply}', f'-PoseSupplySeconds={seconds}']
if args.face:
    command.append('-PoseFace')
    command[command.index('-FPS=30')] = '-FPS=60'
if args.sex is not None:
    command += ['-StreetPick', f'-StreetSex={args.sex}']
if args.no_raven:
    command.append('-NoRaven')
if args.raven_from:
    command += [f'-PLUGIN={args.raven_from.resolve()}', '-EnablePlugins=FitLab,HairStrands']
if args.exec:
    command.append(f'-ExecCmds={args.exec}')
if args.mode:
    command.append(f'-ExecCmds=Shadyport.PlateB {int(args.mode == "B")}')
with (out / 'stdout.log').open('wb') as stdout:
    run_game(command, cwd=root, stdout=stdout, stderr=subprocess.STDOUT, timeout=360, check=True)
log = (out / 'run.log').read_text(encoding='utf-8', errors='replace')
failed = [] if 'SHADYPORT_TEST PASS plate_capture' in log else ['captura']

for state in ('idle', 'run'):
    sheet = Image.new('RGB', (len(times) * 320, 3 * 200))
    draw = ImageDraw.Draw(sheet)
    for row, view in enumerate(('front', 'side', 'shoulder')):
        case = f'plate_{state}_{view}'
        frames = [(int(f), float(t)) for f, t in re.findall(rf'POSE_PLATE {case} frame=(\d+) t=([-\d.]+)', log)
                  if (shots / f'{case}_{int(f):04d}.png').exists()]
        if not frames:
            failed.append(case)
            continue
        for col, at in enumerate(times):
            frame, t = min(frames, key=lambda x: abs(x[1] - at))
            with Image.open(shots / f'{case}_{frame:04d}.png') as image:
                sheet.paste(image.convert('RGB').resize((320, 180)), (col * 320, row * 200))
            draw.text((col * 320 + 4, row * 200 + 183), f'{view} {t:.2f} s')
    sheet.save(out / f'{state}.jpg', quality=90)

checks = {name: subprocess.Popen([sys.executable, '-B', str(root / 'Tests' / (name + '.py')), str(skin)],
                                 stdout=(out / (name + '.log')).open('wb'), stderr=subprocess.STDOUT)
          for name in (() if args.film or args.face else ('amplitudes', 'skin'))}
failed += [name for name, check in checks.items() if check.wait()]
if failed:
    sys.exit('Falharam ' + ', '.join(failed))
print('SHADYPORT_TEST PASS placa_gesto', args.mode or 'predefinida')
