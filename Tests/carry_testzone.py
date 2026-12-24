"""Run native TestZone carry QA on a Development build. Each invocation gets its own output directory."""
import argparse, os, re, statistics, subprocess, time
from pathlib import Path
from shadyport_editor import launch_game
ROOT=Path(__file__).resolve().parents[1]
TESTZONE='/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit'
def launch(folder,name,url,*flags):
    log=folder/(name+'.log')
    if args_cli.full_skin and name in ('GestureA','GestureB'):
        skin=folder/(name+'-skin')
        skin.mkdir()
        flags=(*flags,'-PoseFullSkin',f'-CarrySkin={skin}')
    args=[str(args_cli.editor),str(args_cli.project.resolve()),url,'-unattended','-nosplash','-nop4','-NoSound','-NoLiveCoding','-NoAnalytics','-NoSteam','-NoSaveConfig','-multiprocess','-NoAssetRegistryCacheWrite','-NoCrashDialog','-NoShadyportBooking',f'-abslog={log}',f'-UserDir={folder/name}',*flags]
    return launch_game(args,cwd=ROOT,creationflags=subprocess.CREATE_NO_WINDOW),log
def read(log):
    return log.read_text(errors='replace') if log.exists() else ''
def wait_for(job,pattern,limit=150):
    proc,log=job
    until=time.monotonic()+limit
    while time.monotonic()<until:
        if re.search(pattern,read(log)): return
        if proc.poll() is not None: break
        time.sleep(1)
    raise RuntimeError(f'{log} missing {pattern}')
def stop(job):
    proc,_=job
    if proc.poll() is None: proc.terminate()
    proc.wait(timeout=20)
def gpu(x,y):
    return ['-RenderOffscreen','-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384','-windowed',f'-ResX={x}',f'-ResY={y}']
def network(folder):
    jobs=[]
    common=['-NoBots','-ShadyportGestureNet','-forcelogflush','-ExecCmds=t.MaxFPS 60']
    if args_cli.sim_only:
        common[-1] += ',ShowFlag.Rendering 0'
    if not args_cli.control: common.append('-CarryLayers')
    if args_cli.pistol!=1: common.append(f'-GesturePistol={args_cli.pistol}')
    try:
        jobs.append(launch(folder,'server',TESTZONE,'-server','-NullRHI',f'-port={args_cli.port}',*common))
        wait_for(jobs[0],rf'GameNetDriver.*listening on port {args_cli.port}\b',args_cli.startup_timeout)
        # Load the observer first. A cold client can otherwise miss the first
        # weapon swap while the owner is already playing the input sequence.
        for name in ('GestureB','GestureA'):
            jobs.append(launch(folder,name,f'127.0.0.1:{args_cli.port}?Profile=1?ShadyportName={name}?Name={name}?Kit','-game',*gpu(480,270),*common))
            if name=='GestureB':
                wait_for(jobs[-1],r'Load map complete /Game/Shadyport/Maps/TestZone',args_cli.startup_timeout)
        for job in jobs[1:]: wait_for(job,r'GESTURE_SAMPLE 2[34]\.',args_cli.startup_timeout+50)
    finally:
        for j in reversed(jobs): stop(j)
    if args_cli.pistol!=1:
        pistol(folder)
        return
    subprocess.run([os.sys.executable,'-B',str(ROOT/'Tests/carry_net.py'),str(folder),
                    *(['--control'] if args_cli.control else [])],check=True)
def pistol(folder):
    """The owner and the observer draw the same model and follow the same swaps."""
    tracks=[]
    for peer,role in (('GestureA','owner'),('GestureB','proxy')):
        log=read(folder/(peer+'.log'))
        assert not any(e in log for e in ('Ensure condition failed','Fatal error','Network Failure')),peer
        seen=re.search(rf'GESTURENET model=(\S+) role={role}\b',log)
        assert seen,(peer,'never drew the pistol')
        rows=[list(map(float,s.split('GESTURE_SAMPLE ')[1].split())) for s in log.splitlines() if 'GESTURE_SAMPLE ' in s]
        # The pistol is in hand from the start; the keys then go rifle, holster, pistol, holster, pistol, rifle.
        changes=[(r[0],int(r[2])) for i,r in enumerate(rows) if r[0]>1 and (i==0 or rows[i-1][0]<=1 or int(r[2])!=int(rows[i-1][2]))]
        models=[m for _,m in changes]
        rifle=models[-1]
        assert rifle>=0 and rifle!=args_cli.pistol and models==[args_cli.pistol,rifle,-1,args_cli.pistol,-1,args_cli.pistol,rifle],(peer,models)
        tracks.append(changes)
        print('PASS',role,seen.group(1),models,len(rows),'samples',flush=True)
    assert [m for _,m in tracks[0]]==[m for _,m in tracks[1]]
    gap=max(abs(a[0]-b[0]) for a,b in zip(tracks[0][1:],tracks[1][1:]))
    assert gap<.5,gap
    print('PASS same swaps, largest difference',round(gap*1000),'ms',flush=True)
