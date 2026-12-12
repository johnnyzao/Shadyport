"""Local Unreal test. Exercise local input, team delivery, replacement and expiry."""
from pathlib import Path
import argparse
import re
import socket
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
ARGS = argparse.ArgumentParser()
ARGS.add_argument('--engine', type=Path, default=Path('E:/EpicGames/UE_5.9'))
ARGS.add_argument('--executable', type=Path, help='Packaged Fuga/Binaries/Win64/Fuga.exe')
OPT = ARGS.parse_args()
LAUNCH = ([OPT.executable.resolve(strict=True)] if OPT.executable else
          [OPT.engine/'Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame-Cmd.exe', ROOT/'Fuga.uproject'])


def run(folder):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1', 0))
        port = sock.getsockname()[1]
    processes = []
    def launch(i):
        address = '/Game/Fuga/Maps/Baia?listen' if i == 0 else f'127.0.0.1:{port}'
        flags = [f'-port={port}', '-MULTIHOME=127.0.0.1'] if i == 0 else []
        processes.append(subprocess.Popen([
            *LAUNCH, address, *flags, '-game', '-nullrhi', '-NoSound',
            '-multiprocess','-NoAssetRegistryCacheWrite','-NoShaderWorker','-NoSaveConfig',
            '-NoLiveCoding','-NoSteam','-NoAnalytics','-NoCrashDialog','-unattended','-nosplash','-nop4',
            '-forcelogflush','-NoLogTimes','-ExecCmds=t.MaxFPS 25',f'-ModelContextProtocolPort={18981+i}',
            '-FugaHUDProbe',f'-UserDir={folder / str(i)}',f'-abslog={folder / f"{i}.log"}',
            f'-FugaTeamProbe={folder / f"{i}.cmd"}'], cwd=ROOT,creationflags=subprocess.CREATE_NO_WINDOW,
            stdout=subprocess.DEVNULL,stderr=subprocess.STDOUT))

    def last(i, tag):
        if processes[i].poll() is not None:
            raise RuntimeError(f'Player {i} exited')
        log = folder / f'{i}.log'
        if not log.exists(): return ''
        with log.open('rb') as f:
            f.seek(max(0,log.stat().st_size-32768))
            lines=f.read().decode('utf-8',errors='replace').splitlines()
        return next((line for line in reversed(lines) if tag in line), '')

    def wait(func, seconds=12):
        end=time.monotonic()+seconds
        while time.monotonic()<end:
            if func(): return
            time.sleep(.2)
        raise AssertionError([last(i,'FUGA_HUD ')+' '+last(i,'FUGA_TEAM ') for i in range(len(processes))])

    def send(i,command):
        temp=folder/f'{i}.tmp'
        temp.write_text('bruma '+command,encoding='ascii')
        temp.replace(folder/f'{i}.cmd')

    def marks():
        return [last(i,'FUGA_HUD ') for i in range(3)]

    def shared():
        a,b,c=marks()
        return ('count=1 own=0' in a and 'count=0' in b and 'count=1 own=1' in c
                and re.search(r'xy=([^ ]+)',a)[1]==re.search(r'xy=([^ ]+)',c)[1])

    try:
        for i,slot in enumerate([0,3,1]):
            launch(i)
            wait(lambda: f'slot={slot} ' in last(i,'FUGA_TEAM '),130)
            print('Connected',i,slot,flush=True)
        wait(lambda: all('humans=3' in last(i,'FUGA_TEAM ') for i in range(3)))
        send(2,'aim')
        wait(shared)
        print('Team only, same coordinates',marks(),flush=True)
        time.sleep(1)
        send(2,'key')
        wait(lambda: all('count=0' in m for m in marks()))
        print('Removed',flush=True)
        time.sleep(1)
        send(2,'aim again')
        wait(shared)
        start=time.monotonic()
        while time.monotonic()-start<15:
            assert shared(),marks()
            time.sleep(.4)
        wait(lambda: all('count=0' in m for m in marks()),20)
        print('PASS expiry, isolation, removal, keyboard and middle click',flush=True)
    finally:
        for process in reversed(processes):
            if process.poll() is None: process.terminate()
            process.wait(15)


if __name__=='__main__':
    output = ROOT / 'output'
    output.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='ping-',dir=output) as directory:
        run(Path(directory))
