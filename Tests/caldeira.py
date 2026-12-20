"""Caldeira integration test. Live listen server and second local player, synthetic input via the normal controller.
Only setup and cleanup use fixtures. Use --capture to see native HUD and effects.
"""
import argparse
import hashlib
from pathlib import Path
from shadyport_editor import launch_game
import tempfile
import re
import time
import subprocess
import os
import winreg
import shutil
import socket
from statistics import median
from shadyport_output import OUTPUT, capture_directory

root = Path(__file__).resolve().parents[1]
cli = argparse.ArgumentParser()
cli.add_argument('--port', type=int, default=18734)
cli.add_argument('--capture', type=capture_directory)
cli.add_argument('--hd', action='store_true',help='Four-grenade boundary and stacking tests in the TestZone')
cli.add_argument('--solo', action='store_true')
cli.add_argument('--dock', action='store_true',help='Use Doca 09 and three staged NPCs')
cli.add_argument('--mist', action='store_true',help='Solo: aim inside smoke and check that the HUD stays')
args = cli.parse_args()
if args.mist and not args.capture: cli.error('--mist needs --capture')
engine = os.environ.get('UE_ROOT')
if not engine:
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'SOFTWARE\EpicGames\Unreal Engine\5.9') as k:
        engine = winreg.QueryValueEx(k,'InstalledDirectory')[0]
editor = Path(engine)/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
module = fingerprint = None
processes = {}
out = args.capture
if out: out.mkdir(parents=True,exist_ok=True)

def verify_module(who):
    # A shared build can replace the manifest between the two launches.
    # Check what Unreal loaded before accepting input from either player.
    with (tmp/(who+'.log')).open(encoding='utf8', errors='replace') as stream:
        for line in stream:
            match = re.search(r"InternalLoadLibrary: 'Shadyport' \('([^']+)'\)", line)
            if match:
                loaded = Path(match.group(1))
                if loaded != module or hashlib.sha256(loaded.read_bytes()).hexdigest().upper() != fingerprint:
                    raise RuntimeError(f'{who}: expected {module.name} {fingerprint}, loaded {loaded}')
                print(who, loaded.name, fingerprint, flush=True)
                return
    raise RuntimeError(f'{who}: missing Shadyport module in the Unreal log')

def start(who, url, *flags):
    global module, fingerprint
    opts = [str(editor),str(root/'Shadyport.uproject'),url,'-game','-multiprocess','-NoLiveCoding','-NoSound',
            '-unattended','-NoSteam','-NoAnalytics','-NoCrashDialog','-nosplash','-nop4','-NoLogTimes',
            '-forcelogflush','-windowed','-ResX=1152','-ResY=720','-ExecCmds=t.MaxFPS 40',
            '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384','-CaldeiraTest','-DockShopTest','-NoAssetRegistryCacheWrite','-NoShaderWorker','-NoSaveConfig',
            f'-ShadyportBayProbe={tmp/who}.cmd',f'-abslog={tmp/who}.log',
            f'-UserDir={tmp/who}',f'-ModelContextProtocolPort={args.port+30+len(processes)}',
            '-RenderOffscreen' if out else '-nullrhi',*flags]
    processes[who] = launch_game(opts, cwd=root, creationflags=subprocess.CREATE_NO_WINDOW)
    if module is None:
        module = processes[who].shadyport_module
        fingerprint = hashlib.sha256(module.read_bytes()).hexdigest().upper()

def log(who):
    path=tmp/(who+'.log')
    if not path.exists():return ''
    with path.open('rb') as f:
        f.seek(max(0,path.stat().st_size-48000))
        return f.read().decode('utf8','replace')

def check(who,regex,timeout=22):
    deadline=time.monotonic()+timeout
    while time.monotonic()<deadline:
        lines=log(who).splitlines()
        if processes[who].poll() is not None:raise RuntimeError(('exit',who,lines[-10:]))
        line=next((v for v in reversed(lines) if ('BAY_STATE' if regex.startswith(('players','job=')) else 'KIT slot=') in v),'')
        if re.search(regex,line):
            print(who,regex,line.split('KIT ')[-1],flush=True)
            return line
        time.sleep(.06)
    raise RuntimeError((who,regex,line,lines[-3:]))

def send(s,who='a',delay=.4):
    p=tmp/(who+'.cmd')
    p.with_suffix('.next').write_text(s)
    p.with_suffix('.next').replace(p)
    time.sleep(delay)