def pose(folder,name,weapon=None):
    catalog=name=='catalog'
    flags=['-game','-ShadyportPoseMotionTest','-PoseLayerAB','-UseFixedTimeStep','-FPS=60']
    if catalog or name=='run':
        if args_cli.control: flags.append('-CarryLayers')
        if catalog: flags.append('-PoseCatalog')
        if args_cli.full_skin: flags.append('-PoseFullSkin')
        if args_cli.transitions: flags.append('-PoseTransitions')
        if args_cli.kit is not None: flags.append(f'-PoseKit={args_cli.kit}')
        if args_cli.pack: flags.append(f'-PosePack={args_cli.pack}')
        if weapon is not None: flags.append(f'-PoseWeapon={weapon}')
        flags.extend(['-PoseEveryFrame',f'-PoseSkin={folder}',*gpu(400,225)])
    else:
        flags.extend(['-PoseBenchmark','-ExecCmds=r.VSync 0,t.MaxFPS 0',*gpu(1280,720)])
        if name=='pairs':flags.append('-PoseBenchPairs')
        if name.startswith('A'):flags.append('-CarryLayers')
    job=launch(folder,name,TESTZONE,*flags)
    try: job[0].wait(timeout=1200)
    finally:
        try: job[0].wait(timeout=35)
        except subprocess.TimeoutExpired: stop(job)
    log=read(job[1])
    if name=='pairs':
        assert re.findall('CarryLayers switch ([01])',log)==['1','0']*20
        models=re.findall(r'CARRY_MODEL step=(\d+) trial=(\d+) design=(\d+) mesh=(\S+)',log)
        expected=[(str(step),str(trial),str(profile),('SM_MK4A','SM_PX9S')[profile])
                  for side in range(2) for profile in range(2)
                  for step in range((2*side+profile)*11,(2*side+profile)*11+5)
                  for trial in range(4)]
        assert models==expected, (len(models),[(a,b) for a,b in zip(models,expected) if a!=b][:4])
        assert 'CarryLayers applied GASP' in log and 'SHADYPORT_TEST PASS pose_motion' in log
        return
    enabled='-CarryLayers' not in flags
    assert 'CarryLayers switch '+str(int(enabled)) in log
    assert ('CarryLayers applied GASP' in log)==enabled
    if not catalog and name!='run':
        rows=[(int(i),float(ms)) for i,ms in re.findall(r'CARRY_FRAME (\d+) ([\d.]+)',log)]
        dt=[ms for i,ms in rows if i>=11]
        assert len(set(i for i,_ in rows))==20 and len(dt)>900
        print(name,len(dt),round(1000/statistics.mean(dt),2),'FPS',round(statistics.mean(dt),3),'ms',round(statistics.quantiles(dt,n=100)[94],3),'p95 ms',flush=True)
    assert 'SHADYPORT_TEST PASS pose_motion' in log
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('mode',choices=['catalog','isolation','net','bench','pairs'])
    p.add_argument('--startup-timeout',type=int,default=150,help='Seconds to wait for the network server, plus 50 for clients')
    p.add_argument('--sim-only',action='store_true',help='Network timing check without drawing the scene')
    p.add_argument('--control',action='store_true',help='Use A for the network or catalog run')
    p.add_argument('--pistol',type=int,default=1,help='Network run with another pistol in the second slot')
    p.add_argument('--port',type=int,default=17391)
    p.add_argument('--full-skin',action='store_true',help='Capture every skin vertex, including both network views')
    p.add_argument('--transitions',action='store_true',help='Include onset, walking, holster, draw and reload in catalog')
    p.add_argument('--kit',type=int,choices=range(4),help='Override catalog accessory set (0 for none)')
    p.add_argument('--pack',type=int,choices=range(1,6),help='Override catalog backpack level')
    p.add_argument('--project',type=Path,default=ROOT/'Shadyport.uproject')
    p.add_argument('--editor',type=Path,default=Path('E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'))
    p.add_argument('--tag',default=time.strftime('%Y%m%d-%H%M%S'))
    args_cli=p.parse_args()
    if args_cli.mode!='catalog' and (args_cli.transitions or args_cli.kit is not None or args_cli.pack):
        p.error('Transitions, kit and pack require catalog mode')
    folder=ROOT/'output'/('carry-'+args_cli.mode+'-'+args_cli.tag)
    folder.mkdir()
    print(folder,flush=True)
    if args_cli.mode=='net':network(folder)
    elif args_cli.mode=='isolation':
        # SelectDesign cannot draw a rifle that the TestZone kit did not grant.
        # PoseWeapon equips the actual item through EquipTestZoneItem.
        for weapon in (0,1):
            part=folder/str(weapon)
            part.mkdir()
            pose(part,'run',weapon)
    elif args_cli.mode in ('catalog','pairs'):pose(folder,args_cli.mode)
    else:
        for trial in ('A1','B1','B2','A2'):pose(folder,trial)
