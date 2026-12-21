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
    folder = root / 'Intermediate' / 'Compilar'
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
        editing = [k for k, (_, s, ts) in rows.items() if s == 'editar' and now-ts < TTL]
        pending = [k for k, (_, s, _) in rows.items() if s == 'pronto']
        def save(state):
            db.execute('INSERT OR REPLACE INTO sessions VALUES (?,?,?,?)',
                       (key, task or rows.get(key, ('',))[0], state, now))

        if action == 'estado':
            print('BULK' if len(editing + pending) > 1 else 'NORMAL', 'em compilacao' if active else '')
            for k, (t, s, ts) in rows.items():
                print(k, s, int((now-ts)/60), 'min', t,
                      '(expirada, verificar ficheiros)' if s == 'editar' and k not in editing else '')
            return 0
        if not key:
            raise ValueError('Indica --sessao com um identificador estavel.')
        if action in ('inicio', 'live', 'verificar'):
            # inicio runs under Build.ps1's per-copy mutex. A previous native
            # owner cannot still hold it. Live Coding has its own explicit end.
            if active and (action != 'inicio' or active[0].startswith('live:')):
                raise ValueError('Compilacao em curso.')
            if editing and (editing != [key] or pending):
                raise ValueError('Lote pendente. Ainda a editar: ' + ', '.join(editing))
            if action == 'verificar':
                return 0
            if current == 'editar' and key in editing:
                save('pronto')
            db.execute('DELETE FROM build')
            db.execute('INSERT INTO build VALUES (?)', (owner,))
        elif action in ('sucesso', 'falha'):
            if not active or active[0] != owner:
                raise ValueError('O responsavel da compilacao mudou.')
            db.execute('DELETE FROM build')
            db.execute("UPDATE sessions SET state=?, stamp=? WHERE state IN ('pronto','corrigir')",
                       ('testar' if action == 'sucesso' else 'corrigir', now))
        elif action == 'pronto':
            if current != 'editar':
                raise ValueError('Regista a edicao antes de fechar o trabalho.')
            save('pronto')
            if active or set(editing) - {key}:
                print('PENDENTE - consultar estado antes de testar.')
            else:
                print('COORDENADOR - executar uma compilacao ou Live Coding agora.')
        elif action == 'sair':
            if current == 'pronto':
                raise ValueError('Trabalho pendente. Confirma a integracao antes de sair.')
            db.execute('DELETE FROM sessions WHERE id=?', (key,))
            if pending and not (set(editing) - {key}) and not active:
                print('COORDENADOR - compilar o trabalho pendente.')
        else:
            if active and action == 'editar':
                raise ValueError('Compilacao em curso. Aguarda antes de editar a raiz.')
            if action == 'validado' and current != 'testar':
                raise ValueError('Falta uma compilacao bem sucedida.')
            if action == 'preview' and current in ('editar', 'pronto'):
                raise ValueError('Fecha primeiro a edicao da raiz.')
            save(action)
            if action == 'editar':
                print('BULK' if (set(editing + pending) - {key}) else 'NORMAL')
        db.commit()
        return 0
    finally:
        db.close()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    # English verbs since the rename. The stored states keep their Portuguese values: running sessions share the database.
    verbs = {'status': 'estado', 'edit': 'editar', 'ready': 'pronto', 'start': 'inicio', 'check': 'verificar',
             'success': 'sucesso', 'failure': 'falha', 'validated': 'validado', 'leave': 'sair'}
    parser.add_argument('action', choices=[*verbs, 'preview', 'live', *verbs.values()])
    parser.add_argument('task', nargs='?', default='')
    parser.add_argument('--sessao', default=os.getenv('CODEX_THREAD_ID') or os.getenv('SHADYPORT_SESSION'))
    parser.add_argument('--root', type=Path, default=ROOT)
    parser.add_argument('--pid', type=int)
    args = parser.parse_args()
    args.action = verbs.get(args.action, args.action)
    key = args.sessao or (f'ps:{args.pid}' if args.pid else '')
    try:
        raise SystemExit(update(args.root, key, args.action, args.task,
                                f'ps:{args.pid}' if args.pid else f'live:{key}'))
    except ValueError as exc:
        parser.exit(2, f'{exc}\n')