def snap(tag,who='a'):
    if not out:return
    img=tmp/(who+'.cmd.png')
    img.unlink(missing_ok=True)
    send('shot '+tag,who,delay=0)
    for _ in range(280):
        if img.exists() and img.stat().st_size and img.read_bytes()[-8:-4]==b'IEND':
            result=out/(tag+'.png')
            shutil.copyfile(img,result)
            if tag in ('lume','dentro-mira'):
                from PIL import Image
                with Image.open(img) as frame:
                    pixels=frame.convert('RGB')
                    w,h=pixels.size
                    # A flash covers everything. Smoke covers the scene, sampled clear of the HUD, and keeps the HUD.
                    area=pixels if tag=='lume' else pixels.crop((int(w*.3),int(h*.32),int(w*.45),int(h*.48)))
                    bounds=area.getextrema()
                    assert max(hi-lo for lo,hi in bounds)<3, (tag,bounds,'scene leaking through')
                    if tag=='lume': assert min(lo for lo,hi in bounds)>250,(tag,bounds)
                    else:
                        hud=pixels.crop((0,int(h*.8),w,h)).getextrema()
                        assert max(hi-lo for lo,hi in hud)>100,(tag,hud,'HUD hidden in smoke')
                    print(tag,frame.size,bounds,flush=True)
            return result
        time.sleep(.05)
    raise TimeoutError(tag)

