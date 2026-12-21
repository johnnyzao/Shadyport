"""Three fixed project copies, reused by every session so builds stay incremental.

    python Tools/Copies.py reserve "what it is for"   take a free copy and bring it up to date
    python Tools/Copies.py update 2                   bring the root's current source in again
    python Tools/Copies.py release 2                  give it back
    python Tools/Copies.py status

The Portuguese verbs (reservar, atualizar, libertar, estado) still work until the rename ends.

Content is a link to the root's Content: anything saved there changes the root.
"""
import argparse, json, os, shutil, sys, time
from pathlib import Path

# Portuguese verbs from before the English rename. output/copias and RESERVA.json stay: running sessions share them.
VERBS = {'reservar': 'reserve', 'atualizar': 'update', 'libertar': 'release', 'estado': 'status'}
PARTS = 'Source', 'Config', 'Tests', 'Shadyport.uproject'
IDLE_HOURS = 12


def files(base):
    found = {}
    for part in PARTS:
        top = base / part
        for path in ([top] if top.is_file() else top.rglob('*')):
            if path.is_file() and '__pycache__' not in path.parts:
                found[path.relative_to(base)] = path
    return found


def sync(root, copy):
    """Copy by content and stamp changes with the current time, so UnrealBuildTool always
    sees them (an older date would leave a stale object). Replaced files are kept aside."""
    source, target = files(root), files(copy)
    kept = copy.parent / 'arquivo' / f'{copy.name}-{time.strftime("%Y%m%d-%H%M%S")}'
    changed = 0
    for name in sorted(set(source) | set(target)):
        new = source[name].read_bytes() if name in source else None
        old = target[name].read_bytes() if name in target else None
        if new == old:
            continue
        changed += 1
        if old is not None:
            (kept / name).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(target[name], kept / name)
        if new is None:
            target[name].unlink()
        else:
            (copy / name).parent.mkdir(parents=True, exist_ok=True)
            (copy / name).write_bytes(new)
    if not (copy / 'Content').exists():
        import _winapi
        _winapi.CreateJunction(str(root / 'Content'), str(copy / 'Content'))
    print(f'{changed} files updated.' + (f' Previous versions in {kept}' if kept.exists() else ''))


def idle(copy):
    marks = [copy / 'RESERVA.json', *(copy / 'Intermediate/Compilar').glob('*'), *files(copy).values()]
    return (time.time() - max((p.stat().st_mtime for p in marks if p.exists()), default=0)) / 3600


def note(copy):
    try:
        return json.loads((copy / 'RESERVA.json').read_text(encoding='utf-8'))
    except FileNotFoundError:
        return None
    except ValueError:
        return {'para': '?', 'desde': '?'}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parent.parent, help=argparse.SUPPRESS)
    parser.add_argument('action', choices=('reserve', 'update', 'release', 'status', *VERBS))
    parser.add_argument('value', nargs='?')
    args = parser.parse_args()
    args.action = VERBS.get(args.action, args.action)
    base = args.root / 'output' / 'copias'
    copies = [base / str(i) for i in (1, 2, 3)]
    if args.action == 'status':
        for copy in copies:
            held = note(copy)
            print(copy.name, f"{held['para']} (since {held['desde']}, idle {idle(copy):.1f} h)" if held else 'free')
        return 0
    if args.action == 'reserve':
        if not args.value:
            parser.error('say what the copy is for')
        # Copies that were already compiled come first.
        for copy in sorted(copies, key=lambda c: not (c / 'Intermediate').exists()):
            copy.mkdir(parents=True, exist_ok=True)
            mark = copy / 'RESERVA.json'
            if mark.exists() and idle(copy) >= IDLE_HOURS:
                print(f"Copy {copy.name} was idle for {IDLE_HOURS} h. Taking it over from: {note(copy)['para']}")
                mark.unlink(missing_ok=True)
            try:
                with open(mark, 'x', encoding='utf-8') as out:
                    json.dump({'para': args.value, 'desde': time.strftime('%Y-%m-%d %H:%M')}, out, ensure_ascii=False)
            except FileExistsError:
                continue
            try:
                sync(args.root, copy)
            except BaseException:
                mark.unlink(missing_ok=True)
                raise
            print(copy)
            return 0
        print('All three copies are in use:')
        for copy in copies:
            print(' ', copy.name, (note(copy) or {}).get('para'))
        return 3
    copy = base / (args.value or '')
    if copy not in copies or not note(copy):
        parser.error('give the number of a reserved copy')
    if args.action == 'update':
        sync(args.root, copy)
    else:
        (copy / 'RESERVA.json').unlink()
        print(f'Copy {copy.name} is free.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
