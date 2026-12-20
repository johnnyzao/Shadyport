"""Local Unreal test for fixed pings in the training simulation and team delivery over LAN."""
from pathlib import Path
from shadyport_editor import launch_game
import argparse
import re
import socket
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
ARGS = argparse.ArgumentParser()
ARGS.add_argument('--engine', type=Path, default=Path('E:/EpicGames/UE_5.9'))
ARGS.add_argument('--executable', type=Path, help='Packaged Shadyport/Binaries/Win64/Shadyport.exe')
ARGS.add_argument('--dock', action='store_true', help='Exercise the Doca 09 training simulation')
OPT = ARGS.parse_args()
LAUNCH = ([OPT.executable.resolve(strict=True)] if OPT.executable else
          [OPT.engine/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe', ROOT/'Shadyport.uproject'])


def run(folder):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1', 0))
        port = sock.getsockname()[1]
    processes = []
    def launch(i):
        if OPT.dock:
            address = '/Game/Shadyport/Maps/PortoGaia?Admin?Simulacao?Profile=1'
            flags = []
        else:
            address = '/Game/Shadyport/Maps/TestZone?Admin?Parque?listen' if i == 0 else f'127.0.0.1:{port}'
            address += f"?Profile={int(i != 1)}"
            flags = [f'-port={port}', '-MULTIHOME=127.0.0.1'] if i == 0 else []
        processes.append(launch_game([
            *LAUNCH, address, *flags, '-game', '-nullrhi', '-NoSound',
            '-multiprocess','-NoAssetRegistryCacheWrite','-NoShaderWorker','-NoSaveConfig',
            '-NoLiveCoding','-NoSteam','-NoAnalytics','-NoCrashDialog','-unattended','-nosplash','-nop4',
            '-forcelogflush','-NoLogTimes','-ExecCmds=t.MaxFPS 25',f'-ModelContextProtocolPort={18981+i}',
            '-ShadyportHUDProbe',f'-UserDir={folder / str(i)}',f'-abslog={folder / f"{i}.log"}',
            f'-ShadyportBayProbe={folder / f"{i}.cmd"}'], cwd=ROOT,creationflags=subprocess.CREATE_NO_WINDOW,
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
        raise AssertionError([last(i,'SHADYPORT_HUD ')+' '+last(i,'SHADYPORT_TESTZONE_STATE ') for i in range(len(processes))])

    def send(i,command):
        temp=folder/f'{i}.tmp'
        temp.write_text('bruma '+command,encoding='ascii')
        temp.replace(folder/f'{i}.cmd')

    def marks():
        return [last(i,'SHADYPORT_HUD ') for i in range(3)]

    def shared():
        a,b,c=marks()
        return ('count=1 own=0' in a and 'count=0' in b and 'count=1 own=1' in c
                and re.search(r'xy=([^ ]+)',a)[1]==re.search(r'xy=([^ ]+)',c)[1])

    def dock():
        launch(0)
        hud = lambda: last(0, 'SHADYPORT_HUD ')
        wait(lambda: 'city=1' in hud(), 130)
        assert 'count=0 own=0' in hud(), hud()
        send(0, 'look left')
        wait(lambda: 'yaw=-60' in hud())
        assert 'count=0 own=0' in hud(), hud()
        send(0, 'look right')
        wait(lambda: 'yaw=120' in hud())
        assert 'count=0 own=0' in hud(), hud()

        send(0, 'aim')
        wait(lambda: 'count=1 own=1' in hud())
        point = re.search(r'xy=([^ ]+)', hud())[0]
        send(0, 'look left')
        wait(lambda: 'yaw=-60' in hud())
        for _ in range(5):
            status = hud()
            assert 'count=1 own=1' in status and point in status, status
            time.sleep(.2)

        send(0, 'look right')
        wait(lambda: 'yaw=120' in hud())
        assert point in hud(), hud()
        send(0, 'key')
        wait(lambda: 'count=0 own=0' in hud())
        print('PASS Doca 09: explicit input created, held and removed one fixed marker', flush=True)

    try:
        if OPT.dock:
            dock()
            return
        for i,profile in enumerate([1,0,1]):
            launch(i)
            wait(lambda: f'profile={profile} ' in last(i,'SHADYPORT_TESTZONE_STATE '),130)
            print('Connected',i,profile,flush=True)
        wait(lambda: all('humans=3' in last(i,'SHADYPORT_TESTZONE_STATE ') for i in range(3)))
        send(2,'aim')
        wait(shared)
        print('Police only, same coordinates',marks(),flush=True)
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
