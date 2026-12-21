"""Cooperative Shadyport build barrier. One local database per project copy."""
import argparse
import ctypes
import os
from pathlib import Path
import sqlite3
import time

ROOT = Path(__file__).resolve().parents[1]
TTL = 3600


def stopped(pid):
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    kernel.OpenProcess.restype = ctypes.c_void_p
    handle = kernel.OpenProcess(0x100000, False, pid)
    if not handle:
        return ctypes.get_last_error() == 87
    try:
        return kernel.WaitForSingleObject(ctypes.c_void_p(handle), 0) == 0
    finally:
        kernel.CloseHandle(ctypes.c_void_p(handle))


def update(root, key, action, task='', owner='', now=None):
    now = time.time() if now is None else now
    folder = root / 'Intermediate' / 'BuildQueue'
    folder.mkdir(parents=True, exist_ok=True)
    db = sqlite3.connect(folder / 'bulk.sqlite', timeout=10)
    try:
        db.execute('BEGIN IMMEDIATE')
        db.execute('CREATE TABLE IF NOT EXISTS sessions (id TEXT PRIMARY KEY, task TEXT, state TEXT, stamp REAL)')
        db.execute('CREATE TABLE IF NOT EXISTS build (owner TEXT)')
        active = db.execute('SELECT owner FROM build').fetchone()
        if active and active[0].startswith('ps:') and stopped(int(active[0][3:])):
            db.execute('DELETE FROM build')
            active = None
        rows = {k: (t, s, ts) for k, t, s, ts in db.execute('SELECT * FROM sessions')}
        current = rows.get(key, ('', '', 0))[1]
        editing = [k for k, (_, s, ts) in rows.items() if s == 'edit' and now-ts < TTL]
        pending = [k for k, (_, s, _) in rows.items() if s == 'ready']
        def save(state):
            db.execute('INSERT OR REPLACE INTO sessions VALUES (?,?,?,?)',
                       (key, task or rows.get(key, ('',))[0], state, now))

        if action == 'status':
            print('BULK' if len(editing + pending) > 1 else 'NORMAL', 'building' if active else '')
            for k, (t, s, ts) in rows.items():
                print(k, s, int((now-ts)/60), 'min', t,
                      '(expired, check its files)' if s == 'edit' and k not in editing else '')
            return 0
        if not key:
            raise ValueError('Pass --session with a stable identifier.')
        if action in ('start', 'live', 'check'):
            # start runs under Build.ps1's per-copy mutex. A previous native
            # owner cannot still hold it. Live Coding has its own explicit end.
            if active and (action != 'start' or active[0].startswith('live:')):
                raise ValueError('Build in progress.')
            if editing and (editing != [key] or pending):
                raise ValueError('Batch pending. Still editing: ' + ', '.join(editing))
            if action == 'check':
                return 0
            if current == 'edit' and key in editing:
                save('ready')
            db.execute('DELETE FROM build')
            db.execute('INSERT INTO build VALUES (?)', (owner,))
        elif action in ('success', 'failure'):
            if not active or active[0] != owner:
                raise ValueError('The owner of the build changed.')
            db.execute('DELETE FROM build')
            db.execute("UPDATE sessions SET state=?, stamp=? WHERE state IN ('ready','fix')",
                       ('test' if action == 'success' else 'fix', now))
        elif action == 'ready':
            if current != 'edit':
                raise ValueError('Register the edit before closing the work.')
            save('ready')
            if active or set(editing) - {key}:
                print('PENDING - check the status before testing.')
            else:
                print('COORDINATOR - run one build or Live Coding now.')
        elif action == 'leave':
            if current == 'ready':
                raise ValueError('Work pending. Confirm the integration before leaving.')
            db.execute('DELETE FROM sessions WHERE id=?', (key,))
            if pending and not (set(editing) - {key}) and not active:
                print('COORDINATOR - build the pending work.')
        else:
            if active and action == 'edit':
                raise ValueError('Build in progress. Wait before editing the root.')
            if action == 'validated' and current != 'test':
                raise ValueError('A successful build is missing.')
            if action == 'preview' and current in ('edit', 'ready'):
                raise ValueError('Close the edit of the root first.')
            save(action)
            if action == 'edit':
                print('BULK' if (set(editing + pending) - {key}) else 'NORMAL')
        db.commit()
        return 0
    finally:
        db.close()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['status', 'edit', 'ready', 'start', 'check', 'success', 'failure',
                                           'validated', 'leave', 'preview', 'live'])
    parser.add_argument('task', nargs='?', default='')
    parser.add_argument('--session', default=os.getenv('CODEX_THREAD_ID') or os.getenv('SHADYPORT_SESSION'))
    parser.add_argument('--root', type=Path, default=ROOT)
    parser.add_argument('--pid', type=int)
    args = parser.parse_args()
    key = args.session or (f'ps:{args.pid}' if args.pid else '')
    try:
        raise SystemExit(update(args.root, key, args.action, args.task,
                                f'ps:{args.pid}' if args.pid else f'live:{key}'))
    except ValueError as exc:
        parser.exit(2, f'{exc}\n')
