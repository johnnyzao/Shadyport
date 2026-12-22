"""Machine-wide queue for tests that open Unreal.

    python Tools/RunTest.py -n 3 -- Tests/AlphaNet.ps1 -Port 17994

-n is the most Unreal instances the test keeps open at once. When the limit is
reached the test waits its turn, in order of arrival. Windows the user plays in
do not count. The exit code is the test's own.
"""
import argparse, json, os, subprocess, sys, tempfile, time
from pathlib import Path

LIMIT = 4


def tickets(folder):
    """Live requests, oldest first. Windows refuses to delete a ticket its owner holds open."""
    found = []
    for path in sorted(folder.glob('*.json')):
        try:
            path.unlink()
        except FileNotFoundError:
            pass
        except PermissionError:
            try:
                found.append((path.name, json.loads(path.read_text(encoding='utf-8'))))
            except (OSError, ValueError):
                found.append((path.name, {'running': False, 'n': 0, 'pid': 0, 'what': '?'}))
    return found


def outside(owners):
    """Test instances started without the queue, or left behind by a killed session."""
    # Windows can keep a process listed after it has ended. It no longer runs, so it takes no place.
    query = ("$ended=@(Get-Process UnrealEditor*,Shadyport* -ErrorAction SilentlyContinue | Where-Object HasExited | ForEach-Object Id);"
             "Get-CimInstance Win32_Process | Select-Object ProcessId,ParentProcessId,Name,"
             "@{n='Test';e={$_.ProcessId -notin $ended -and ($_.Name -eq 'UnrealEditor-Cmd.exe' -or ($_.Name -match "
             "'^(UnrealEditor|Shadyport).*\\.exe$' -and $_.CommandLine -match '-unattended'))}} | ConvertTo-Json -Compress")
    run = subprocess.run(['powershell.exe', '-NoProfile', '-Command', query], capture_output=True, text=True, errors='replace')
    rows = {r['ProcessId']: r for r in json.loads(run.stdout)}
    count = 0
    for row in rows.values():
        if not row['Test']:
            continue
        pid, seen = row['ProcessId'], set()
        while pid in rows and pid not in seen and pid not in owners:
            seen.add(pid)
            pid = rows[pid]['ParentProcessId']
        count += pid not in owners
    return count


def command(args):
    kind = Path(args[0]).suffix.lower()
    if kind == '.py':
        return [sys.executable, '-B', *args]
    if kind == '.ps1':
        return ['powershell.exe', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', *args]
    return args


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('-n', type=int, default=1, help='Unreal instances open at once')
    parser.add_argument('--limit', type=int, default=LIMIT, help=argparse.SUPPRESS)
    parser.add_argument('--folder', type=Path, default=Path(tempfile.gettempdir()) / 'Shadyport-TestQueue', help=argparse.SUPPRESS)
    parser.add_argument('--no-scan', action='store_true', help=argparse.SUPPRESS)
    parser.add_argument('command', nargs=argparse.REMAINDER)
    args = parser.parse_args()
    run = args.command[1:] if args.command[:1] == ['--'] else args.command
    if not run or args.n < 1:
        parser.error('give -n and the test to run')
    if os.environ.get('SHADYPORT_IN_QUEUE'):
        return subprocess.call(command(run))  # Already inside a turn.

    # A test above the limit still runs, alone.
    n = min(args.n, args.limit)
    args.folder.mkdir(parents=True, exist_ok=True)
    mine = args.folder / f'{time.time_ns()}-{os.getpid()}.json'
    with open(mine, 'x', encoding='utf-8') as ticket:
        def write(running):
            ticket.seek(0)
            ticket.truncate()
            json.dump({'running': running, 'n': n, 'pid': os.getpid(), 'what': ' '.join(run)[:90]}, ticket)
            ticket.flush()
        write(False)
        told = None
        while True:
            live = tickets(args.folder)
            ahead = [t for name, t in live if name < mine.name and not t['running']]
            busy = sum(t['n'] for _, t in live if t['running'])
            if not ahead and busy + n <= args.limit:
                stray = 0 if args.no_scan else outside({t['pid'] for _, t in live})
                if busy + stray + n <= args.limit:
                    break
                busy += stray
            state = f'Queue: {busy} of {args.limit} test Unreals open, {len(ahead)} ahead. Waiting for {n}.'
            if state != told:
                print(state, flush=True)
                told = state
            time.sleep(0.2 if args.no_scan else 3)
        write(True)
        code = subprocess.call(command(run), env={**os.environ, 'SHADYPORT_IN_QUEUE': '1'})
    mine.unlink(missing_ok=True)
    return code


if __name__ == '__main__':
    sys.exit(main())
