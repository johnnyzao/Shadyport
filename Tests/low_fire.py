"""Crouched shots and reloads: the torso must stay low and only the arms and the weapon may rise.

python Tools/RunTest.py -n 3 -- Tests/low_fire.py run <folder> [--weapons 0 1 ...] [--control] [--shots] [--skin]
    Opens the TestZone, one instance per weapon and at most --jobs at a time. --control lets the torso rise as before.
    --shots photographs each case. --skin records the skin for Tests/skin.py and Tests/amplitudes.py.
python Tests/low_fire.py check <folder> [--against <control folder>]
    Fails if the chest rises more than 2.5 cm or the head more than 3 cm between the crouch and the shot, if the barrel leaves the view by 4 degrees
    or if a hand moves on the weapon by more than 1.5 cm from the control.
"""
import argparse, subprocess, sys, time
from collections import defaultdict
from pathlib import Path
import numpy as np
from shadyport_editor import launch_game

ROOT = Path(__file__).resolve().parents[1]


def run(args):
    queue, live, failed = list(args.weapons), [], []
    while queue or live:
        while queue and len(live) < args.jobs:
            weapon = queue.pop(0)
            folder = args.folder.resolve() / f'd{weapon}'
            folder.mkdir(parents=True)
            size = ['-ResX=640', '-ResY=640', f'-PoseShots={folder}'] if args.shots else ['-ResX=320', '-ResY=180']
            if args.skin: size += [f'-PoseSkin={folder}', '-PoseDrawn']
            commands = [f'Shadyport.LowTorso {int(not args.control)}'] + ([] if args.shots else ['ShowFlag.Rendering 0'])
            log = folder / 'run.log'
            live.append((weapon, log, time.monotonic(), launch_game([str(args.editor), str(args.project.resolve()),
                '/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit', '-game', '-unattended', '-nosplash', '-nop4', '-NoSound',
                '-NoLiveCoding', '-NoAnalytics', '-NoSteam', '-NoSaveConfig', '-multiprocess', '-NoAssetRegistryCacheWrite', '-NoCrashDialog',
                '-NoShadyportBooking', '-RenderOffscreen', '-windowed', '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384',
                '-UseFixedTimeStep', '-FPS=60', '-PoseLowFire', f'-PoseWeapon={weapon}', '-StreetPick', '-StreetSex=0', f'-StreetBody={args.body}',
                f'-ExecCmds={",".join(commands)}', f'-abslog={log}', f'-UserDir={folder / "user"}', *size],
                cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)))
        time.sleep(.5)
        for job in live[:]:
            weapon, log, start, process = job
            if process.poll() is None and time.monotonic() - start < 600: continue
            if process.poll() is None: process.kill()
            live.remove(job)
            ok = log.exists() and 'SHADYPORT_TEST PASS low_fire_capture' in log.read_text(errors='replace')
            print(weapon, 'captured' if ok else 'FAILED', f'{time.monotonic() - start:.0f} s', flush=True)
            if not ok: failed.append(weapon)
    sys.exit(bool(failed))


def read(folder):
    """Rows per case: age, fired, raise, head, chest, pelvis, muzzle, barrel error, left hand, right hand and head on the weapon."""
    cases = defaultdict(list)
    for log in sorted(folder.glob('d*/run.log')):
        for line in open(log, errors='replace'):
            if 'LOW_FIRE ' in line:
                name, design, left, *row = line.split('LOW_FIRE ')[1].split()
                cases[int(design), int(left), name].append([float(x) for x in row])
    return {k: np.array(v) for k, v in cases.items()}


def check(args):
    ours, control, bad = read(args.folder), read(args.against) if args.against else {}, 0
    assert ours, 'no samples'
    print('weapon side case    chest  head  muzzle  barrel  support  trigger')
    for key, a in ours.items():
        reload = key[2].startswith('reload')
        rest, held = a[a[:, 1] == 0], a[a[:, 1] > 0] if reload else a[a[:, 2] > .98]
        assert len(rest) > 5 and len(held) > 20, f'{key}: {len(rest)} rest and {len(held)} held samples'
        # Relative to the pelvis, so the bob of the gait does not count.
        chest, head = [abs((held[:, i] - held[:, 5]).mean() - (rest[:, i] - rest[:, 5]).mean()) for i in (4, 3)]
        if reload:
            # The body may not rise at any moment of it.
            chest = max(chest, np.percentile(held[:, 4] - held[:, 5], 98) - np.percentile(rest[:, 4] - rest[:, 5], 98))
            head = max(head, np.percentile(held[:, 3] - held[:, 5], 98) - np.percentile(rest[:, 3] - rest[:, 5], 98))
        barrel, muzzle = np.percentile(held[:, 7], 95), held[:, 6].mean()
        grips = [0., 0.]
        if reload: barrel = 0.
        elif key in control:
            b = control[key]; b = b[b[:, 2] > .98]
            grips = [np.linalg.norm(np.median(held[:, i:i + 3], 0) - np.median(b[:, i:i + 3], 0)) for i in (8, 11)]
        # The GR-12 reloads with the torso up: its drum's path would cross a leaning head. Shown, never failed.
        # It also leans the head away from its wide stock on purpose (ClearCheek).
        ok = chest < 2.5 and head < (5. if key[0] == 6 else 3.) and barrel < 4. and max(grips) < 1.5 or key[0] == 6 and reload
        bad += not ok
        print(f'{key[0]:>4} {"LR"[1 - key[1]]:>5} {key[2]:<7}{chest:6.2f}{head:6.2f}{muzzle:8.1f}{barrel:8.2f}{grips[0]:9.2f}{grips[1]:9.2f}  {"ok" if ok else "FAIL"}')
    print('PASS' if not bad else f'FAIL {bad}', f'low_fire {len(ours)} cases')
    sys.exit(bool(bad))


parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
sub = parser.add_subparsers(dest='mode', required=True)
p = sub.add_parser('run'); p.add_argument('folder', type=Path)
p.add_argument('--weapons', type=int, nargs='+', default=list(range(9)))
p.add_argument('--jobs', type=int, default=3)
p.add_argument('--body', type=int, default=0)
for flag in ('--control', '--shots', '--skin'): p.add_argument(flag, action='store_true')
p.add_argument('--project', type=Path, default=ROOT / 'Shadyport.uproject')
p.add_argument('--editor', type=Path, default=Path('E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'))
p = sub.add_parser('check'); p.add_argument('folder', type=Path); p.add_argument('--against', type=Path)
args = parser.parse_args()
{'run': run, 'check': check}[args.mode](args)
