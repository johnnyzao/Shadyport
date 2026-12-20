"""Checks the Unreal test queue, the fixed copies and the Build.bat hook. Opens no Unreal."""
import json, os, shutil, subprocess, sys, time, uuid
from pathlib import Path

root = Path(__file__).resolve().parent.parent
work = root / 'output' / f'filas-{uuid.uuid4().hex[:8]}'
env = {k: v for k, v in os.environ.items() if k != 'SHADYPORT_TESTAR'}
runs = []


def ask(name, n, seconds, code=0):
    body = (f"import time,sys;from pathlib import Path;p=Path(r'{work}')/'{name}.txt';"
            f"p.write_text(str(time.time()));time.sleep({seconds});p.write_text(p.read_text()+' '+str(time.time()));sys.exit({code})")
    run = subprocess.Popen([sys.executable, root / 'Tools/Testar.py', '-n', str(n), '--no-scan', '--folder', work / 'queue',
                            '--', sys.executable, '-c', body], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    runs.append(run)
    # Process launch order need not match ticket order on a busy build machine.
    deadline = time.monotonic() + 15
    while run.poll() is None and not any((work / 'queue').glob(f'*-{run.pid}.json')):
        if time.monotonic() >= deadline:
            raise TimeoutError(f'No queue ticket for {name} (PID {run.pid})')
        time.sleep(.025)
    return run


def span(name):
    return [float(x) for x in (work / f'{name}.txt').read_text().split()]


def queue():
    first, second = ask('a', 2, 3), ask('b', 2, 3, 7)
    big, small = ask('c', 9, 1), ask('d', 1, 1)
    assert [r.wait(30) for r in (first, second, big, small)] == [0, 7, 0, 0], 'exit codes'
    a, b, c, d = map(span, 'abcd')
    assert b[0] < a[1], 'two tests within the limit should overlap'
    assert c[0] >= max(a[1], b[1]), 'the limit was exceeded'
    assert d[0] >= c[1], f'the queue must keep the order of arrival: {c=} {d=}'
    killed = ask('e', 4, 5)
    time.sleep(0.5)
    killed.kill()
    assert ask('f', 4, 0).wait(10) == 0, 'a killed session kept its turn'


def copies():
    base = work / 'root'
    for name, text in {'Source/a.cpp': 'one', 'Source/old.cpp': 'x', 'Config/c.ini': 'c', 'Tests/t.py': 't',
                       'Content/map.umap': 'm', 'Shadyport.uproject': '{}'}.items():
        (base / name).parent.mkdir(parents=True, exist_ok=True)
        (base / name).write_text(text)

    def call(*args):
        return subprocess.run([sys.executable, root / 'Tools/Copia.py', '--root', base, *args], capture_output=True, text=True)
    taken = [call('reservar', f'job {i}') for i in range(4)]
    assert [r.returncode for r in taken] == [0, 0, 0, 3], [r.stdout + r.stderr for r in taken]
    one = base / 'output/copias/1'
    assert (one / 'Content/map.umap').read_text() == 'm', 'Content link'
    kept = (one / 'Config/c.ini').stat().st_mtime_ns
    # A change with an old date must still look new to the compiler.
    (base / 'Source/a.cpp').write_text('two')
    os.utime(base / 'Source/a.cpp', (1, 1))
    (base / 'Source/old.cpp').unlink()
    (one / 'Source/mine.cpp').write_text('unsaved work')
    before = time.time() - 1
    assert call('atualizar', '1').returncode == 0
    assert (one / 'Source/a.cpp').read_text() == 'two' and (one / 'Source/a.cpp').stat().st_mtime > before
    assert not (one / 'Source/old.cpp').exists()
    assert (one / 'Config/c.ini').stat().st_mtime_ns == kept, 'unchanged files must keep their date'
    assert [p.read_text() for p in (base / 'output/copias/arquivo').rglob('mine.cpp')] == ['unsaved work']
    assert call('libertar', '1').returncode == 0 and call('reservar', 'next').returncode == 0
    for i in '123':
        os.rmdir(base / 'output/copias' / i / 'Content')  # The link only.
    assert (base / 'Content/map.umap').exists()


def hook():
    def code(tool, **call):
        return subprocess.run([sys.executable, root / '.claude/hooks/compilar.py'], text=True, capture_output=True, encoding='utf-8',
                              input=json.dumps({'tool_name': tool, 'tool_input': call}, ensure_ascii=False)).returncode
    direct = r'cmd //c "E:\UE\Engine\Build\BatchFiles\Build.bat ShadyportEditor Win64 Development -Project=x"'
    assert code('Bash', command=direct) == 2
    assert code('PowerShell', command='& $build ShadyportEditor Win64 Development "-Project=$p"') == 2
    assert code('Write', file_path='output/x/b.sh', content=direct) == 2
    assert code('Write', file_path='Docs/nota.md', content=direct) == 0
    assert code('Bash', command='grep -rn "Build.bat ShadyportEditor Win64 Development" Tools') == 0
    assert code('PowerShell', command='Tools/Compilar.ps1 -Project "cópia/Shadyport.uproject"') == 0


try:
    work.mkdir(parents=True)
    for check in queue, copies, hook:
        check()
        print(check.__name__, 'PASS')
finally:
    for run in runs:
        if run.poll() is None:
            run.kill()
    for link in work.glob('root/output/copias/*/Content'):
        os.rmdir(link)
    time.sleep(0.3)
    shutil.rmtree(work, ignore_errors=True)
