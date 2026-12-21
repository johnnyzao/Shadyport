"""Run queued Shadyport RoadLatency cases or audit saved paired walkthrough logs."""
import argparse
import csv
import hashlib
import json
import re
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path


def parse(path):
    raw = path.read_bytes()
    text = raw.decode('utf-16' if raw.startswith((b'\xff\xfe', b'\xfe\xff')) else 'utf-8-sig')
    if 'SHADYPORT_TEST FAIL' in text or any(
        text.count(role + ' SHADYPORT_TEST PASS') != 1 for role in ('host', 'client')
    ):
        raise ValueError('Missing or contradictory peer verdicts')
    events = {}
    models = set()
    for role, model, event, stamp in re.findall(
        r'^(host|client) .*?CHECK (?:road=(\d+) event|local)=(\w+) t=([\d.]+)', text, re.M
    ):
        if model:
            models.add(int(model))
        key = (role if model else 'local', event)
        if key in events:
            raise ValueError(f'Duplicate {key}')
        events[key] = float(stamp)
    if len(models) != 1:
        raise ValueError('Expected one vehicle per paired trace')
    result = {'id': models.pop()}
    for role in ('host', 'client', 'local'):
        for event, key in [('motion', 'gas'), ('turn', 'right'), ('decel', 'brake')]:
            elapsed = events[role, event] - events['client', key]
            if elapsed < 0:
                raise ValueError(f'{role} {event} before {key}')
            result[f'{role}_{event}_ms'] = round(elapsed * 1000)
    for role in ('host', 'client'):
        if events[role, 'stop'] < events[role, 'decel']:
            raise ValueError('Stop before braking')
    checks = re.findall(r'client .*?CHECK acks=(\d+) replay=(\d+) meanCm=([\d.]+) maxCm=([\d.]+) finalCm=([\d.]+)', text)
    if len(checks) != 1 or int(checks[0][0]) < 2:
        raise ValueError('Missing prediction evidence')
    result.update(zip(('acks', 'replay', 'mean_cm', 'peak_cm', 'final_cm'), map(float, checks[0])))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--logs', nargs='+', type=Path, help='Existing paired m<ID>_<one-way lag>.txt files or folders')
    mode.add_argument('--run', nargs='+', help='Garage IDs or all')
    parser.add_argument('--lag', type=int, nargs='+', default=[0, 150], help='Added milliseconds per peer')
    parser.add_argument('--repeat', type=int, default=1)
    parser.add_argument('--port', type=int, default=19620)
    parser.add_argument('--render', action='store_true')
    parser.add_argument('--stress', action='store_true', help='35 ms variance and 3 percent loss per peer')
    args = parser.parse_args()
    root = Path.cwd()
    if not (root/'Shadyport.uproject').is_file():
        parser.error('Run at the Shadyport project root')
    if args.run:
        header = (root/'Source/Shadyport/Gameplay/Vehicles/ShadyportCar.h').read_text(encoding='utf-8-sig')
        ids = re.search(r'GarageCars\[\]\s*=\s*\{([\d,\s]+)\}', header)
        if not ids:
            parser.error('Check the current GarageCars declaration')
        garage = [int(i) for i in ids[1].split(',') if i.strip()]
        selected = args.run if args.run != ['all'] else list(map(str, garage))
        if any(i not in list(map(str, garage)) for i in selected):
            parser.error(f'Expected IDs from {garage}')
        if args.repeat < 1 or any(not 0 <= t <= 200 for t in args.lag):
            parser.error('Use a positive repeat count and lag between 0 and 200')
        cases = [(i, t) for _ in range(args.repeat) for t in args.lag for i in selected]
        if not 1024 <= args.port <= 65535 - len(cases):
            parser.error('Choose an available port range')
        dll = root/'Binaries/Win64/UnrealEditor-Shadyport.dll'
        digest = hashlib.sha256(dll.read_bytes()).hexdigest()
    else:
        paths = [p for item in args.logs for p in (sorted(item.glob('m*_*.txt')) if item.is_dir() else [item])]
        if not paths:
            parser.error('No traces found')
    (root/'output').mkdir(exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix='driving-', dir=root/'output'))
    print(out, flush=True)
    if args.run:
        paths = []
        extra = ' -PktLagVariance=35 -PktLoss=3' if args.stress else ''
        for n, (model, lag) in enumerate(cases):
            if hashlib.sha256(dll.read_bytes()).hexdigest() != digest:
                sys.exit('Build changed. Start a separate comparison.')
            path = out/f'm{model}_{lag}_{n}.txt'
            cmd = [sys.executable, 'Tools/RunTest.py', '-n', '2', '--', 'Tests/Walkthrough.ps1',
                   '-Scenario', 'Coast', '-Pair', '-NoCapture', '-Port', str(args.port+n),
                   '-LagMs', str(lag), '-Extra', f'-RoadInput={model} -RoadLatency{extra}']
            if args.render:
                cmd.append('-Render')
            print(path.name, flush=True)
            path.with_suffix('.json').write_text(json.dumps({'dll': digest, 'command': cmd}, indent=2))
            with path.open('wb') as log:
                code = subprocess.call(cmd, stdout=log, stderr=subprocess.STDOUT)
            if code or hashlib.sha256(dll.read_bytes()).hexdigest() != digest:
                sys.exit(f'Walkthrough failed or build changed. Inspect {path}')
            paths.append(path)
    rows = []
    errors = []
    for path in paths:
        try:
            row = parse(path)
            match = re.fullmatch(r'm(\d+)_(\d+)(?:_\d+)?', path.stem)
            if not match or int(match[1]) != row['id']:
                raise ValueError('Expected matching m<ID>_<one-way lag>[_trial].txt')
            rows.append(dict(trace=str(path), added_rtt_ms=2*int(match[2]), **row))
        except (ValueError, KeyError, OSError) as exc:
            errors.append(f'{path}: {exc}')
    if rows:
        with (out/'results.csv').open('w', newline='', encoding='utf-8') as fp:
            writer = csv.DictWriter(fp, fieldnames=rows[0])
            writer.writeheader()
            writer.writerows(rows)
    if errors:
        (out/'invalid.txt').write_text('\n'.join(errors), encoding='utf-8')
        sys.exit('\n'.join(errors))
    for delay in sorted({r['added_rtt_ms'] for r in rows}):
        group = [r for r in rows if r['added_rtt_ms'] == delay]
        print(f'{delay} ms added RTT, n={len(group)}')
        for metric in ('local_turn_ms','local_decel_ms','client_turn_ms','client_decel_ms','peak_cm','final_cm'):
            values = [r[metric] for r in group]
            print(f'  {metric} median={statistics.median(values):g} max={max(values):g}')


if __name__ == '__main__':
    main()
