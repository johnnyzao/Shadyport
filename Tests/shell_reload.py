"""python Tools/RunTest.py -n 1 -- Tests/shell_reload.py output/<folder> [--case six] [--view close|hand|front|side] [--skin]

Films the R-880 reload in the TestZone, shell by shell, and the AWX bolt, on both shoulders. Measures on every
frame the hand's contact with the shell and with the forend, the entry into the port and the wrist jumps, and leaves
a contact sheet per case. With --skin it also runs Tests/skin.py and Tests/amplitudes.py.
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw
from shadyport_editor import run_game

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument('folder', type=Path)
parser.add_argument('--project', type=Path, default=root / 'Shadyport.uproject', help='Project of an isolated copy')
parser.add_argument('--case')
parser.add_argument('--view', choices=['close', 'hand', 'front', 'side'], default='close')
parser.add_argument('--skin', action='store_true', help='Measures the skin and the joints')
parser.add_argument('--every', type=int, default=5, help='With --skin, measures one frame in every N')
parser.add_argument('--joints', action='store_true', help='Measures only the joints')
parser.add_argument('--blind', action='store_true', help='Only measures, without images')
parser.add_argument('--sound', action='store_true', help='Opens the audio device and checks one pump sound per stroke, on its contacts')
parser.add_argument('--fps', type=int, default=60)
parser.add_argument('--keep', action='store_true', help='Keeps the individual frames')
parser.add_argument('--tune', nargs='*', default=[], help='Provisional values, for example ShellClip=.1')
args = parser.parse_args()
out = args.folder.resolve()
if not os.getenv('SHADYPORT_IN_QUEUE') or not out.is_relative_to((root / 'output').resolve()):
    parser.error('Use Tools/RunTest.py and a new folder inside output/.')
shots, skin = out / 'shots', out / 'skin'
shots.mkdir(parents=True)
exe = Path(os.getenv('UE_ROOT') or 'E:/EpicGames/UE_5.9') / 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
command = [str(exe), str(args.project.resolve()), '/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit',
           '-game', '-unattended', '-nosplash', '-nop4', *([] if args.sound else ['-NoSound']), '-NoLiveCoding', '-NoAnalytics', '-NoSteam',
           '-NoSaveConfig', '-multiprocess', '-NoAssetRegistryCacheWrite', '-NoCrashDialog', '-NoShadyportFicha', '-NoBots',
           '-RenderOffscreen', '-windowed', '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384',
           '-UseFixedTimeStep', f'-FPS={args.fps}', '-ResX=640', '-ResY=360', '-ShadyportPoseMotionTest', '-PoseShells', '-PoseDrawn',
           f'-ShellView={args.view}', f'-abslog={out / "run.log"}', f'-UserDir={out / "user"}',
           *('-' + t for t in args.tune)]
if not args.blind:
    command.append(f'-PoseShots={shots}')
if args.case:
    command.append(f'-ShellCase={args.case}')
if args.skin or args.joints:
    skin.mkdir()
    command.append(f'-PoseSkin={skin}')
with (out / 'stdout.log').open('wb') as stdout:
    # An isolated copy has its own DLL and does not go through the root's startup barrier.
    start = run_game if args.project.resolve() == root / 'Shadyport.uproject' else subprocess.run
    start(command, cwd=root, stdout=stdout, stderr=subprocess.STDOUT, timeout=900, check=True)
log = (out / 'run.log').read_text(encoding='utf-8', errors='replace')
failed = [] if 'SHADYPORT_TEST PASS shell_reload' in log else ['ammo']

cases = {}
for name, line in re.findall(r'SHELL_FRAME (\w+) (.*)', log):
    row = {}
    for key, value in re.findall(r'(\w+)=(\S+)', line):
        numbers = [float(v) for v in value.split(',')]
        row[key] = np.array(numbers) if len(numbers) > 1 else numbers[0]
    cases.setdefault(name, []).append(row)
if not cases:
    sys.exit('No frames: see ' + str(out / 'run.log'))


def gap(p, a, b, axis, centre, half, radius):
    """Distance from a finger's skin (segment a-b) to the shell, a cylinder with 'half' as half-length."""
    best = 99.
    for t in np.linspace(0, 1, 9):
        d = a + (b - a) * t - centre
        along = np.clip(d @ axis, -half, half)
        best = min(best, np.linalg.norm(d - axis * along) - radius - p)
    return best


