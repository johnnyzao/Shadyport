"""Rendered two-client TestZone regression for remote running during gunfire."""
import argparse
import os
import time
from pathlib import Path
import carry_testzone as zone


def check(folder, capture=True):
    for peer in ('GestureA', 'GestureB'):
        log = zone.read(folder / (peer + '.log'))
        assert not any(e in log for e in ('Ensure condition failed', 'Fatal error', 'Network Failure'))
        rows = [list(map(float, s.split('RUN_FIGHT ')[1].split()))
                for s in log.splitlines() if 'RUN_FIGHT ' in s]
        assert rows and rows[-1][0] >= 14
        # Time, speed, movement mode, clip, shot age, raised, hands relative
        # to head, ankles above floor, stride, capsule Z, head Z, ammo, HP.
        # A long frame can deliver the first shot and the first stride together
        # before 1.5 s. Include every moving sample, also after the final input.
        moving = [r for r in rows if r[1] > 200]
        shots = [r for r in moving if 0 <= r[4] < .25]
        images = list((folder / peer).glob('fight_*.png'))
        print(peer, len(rows), 'frames,', len(moving), 'moving,', len(shots),
              'moving near a remote shot,', len(images), 'captures, ammo',
              rows[0][13], rows[-1][13], 'HP', rows[0][14], rows[-1][14], flush=True)
        assert len(shots) > 10 and rows[-1][13] < rows[0][13]
        if capture:
            assert len(images) > 10
        assert any(r[1] > 330 for r in shots) and any(r[5] for r in shots)
        print('clips', sorted(set(r[3] for r in moving)), 'max hand vs head',
              max(max(r[6:8]) for r in moving), 'max lower ankle',
              max(min(r[8:10]) for r in moving), flush=True)
        for r in moving:
            assert r[3] not in (14, 15, 16, 25, 26, 27), (peer, 'air clip', r)
            assert max(r[6:8]) < 0, (peer, 'hand above head', r)
            assert abs(r[11]) < 10, (peer, 'unexpected vertical displacement', r)
        assert rows[-1][14] < rows[0][14], (peer, 'no incoming damage')
        # A direction change carries the previous normalized stride into the
        # new clip. Check continuous motion, including repeated clip switches.
        last_step = rows[0]
        for prev, r in zip(rows, rows[1:]):
            if min(prev[1], r[1]) <= 200 or r[10] != prev[10] or r[0]-prev[0] > .1:
                last_step = r
            else:
                assert r[0] - last_step[0] < .15, (peer, 'frozen stride', r)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--distance', type=int, default=1200)
    parser.add_argument('--lag', type=int, default=0)
    parser.add_argument('--incoming-lag', type=int, default=0, help='Additional incoming latency in ms')
    parser.add_argument('--loss', type=int, choices=range(101), default=0, metavar='PERCENT',
                        help='Independent incoming and outgoing packet loss per client')
    parser.add_argument('--port', type=int, default=18473)
    parser.add_argument('--check', type=Path)
    parser.add_argument('--no-capture', action='store_true',
                        help='Keep rendering and per-frame bone sampling without screenshot readback stalls')
    args = parser.parse_args()
    if args.check:
        check(args.check, not args.no_capture)
        raise SystemExit
    args.editor = Path(os.environ['UE_ROOT']) / 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    args.project = zone.ROOT / 'Shadyport.uproject'
    args.full_skin = False
    zone.args_cli = args
    folder = zone.ROOT / 'output' / time.strftime('runner-fight-%Y%m%d-%H%M%S')
    folder.mkdir()
    print(folder, flush=True)
    common = ['-NoBots', '-ShadyportGestureNet', '-RunnerFight', f'-FightRange={args.distance}',
              '-forcelogflush', '-ExecCmds=t.MaxFPS 60']
    jobs = []
    network = dict(PktLag=args.lag, PktIncomingLagMin=args.incoming_lag,
                   PktIncomingLagMax=args.incoming_lag, PktLoss=args.loss, PktIncomingLoss=args.loss)
    flags = [f'-{key}={value}' for key, value in network.items() if value]
    try:
        jobs.append(zone.launch(folder, 'server', zone.TESTZONE, '-server', '-NullRHI',
                                f'-port={args.port}', *common))
        zone.wait_for(jobs[0], rf'GameNetDriver.*listening on port {args.port}\b')
        for name in ('GestureB', 'GestureA'):
            (folder / name).mkdir()
            profile = int(name == 'GestureA')
            url = f'127.0.0.1:{args.port}?Profile={profile}?ShadyportName={name}?Name={name}?Kit'
            capture = [] if args.no_capture else [f'-FightCapture={folder/name}']
            jobs.append(zone.launch(folder, name, url, '-game', *zone.gpu(1280, 720),
                                    *common, *flags, *capture))
            zone.wait_for(jobs[-1], r'Load map complete /Game/Shadyport/Maps/TestZone')
        for job in jobs[1:]:
            zone.wait_for(job, r'RUN_FIGHT 14\.')
    finally:
        for job in reversed(jobs):
            zone.stop(job)
    for _, path in jobs[1:]:
        log = zone.read(path)
        for key, value in network.items():
            if value:
                assert f'LogNet: {key} set to {value}' in log, (path, key, value)
    check(folder, not args.no_capture)
