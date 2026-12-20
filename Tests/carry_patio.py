"""Run native Patio carry QA on a Development build. Each invocation gets its own output directory."""
import argparse, os, re, statistics, subprocess, time
from pathlib import Path
from shadyport_editor import launch_game
ROOT=Path(__file__).resolve().parents[1]
PATIO='/Game/Shadyport/Maps/Patio?Admin?Parque?Profile=1?Kit'
def launch(folder,name,url,*flags):
    log=folder/(name+'.log')
    args=[str(args_cli.editor),str(args_cli.project.resolve()),url,'-unattended','-nosplash','-nop4','-NoSound','-NoLiveCoding','-NoAnalytics','-NoSteam','-NoSaveConfig','-multiprocess','-NoAssetRegistryCacheWrite','-NoCrashDialog','-NoShadyportFicha',f'-abslog={log}',f'-UserDir={folder/name}',*flags]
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
    common=['-NoBots','-ShadyportGestoNet','-forcelogflush','-ExecCmds=t.MaxFPS 60']
    if args_cli.sim_only:
        common[-1] += ',ShowFlag.Rendering 0'
    if not args_cli.control: common.append('-CarryLayers')
    if args_cli.pistol!=1: common.append(f'-GestoPistol={args_cli.pistol}')
    try:
        jobs.append(launch(folder,'server',PATIO,'-server','-NullRHI',f'-port={args_cli.port}',*common))
        wait_for(jobs[0],rf'GameNetDriver.*listening on port {args_cli.port}\b')
        for name in ('GestoA','GestoB'):
            jobs.append(launch(folder,name,f'127.0.0.1:{args_cli.port}?Profile=1?ShadyportName={name}?Name={name}?Kit','-game',*gpu(480,270),*common))
        for job in jobs[1:]: wait_for(job,r'GESTO_SAMPLE 2[34]\.',200)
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
    for peer,role in (('GestoA','owner'),('GestoB','proxy')):
        log=read(folder/(peer+'.log'))
        assert not any(e in log for e in ('Ensure condition failed','Fatal error','Network Failure')),peer
        seen=re.search(rf'GESTONET model=(\S+) role={role}\b',log)
        assert seen,(peer,'never drew the pistol')
        rows=[list(map(float,s.split('GESTO_SAMPLE ')[1].split())) for s in log.splitlines() if 'GESTO_SAMPLE ' in s]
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
def pose(folder,name):
    catalog=name=='catalog'
    flags=['-game','-ShadyportPoseMotionTest','-PoseLayerAB','-UseFixedTimeStep','-FPS=60']
    if catalog:
        if args_cli.control: flags.append('-CarryLayers')
        flags.extend(['-PoseCatalog','-PoseEveryFrame',f'-PoseSkin={folder}','-ExecCmds=ShowFlag.Rendering 0',*gpu(400,225)])
    else:
        flags.extend(['-PoseBenchmark','-ExecCmds=r.VSync 0,t.MaxFPS 0',*gpu(1280,720)])
        if name=='pairs':flags.append('-PoseBenchPairs')
        if name.startswith('A'):flags.append('-CarryLayers')
    job=launch(folder,name,PATIO,*flags)
    try: job[0].wait(timeout=1200)
    finally:
        try: job[0].wait(timeout=35)
        except subprocess.TimeoutExpired: stop(job)
    log=read(job[1])
    if name=='pairs':
        assert re.findall('CarryLayers switch ([01])',log)==['1','0']*20
        assert 'CarryLayers applied GASP' in log and 'SHADYPORT_TEST PASS pose_motion' in log
        return
    enabled=not (name.startswith('A') or (catalog and args_cli.control))
    assert 'CarryLayers switch '+str(int(enabled)) in log
    assert ('CarryLayers applied GASP' in log)==enabled
    if not catalog:
        rows=[(int(i),float(ms)) for i,ms in re.findall(r'CARRY_FRAME (\d+) ([\d.]+)',log)]
        dt=[ms for i,ms in rows if i>=11]
        assert len(set(i for i,_ in rows))==20 and len(dt)>900
        print(name,len(dt),round(1000/statistics.mean(dt),2),'FPS',round(statistics.mean(dt),3),'ms',round(statistics.quantiles(dt,n=100)[94],3),'p95 ms',flush=True)
    assert 'SHADYPORT_TEST PASS pose_motion' in log
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('mode',choices=['catalog','net','bench','pairs'])
    p.add_argument('--sim-only',action='store_true',help='Network timing check without drawing the scene')
    p.add_argument('--control',action='store_true',help='Use A for the network or catalog run')
    p.add_argument('--pistol',type=int,default=1,help='Network run with another pistol in the second slot')
    p.add_argument('--port',type=int,default=17391)
    p.add_argument('--project',type=Path,default=ROOT/'Shadyport.uproject')
    p.add_argument('--editor',type=Path,default=Path('E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'))
    p.add_argument('--tag',default=time.strftime('%Y%m%d-%H%M%S'))
    args_cli=p.parse_args()
    folder=ROOT/'output'/('carry-'+args_cli.mode+'-'+args_cli.tag)
    folder.mkdir()
    print(folder,flush=True)
    if args_cli.mode=='net':network(folder)
    elif args_cli.mode in ('catalog','pairs'):pose(folder,args_cli.mode)
    else:
        for trial in ('A1','B1','B2','A2'):pose(folder,trial)