SEATED, GATE = .92, .74


def slab(p, a, b, centre, inverse, half=(5.2, 1.9, 3.3)):
    """Distance from a finger's skin (segment a-b) to the AWX magazine well."""
    best = 99.
    for t in np.linspace(0, 1, 9):
        q = np.abs(inverse @ (a + (b - a) * t - centre)) - half
        best = min(best, np.linalg.norm(np.maximum(q, 0)) + min(q.max(), 0) - p)
    return best


def unturn(q):
    x, y, z, w = q
    return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]]).T


def magazine(rows):
    """Contacts, hand slip over the magazine and distance between the hand and the modelled part."""
    fingers, thumbs, slip, off, stock = [], [], [], 0., 0.
    hold = None
    for r in rows:
        if not r['on'] or r['weight'] < .995 or not (.12 < r['phase'] < .2 or .43 < r['phase'] < .72):
            continue
        if r['phase'] < .2 or hold is None and r['phase'] > .43:
            hold = hold if r['phase'] < .2 else None
        inv, c = unturn(r['turn']), r['shell']
        tip = lambda f: r[f + '_03'] + (r[f + '_03'] - r[f + '_02']) * .8
        near = lambda f, p: min(slab(p, r[f + '_02'], r[f + '_03'], c, inv), slab(p, r[f + '_03'], tip(f), c, inv))
        fingers.append(min(near(f, .95) for f in ('index', 'middle', 'ring', 'pinky')))
        thumbs.append(near('thumb', 1.05))
        axis = inv @ (r['index_01'] - r['hand'])
        palm = inv @ (r['hand'] - c)
        key = r['phase'] < .2
        if hold is None or hold[0] != key:
            hold = (key, palm, axis)
        slip.append((np.linalg.norm(palm - hold[1]), np.degrees(np.arccos(np.clip(axis @ hold[2] / np.linalg.norm(axis) / np.linalg.norm(hold[2]), -1, 1)))))
        off = max(off, np.linalg.norm(r['piece'] - c) if r['drawn'] else 0 if .2 < r['phase'] < .43 else 99)
        # The weapon box: X 4..42, Y +-3.1, above Z 0. Counts the fingertips.
        for f in ('thumb', 'index', 'middle', 'ring', 'pinky'):
            t = tip(f)
            if 4 < t[0] < 42 and abs(t[1]) < 3.1:
                stock = max(stock, min(t[2] + .8, 3.1 - abs(t[1])))
    return fingers, thumbs, slip, off, stock


def pump_sound(name, rows):
    """The take knocks .167 s after it starts, with the fore-end back, and .208 s later, with it closed. Returns what failed."""
    began = [b['t'] for a, b in zip(rows, rows[1:]) if b['sound'] and b['sound'] != a['sound']]
    opened = [b['t'] for a, b in zip(rows, rows[1:]) if a['back'] < 4.45 <= b['back']]
    closed = [b['t'] for a, b in zip(rows, rows[1:]) if a['back'] > .05 >= b['back']]
    print(f'{name:12} {len(began)} sounds for {len(opened)} strokes')
    if not opened or not len(began) == len(opened) == len(closed):
        return [name + ' pump sound count']
    off = [(s + .167 - o, s + .375 - c) for s, o, c in zip(began, opened, closed)]
    print(' ' * 12, 'off the contacts by', ', '.join(f'{1000 * a:+.0f}/{1000 * b:+.0f} ms' for a, b in off))
    return [name + ' pump sound late'] if max(abs(v) for pair in off for v in pair) > .05 else []