def damage_border(path):
    from PIL import Image
    with Image.open(path) as frame:
        pixels=frame.convert('RGB')
        w,h=pixels.size
        def red(x,y):
            r,g,b=pixels.getpixel((x,y))
            return r-max(g,b)
        return (
            median(red(4,y) for y in range(h//4,3*h//4,4)),
            median(red(w-5,y) for y in range(h//4,3*h//4,4)),
            median(red(x,4) for x in range(w//4,3*w//4,4)),
            median(red(x,h-5) for x in range(w//4,3*w//4,4)),
        )

def equip(n,who='a'):
    send('kit 0',who)
    check(who,'slot=[1-7]')
    send('kit '+str(4 if n==6 else n),who)
    check(who,'slot='+str(n))
    time.sleep(.25)

def cast(who='a'):
    send('kit click on',who,.32)
    send('kit click off',who,.27)
    check(who,'slot=0')

def stage(n,low=False):
    send('kit reset '+str(n),delay=.6)
    check('a','hp=100 out=0')
    send('kit low' if low else 'kit look')
    if not args.solo: send('kit back','b',.31)

def dock():
    start('a','/Game/Shadyport/Maps/TestZone?Admin?Simulacao?Profile=0')
    check('a','n2=',420)
    verify_module('a')
    for kind,pattern,tag in [
        (1,'n2=100/0/0/0/0','doca-fumo'),
        (3,'n2=100/0/1/0/0','doca-flash'),
        (2,r'n1=100/0/0/0/1 n2=\d{1,2}/[01]/0/0/1 n3=100/0/0/0/1','doca-impacto')]:
        send('kit reset '+str(kind),delay=.6)
        send('kit look')
        equip(kind)
        snap('doca-'+str(kind))
        cast()
        check('a',pattern)
        if kind==1: time.sleep(.8)
        snap(tag)
    send('block F5',delay=.55)
    check('a','cloud=0 ')
    send('block F6',delay=.5)
    check('a','job=1 ')
    equip(6)
    send('kit cancel')
    send('block F6',delay=.6)
    check('a','job=2 ')
    send('kit 0',delay=.6)
    check('a','slot=0')
    print('CALDEIRA_DOCA_OK',flush=True)

def mist():
    start('a','/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=0')
    check('a','slot=',420)
    verify_module('a')
    stage(8)
    send('kit flat')
    send('kit mist')
    check('a','fog=1')
    time.sleep(3)
    snap('sem-mira')
    # Aiming brings the camera over the shoulder, into the same cloud. The HUD must stay.
    send('kit aim on',delay=.8)
    snap('dentro-mira')
    send('kit aim off',delay=.8)
    check('a','fog=1')
    print('CALDEIRA_MIST_OK',flush=True)

def hd():
    start('a','/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=0')
    check('a','slot=',420)
    verify_module('a')
    stage(1)
    if out:
        send('tap bag open',delay=.8)
        snap('inventory')
        send('tap bag close')
        send('shop key K',delay=.8)
        send('tap tab',delay=.5)
        snap('admin')
        send('shop key K')
    for slot in (4,5,7):
        send(f'kit select {slot}')
        check('a','slot=0')
    for slot,tag in [(1,'mist'),(2,'he'),(3,'flash'),(6,'gas')]:
        stage(slot)
        send(f'kit select {slot}',delay=.8)
        check('a',f'slot={slot}')
        snap(tag+'-held')
        send('kit click on',delay=.5)
        snap(tag+'-prepared')
        send('kit click off',delay=.15)
        check('a','slot=0')
        line=check('a',f'cloud={1<<(slot-1)} ')
        snap(tag+'-burst')
        print('LANDING',tag,line,flush=True)
    stage(11)
    send('kit drop type=1 cm=600')
    check('a',r'hp=[1-9]\d? .*cloud=2 ')
    stage(12)
    send('kit drop type=2 cm=1400')
    check('a','blind=1')
    check('a','blind=0')
    for distance in (100,110):
        send(f'kit drop type=2 cm={distance}',delay=.25)
    check('a',r'remaining=[6-9]\.')
    stage(13)
    send('kit drop type=5 cm=290')
    check('a',r'hp=94 .*gas=1')
    check('a',r'hp=88 .*gas=1')
    print('CALDEIRA_HD_OK',flush=True)

def run():
    if args.hd:
        args.solo=True
        hd()
        return
    if args.mist:
        mist()
        return
    if args.dock:
        dock()
        return
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1',args.port))
    start('a','/Game/Shadyport/Maps/TestZone?Admin?Parque?listen?Profile=0',f'-port={args.port}','-MULTIHOME=127.0.0.1')
    check('a','players=1',420)
    verify_module('a')
    if not args.solo:
        start('b',f'127.0.0.1:{args.port}?Profile=1')
        check('b','players=2',320)
        verify_module('b')
        check('a','players=2',20)
    stage(1)
    equip(1)
    snap('mao')
    cast()
    check('a','cloud=1 ')
    if not args.solo: check('b','fog=1')
    time.sleep(.66)
    snap('nevoa')
    send('kit flat',delay=.27)
    send('kit click on',delay=.30)
    send('kit click off',delay=.27)
    check('a','cut=1')
    if not args.solo:check('b','cut=1')
    snap('corte')
    time.sleep(.95)
    snap('fecho')
    # Give the two effects their own clock. A slow readback of the previous
    # frame should never make the next test miss a short-lived volume.
    stage(2)
    equip(1)
    cast()
    check('a','cloud=1 ')
    equip(2)
    before=snap('sismo-antes','b') if not args.solo else None
    cast()
    if not args.solo:
        check('b',r'hp=\d{1,2} ')
        during=snap('sismo-dano','b')
        check('b','blast=1')
    check('a','blast=1')
    snap('sismo')
    if before:
        time.sleep(.8)
        after=snap('sismo-depois','b')
        levels=[damage_border(path) for path in (before,during,after)]
        assert all(hit-max(clean,expired)>25 for clean,hit,expired in zip(*levels)), levels
        print('BRUMA_DAMAGE_HUD_OK',levels,flush=True)
    stage(3,True)
    equip(3)
    cast()
    check('a','blind=1')
    snap('lume')
    check('a','blind=0',12)
    stage(6,True)
    equip(6)
    cast()
    check('a',r'hp=\d{1,2} .*gas=1')
    snap('alga')
    stage(8,True)
    equip(1)
    cast()
    check('a','fog=1')
    snap('dentro')
    started=time.monotonic()
    time.sleep(20)
    check('a','fog=1',1)
    check('a','fog=0',15)
    duration=time.monotonic()-started
    assert 25 < duration < 33, ('smoke lifetime',duration)
    print('CALDEIRA_SMOKE_OK',round(duration,2),flush=True)
    if not args.solo:
        stage(9)
        equip(3)
        cast()
        check('b','blind=1')
        check('b','blind=0',12)
        for n,state in [(6,'gas')]:
            stage(10+n)
            equip(n)
            cast()
            check('b',r'hp=\d{1,2} .*'+state+'=1')
            time.sleep(.65)
            snap(state+'-cais')
            check('b',r'hp=[0-8]?\d .*fire=1' if n==4 else r'hp=([0-8]?\d|92) .*gas=1')
            check('a','hp=100 out=0')
        stage(20)
        send('kit low','b')
        equip(2,'b')
        equip(1)
        cast()
        check('b','fog=1')
        cast('b')
        check('a','blast=1')
        check('b','blast=1')
        snap('dispersao')
        time.sleep(1.42)
        check('a','cloud=(1|3) .*blast=1')
        snap('regresso')
    print('CALDEIRA_OK',len(processes),flush=True)

OUTPUT.mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(dir=OUTPUT,prefix='kit-bay-') as name:
    tmp=Path(name)
    print(tmp,flush=True)
    try: run()
    finally:
        for who,p in reversed(list(processes.items())):
            if p.poll() is None:
                send('quit done',who,.1)
                try:p.wait(7)
                except subprocess.TimeoutExpired:p.kill();p.wait()
            if out and (tmp/(who+'.log')).exists():
                info=[line for line in (tmp/(who+'.log')).read_text(encoding='utf8',errors='replace').splitlines() if 'KIT slot=' in line or 'Error:' in line or 'Failed to compile' in line or 'SHADYPORT_FALL' in line or "InternalLoadLibrary: 'Shadyport'" in line]
                (out/(who+'.txt')).write_text('\n'.join(info),encoding='utf8')