def pump_shots(name, rows):
    """One pump per shot, with the hand on the forend and no shell in sight. Returns what failed."""
    wrong = []
    fired = [b['t'] for a, b in zip(rows, rows[1:]) if b['ammo'] < a['ammo'] and b['t'] > .1]
    wanted = 1 if name.startswith('shotcut') else 4
    if len(fired) != wanted:
        return [f'{name} fired {len(fired)} shots instead of {wanted}']
    pulls = [b['t'] for a, b in zip(rows, rows[1:]) if a['back'] < 4 <= b['back']]
    # The hand may come from a shell that the shot cut. From then on there is only the forend.
    after = [r for r in rows if r['t'] > fired[0] + (.28 if wanted == 1 else 0)]
    if any(r['on'] or r['weight'] > 0 for r in after):
        wrong.append(name + ' hand at the belt')
    if any((r['shown'] or r['drawn']) and not r['falling'] for r in after):
        wrong.append(name + ' cartucho')
    ends = fired[1:] + [rows[-1]['t']]
    if len(pulls) != wanted or any(not a < p < b for a, p, b in zip(fired, pulls, ends)) or rows[-1]['back'] > 0:
        wrong.append(f'{name} {len(pulls)} bombadas em {wanted} tiros')
    # In weapon space, the hand plus the forend recoil is always the same point.
    held = np.array([r['hand'] + (r['back'], 0, 0) for f in fired for r in rows if f + .28 <= r['t'] <= f + .66])
    slip = np.linalg.norm(held - np.median(held, axis=0), axis=1).max()
    if slip > 1:
        wrong.append(name + ' hand off the forend')
    # Between shots the weapon stays at the shoulder: if it drops, the free hand falls to the hip as if reaching for a shell.
    if min(r['shoot'] for r in rows if fired[0] + .28 <= r['t'] <= fired[-1] + .6) < .99:
        wrong.append(name + ' hand lets go of the forend between shots')
    # Only the pump: the weapon rising to the shoulder and returning to high is from any shot.
    jump = max(np.linalg.norm(b['wrist'] - 2 * a['wrist'] + z['wrist']) for z, a, b in zip(rows, rows[1:], rows[2:])
               if any(f + .28 <= z['t'] and b['t'] <= f + .68 for f in fired))
    if jump > 5.2 * (60 / args.fps) ** 2:
        wrong.append(name + ' salto')
    print(f'{name:12} {len(fired)} tiros, {len(pulls)} bombadas aos {", ".join(f"{p - f:.2f}" for f, p in zip(fired, pulls))} s, '
          f'hand at {slip:.2f} cm from the forend, jump {jump:.2f} cm')
    return wrong


def bolt_shots(name, rows):
    """One bolt cycle per shot of the AWX, over before the next one, and no reload with rounds left. Returns what failed."""
    wrong = []
    fired = [b['t'] for a, b in zip(rows, rows[1:]) if b['ammo'] < a['ammo'] and b['t'] > .1]
    cycles = [b['t'] for a, b in zip(rows, rows[1:]) if a['bolt'] < .99 <= b['bolt']]
    if len(fired) != 3 or rows[-1]['ammo'] != 2:
        return [f'{name} fired {len(fired)} shots, {rows[-1]["ammo"]:.0f} rounds left']
    ends = fired[1:] + [rows[-1]['t']]
    if len(cycles) != 3 or any(not a < c < b for a, c, b in zip(fired, cycles, ends)):
        wrong.append(f'{name} {len(cycles)} bolt cycles in 3 shots')
    if any(r['on'] or r['until'] > 0 for r in rows if r['t'] > fired[0]):
        wrong.append(name + ' reloaded with rounds left')
    if any(r['bolt'] > 0 for r in rows for f in fired if f + 1.2 <= r['t'] <= f + 1.48):
        wrong.append(name + ' bolt late for the next shot')
    if min(r['shoot'] for r in rows if fired[0] + .28 <= r['t'] <= fired[-1] + 1.1) < .99:
        wrong.append(name + ' weapon drops during the cycle')
    jump = max(np.linalg.norm(b['wrist'] - 2 * a['wrist'] + z['wrist']) for z, a, b in zip(rows, rows[1:], rows[2:])
               if any(f + .2 <= z['t'] and b['t'] <= f + 1.25 for f in fired))
    if jump > 7.5 * (60 / args.fps) ** 2:
        wrong.append(name + ' jump')
    print(f'{name:12} {len(fired)} shots, {len(cycles)} bolt cycles, free hand jump {jump:.2f} cm')
    return wrong


print(f'{"caso":10} {"dedos":>12} {"polegar":>12} {"fora":>6} {"salto cm":>9} {"em t":>6} {"arma cm":>8}')
for name, rows in cases.items():
    if name.startswith('cycle'):
        failed += bolt_shots(name, rows)
        continue
    if args.sound:
        failed += pump_sound(name, rows)
    if name.startswith('shot'):
        failed += pump_shots(name, rows)
        continue
    fingers, thumbs, outside = [], [], 0
    for r in rows:
        if r['shown'] and not r['falling'] and r['weight'] > .99 and r['phase'] < GATE:
            c, n = r['shell'], r['nose']
            tip = lambda f: r[f + '_03'] + (r[f + '_03'] - r[f + '_02']) * .8
            fingers.append(min(gap(.95, r[f + '_02'], r[f + '_03'], n, c, 3.1, 1.05) for f in ('index', 'middle')))
            fingers[-1] = min(fingers[-1], *(gap(.95, r[f + '_03'], tip(f), n, c, 3.1, 1.05) for f in ('index', 'middle')))
            thumbs.append(min(gap(1.05, r['thumb_02'], r['thumb_03'], n, c, 3.1, 1.05), gap(1.05, r['thumb_03'], tip('thumb'), n, c, 3.1, 1.05)))
        if r['shown'] != (r['drawn'] == (1 if name.startswith('bolt') else 2)):
            outside += 1
        # After the port, the shell must be entirely inside the box.
        if r['shown'] and not name.startswith('bolt') and not r['falling'] and r['phase'] > SEATED + .01 and not (14 < r['shell'][0] - 3.4 and r['shell'][2] - 1.2 > -2.2):
            outside += 1
    if name.startswith('bolt'):
        fingers, thumbs, slip, off, stock = magazine(rows)
        if slip:
            print(f'{name}: slip {max(s[0] for s in slip):.1f} cm and {max(s[1] for s in slip):.0f} degrees, part at {off:.2f} cm from the hand, fingers {stock:.1f} cm on the stock')
            if off > .3:
                failed.append(name + ' carregador solto')
    # The weapon returns to high as after any shot: that descent from the firing pose is not part of this gesture.
    end = next((i for i, r in enumerate(rows) if r['t'] > .5 and rows[i - 1]['shoot'] >= .999 > r['shoot']), len(rows))
    if name.startswith('bolt'):
        end = next((i for i, r in enumerate(rows) if r['t'] > .5 and r['until'] <= 0), len(rows))
    rows = rows[:end]
    speed = [(np.linalg.norm((b['wrist'] - a['wrist']) - (a['wrist'] - z['wrist'])), b['t']) for z, a, b in zip(rows, rows[1:], rows[2:])]
    gun = max(np.linalg.norm((b['gun'] - a['gun']) - (a['gun'] - z['gun'])) for z, a, b in zip(rows, rows[1:], rows[2:]))
    jump, when = max(speed)
    span = lambda v: f'{min(v):.1f}..{max(v):.1f}' if v else '-'
    print(f'{name:10} {span(fingers):>12} {span(thumbs):>12} {outside:6} {jump:9.2f} {when:6.2f} {gun:8.2f}')
    # A body without mesh or out of view gives all zeros: an empty capture never passes.
    travel = np.ptp([r['wrist'] for r in rows], axis=0).max()
    if travel < 10 or max(np.linalg.norm(r['hand'] - r['index_03']) for r in rows) < 5:
        failed.append(name + ' body not evaluated')
    if (not fingers or not any(r['on'] for r in rows) or not any(r['shown'] for r in rows)):
        failed.append(name + ' no contacts')
    if outside:
        failed.append(name + ' cartucho')
    if fingers and (max(fingers) > .6 or min(fingers) < -1.2):
        failed.append(name + ' dedos')
    # On a 0.16 s reach to the belt the wrist accelerates up to 5 cm per frame^2 at 60 Hz. A snap goes far beyond that.
    if jump > (7.5 if name.startswith('bolt') else 5.2) * (60 / args.fps) ** 2:
        failed.append(name + ' salto')

if not args.blind:
    for name, rows in cases.items():
        files = {int(p.stem.rsplit('_', 1)[1]): p for p in shots.glob(name + '_*.png') if re.fullmatch(name + r'_-?\d+', p.stem)}
        files = {t: p for t, p in files.items() if t >= 0}
        # O primeiro ciclo quase todo e, nos seis, a passagem, o fim e a bombada.
        last = max(files)
        times = list(np.linspace(0, 550, 12)) + list(np.linspace(600, min(last, 1150), 12))
        if last > 4000:
            times += list(np.linspace(2750, 4200, 24))
        elif last > 1900:
            times += list(np.linspace(1200, last, 12))
        sheet = Image.new('RGB', (6 * 320, (len(times) + 5) // 6 * 196))
        draw = ImageDraw.Draw(sheet)
        for i, t in enumerate(times):
            # The image requested at a frame shows the pose of the next one.
            key = min(files, key=lambda k: abs(k - t))
            x, y = i % 6 * 320, i // 6 * 196
            with Image.open(files[key]) as image:
                sheet.paste(image.convert('RGB').resize((320, 180)), (x, y))
            draw.text((x + 4, y + 182), f'{name} {key / 1000:.3f} s')
        sheet.save(out / f'{name}.jpg', quality=88)
        try:
            import cv2
            film = cv2.VideoWriter(str(out / f'{name}.mp4'), cv2.VideoWriter_fourcc(*'mp4v'), args.fps, (640, 360))
            for t in sorted(files):
                film.write(cv2.resize(cv2.imread(str(files[t])), (640, 360)))
            film.release()
        except ImportError:
            pass
if not args.keep:
    shutil.rmtree(shots)

def measure_skin():
    """Tests/skin.py takes seconds per frame: splits one in every --every across six processes."""
    import struct
    data, spans, o = (skin / 'skin.bin').read_bytes(), [], 0
    while o < len(data):
        start = o
        o += 32 + 72 * int(struct.unpack_from('f', data, o + 28)[0])
        o += 4 + 12 * int(struct.unpack_from('f', data, o)[0])
        o += 4 + 48 * int(struct.unpack_from('f', data, o)[0])
        spans.append((start, o))
    spans, jobs = spans[::args.every], []
    for n in range(min(6, len(spans))):
        part = skin / f'part{n}'
        part.mkdir()
        for source in skin.glob('*.txt'):
            shutil.copy(source, part)
        (part / 'skin.bin').write_bytes(b''.join(data[a:b] for a, b in spans[n::6]))
        jobs.append(subprocess.Popen([sys.executable, '-B', str(root / 'Tests/skin.py'), str(part)],
                                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace',
                                     env={**os.environ, 'OMP_NUM_THREADS': '1', 'OPENBLAS_NUM_THREADS': '1', 'PYTHONIOENCODING': 'utf-8'}))
    texts = [job.communicate()[0] for job in jobs]
    (out / 'skin.log').write_text('\n'.join(texts), encoding='utf-8')
    return bool(jobs) and not any(job.returncode for job in jobs)


if args.skin or args.joints:
    with open(out / 'amplitudes.log', 'w', encoding='utf-8') as report:
        if subprocess.run([sys.executable, '-B', str(root / 'Tests/amplitudes.py'), str(skin), '--passo', '.1',
                           '--serie', ','.join(k + s for s in ('_l', '_r') for k in ('punho_flexao', 'punho_desvio', 'punho_pronacao', 'ombro_rotacao'))], stdout=report, stderr=subprocess.STDOUT).returncode:
            failed.append('amplitudes')
    if args.skin and not measure_skin():
        failed.append('skin')
    shutil.rmtree(skin)
shutil.rmtree(out / 'user', ignore_errors=True)
if failed:
    sys.exit('Falharam ' + ', '.join(failed))
print('SHADYPORT_TEST PASS shell_reload')
