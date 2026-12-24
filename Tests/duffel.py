"""Duffel on the moving body: bag and strap against the visible skin, frame by frame.

python Tests/duffel.py run <folder> [--project <uproject>] [--control] [--shots]
    Opens the TestZone without drawing, with Hush, with GASP locomotion and the
    layers of build B. --control uses build A with Gesture 11. Launch with: python Tools/RunTest.py -n 3 -- python ...
python Tests/duffel.py check <folder>
    Measures everything and fails above 1.2 cm.

The engine writes the strap as it draws it (strap.bin). Fails if it does not exist. The skin triangles come from
Tools/Atelier/Duffel.py, in output/duffel-1219/bodies (or --bodies-dir). They still describe the retired body that the strap
was fitted on, so check needs the triangles of SK_Model_M before its result says anything about Hush.
"""
import argparse, json, re, struct, subprocess, sys, time
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from shadyport_editor import launch_game
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
MEN = ['athletic']
TOL, LOOSE, CELL = 1.2, 1.5, .4
ARM = ('upperarm', 'lowerarm', 'hand', 'index', 'middle', 'ring', 'pinky', 'thumb')


def run(args):
    queue, live, failed = list(args.bodies), [], []
    while queue or live:
        while queue and len(live) < 3:
            body = queue.pop(0); sex, shape = body.split(':')
            folder = args.folder.resolve() / body.replace(':', '_'); folder.mkdir(parents=True)
            style = [] if args.control else ['-CarryLayers', '-LocomotionGASP']
            # With --shots it draws and photographs four views per action instead of recording the skin.
            size = ['-ResX=720', '-ResY=900', f'-PoseShots={folder}'] if args.shots else ['-ResX=320', '-ResY=180', '-ExecCmds=ShowFlag.Rendering 0', f'-PoseSkin={folder}', '-PoseDrawn']
            log = folder / 'run.log'
            live.append((body, log, time.monotonic(), launch_game([str(args.editor), str(args.project.resolve()),
                '/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit', '-game', '-unattended', '-nosplash', '-nop4', '-NoSound',
                '-NoLiveCoding', '-NoAnalytics', '-NoSteam', '-NoSaveConfig', '-multiprocess', '-NoAssetRegistryCacheWrite', '-NoCrashDialog',
                '-NoShadyportBooking', '-RenderOffscreen', '-windowed', '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384',
                '-UseFixedTimeStep', '-FPS=60', '-ShadyportPoseMotionTest', '-PoseWeapon=0', '-PosePack=5',
                '-StreetPick', f'-StreetSex={sex}', f'-abslog={log}', f'-UserDir={folder / "user"}',
                *size, *style], cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW)))
        time.sleep(.5)
        for job in live[:]:
            body, log, start, process = job
            if process.poll() is None and time.monotonic() - start < 600: continue
            if process.poll() is None: process.kill()
            live.remove(job)
            text = log.read_text(errors='replace') if log.exists() else ''
            ok = 'SHADYPORT_TEST PASS pose_motion' in text
            print(body, 'PASS' if ok else 'FAIL', f'{time.monotonic() - start:.0f} s', flush=True)
            if not ok: failed.append(body)
    sys.exit(bool(failed))


def solid(folder):
    """Depth inside the bag (cm), on a 4 mm grid. Closes seams up to 2 cm before filling."""
    from scipy.ndimage import distance_transform_edt, label
    v, f = [], []
    for line in open(folder / 'prop_SM_Duffel.txt'):
        p = line.split(); (v if p[0] == 'v' else f).append([float(x) for x in p[1:]])
    v, f = np.array(v), np.array(f, int)
    low = v.min(0) - 4; shape = np.ceil((v.max(0) + 4 - low) / CELL).astype(int)
    shell = np.zeros(shape, bool)
    a, b, c = v[f[:, 0]], v[f[:, 1]], v[f[:, 2]]
    steps = np.ceil(np.maximum(np.linalg.norm(b - a, axis=1), np.linalg.norm(c - a, axis=1)) / (CELL * .6)).astype(int) + 1
    for n in np.unique(steps):
        m = steps == n
        for i in range(n + 1):
            for j in range(n + 1 - i):
                q = a[m] + (b - a)[m] * (i / n) + (c - a)[m] * (j / n)
                shell[tuple(((q - low) / CELL).astype(int).T)] = True
    seam = 1.0
    region, _ = label(distance_transform_edt(~shell) * CELL > seam)
    inner = distance_transform_edt(region != region[0, 0, 0]) * CELL > seam
    inner |= shell
    litres = inner.sum() * CELL ** 3 / 1000
    assert litres > 15, f'the bag was hollow on the grid ({litres:.1f} L) and the test would not see the body inside'
    return low, distance_transform_edt(inner) * CELL


def depth(grid, p):
    low, field = grid
    i = np.floor((p - low) / CELL).astype(int)
    ok = np.all((i >= 0) & (i < field.shape), axis=1)
    out = np.zeros(len(p)); out[ok] = field[tuple(i[ok].T)]
    return np.maximum(0, out - CELL)


def closest(p,a,b,c):
    """Closest point of the triangle (Ericson), vectorised."""
    ab,ac,ap=b-a,c-a,p-a;D=lambda x,y:(x*y).sum(-1)
    d1,d2=D(ab,ap),D(ac,ap);bp=p-b;d3,d4=D(ab,bp),D(ac,bp);cp=p-c;d5,d6=D(ab,cp),D(ac,cp)
    vc,vb,va=d1*d4-d3*d2,d5*d2-d1*d6,d3*d6-d5*d4
    s=np.where(np.abs(va+vb+vc)<1e-12,1e-12,va+vb+vc);v,w=vb/s,vc/s
    z=lambda x:np.where(np.abs(x)<1e-12,1e-12,x)
    def put(m,nv,nw):
        nonlocal v,w;v=np.where(m,nv,v);w=np.where(m,nw,w)
    t=(d4-d3)/z((d4-d3)+(d5-d6));put((va<=0)&(d4-d3>=0)&(d5-d6>=0),1-t,t)
    t=d2/z(d2-d6);put((vb<=0)&(d2>=0)&(d6<=0),0,t)
    t=d1/z(d1-d3);put((vc<=0)&(d1>=0)&(d3<=0),t,0)
    put((d6>=0)&(d5<=d6),0,1);put((d3>=0)&(d4<=d3),1,0);put((d1<=0)&(d2<=0),0,0)
    return a+ab*v[...,None]+ac*w[...,None]


def winding(p, t):
    """Winding number of the mesh around a point: 1 inside, 0 outside."""
    a, b, c = t[:, 0] - p, t[:, 1] - p, t[:, 2] - p
    x, y, z = (np.linalg.norm(v, axis=1) for v in (a, b, c))
    top = (a * np.cross(b, c)).sum(1)
    return np.arctan2(top, x * y * z + (a * b).sum(1) * z + (b * c).sum(1) * x + (c * a).sum(1) * y).sum() / (2 * np.pi)


def neighbours(tri, count):
    """Used vertices and up to ten triangles around each one."""
    around = [[] for _ in range(count)]
    for t, corners in enumerate(tri):
        for corner in corners: around[corner].append(t)
    return np.unique(tri), np.array([(x * 10)[:10] if x else [0] * 10 for x in around])


def inside(p, P, tri, used, around):
    """Depth of each point below the nearest skin triangle (0 if outside)."""
    from scipy.spatial import cKDTree
    corner = P[tri[around[used[cKDTree(P[used]).query(p, 6)[1]]].reshape(len(p), -1)]]
    away = p[:, None] - closest(p[:, None], corner[:, :, 0], corner[:, :, 1], corner[:, :, 2])
    far = np.linalg.norm(away, axis=2); near = far < far.min(1)[:, None] + 1e-3
    out = -np.cross(corner[:, :, 1] - corner[:, :, 0], corner[:, :, 2] - corner[:, :, 0])
    out /= np.maximum(np.linalg.norm(out, axis=2), 1e-9)[:, :, None]
    return np.where(((away * out).sum(2) * near).sum(1) < 0, far.min(1), 0)


def check(job):
    folder, bodies, push = job
    from scipy.spatial import cKDTree
    letter, name = 'M', MEN[int(folder.name.split('_')[1])]
    names, joints, bone, rest = [], [], [], []
    for line in open(folder / 'skin_topology.txt'):
        p = line.split()
        if p[0] == 'v': bone.append(int(p[1])); rest.append([float(x) for x in p[2:5]])
        elif p[0] != 'bones': names.append(p[0]); joints.append([float(x) for x in p[2:5]])
    joints, bone, rest = np.array(joints), np.array(bone), np.array(rest)
    index = {n: i for i, n in enumerate(names)}
    group = np.array(['braço' if n.startswith(ARM) else
                      'perna' if n.startswith(('thigh', 'calf', 'foot', 'ball')) else 'cabeça' if n.startswith(('head', 'neck')) else 'tronco' for n in names])[bone]
    grid = solid(folder)
    # Strap and skin normals, from Blender (m, Y flipped) to the Unreal frame (cm).
    flip = np.array([100, -100, 100.])
    B = np.load(bodies / f'{letter}.npz')
    skin = B['base' if name == 'athletic' else name] * flip; tri = B['tri']
    # The triangles of the full skin, passed to the captured vertices. Only the torso and the shoulder root.
    limb = np.zeros(len(skin))
    for k in range(4): limb += B['ww'][:, k] * np.array([str(g).startswith(ARM) for g in B['group']])[B['wi'][:, k]]
    whole = cKDTree(rest).query(skin)[1][tri]
    whole = whole[(whole[:, 0] != whole[:, 1]) & (whole[:, 1] != whole[:, 2]) & (whole[:, 0] != whole[:, 2])]
    tri = cKDTree(rest).query(skin)[1][tri[limb[tri].max(1) < .55]]
    tri = tri[(tri[:, 0] != tri[:, 1]) & (tri[:, 1] != tri[:, 2]) & (tri[:, 0] != tri[:, 2])]
    near_skin, near_body = neighbours(tri, len(rest)), neighbours(whole, len(rest))
    band = memoryview((folder / 'strap.bin').read_bytes()); at = 0   # without a drawn strap, the test fails here
    worst, frames = {}, 0
    data = memoryview((folder / 'skin.bin').read_bytes()); o = 0
    while o < len(data):
        case = bytes(data[o:o + 16]).split(b'\0')[0].decode(); age, _, count = struct.unpack_from('3f', data, o + 20); o += 32
        bag = None
        for _ in range(int(count)):
            if bytes(data[o:o + 32]).split(b'\0')[0] == b'SM_Duffel': bag = struct.unpack_from('10f', data, o + 32)
            o += 72
        n = int(struct.unpack_from('f', data, o)[0]); o += 4; P = np.frombuffer(data, '<f4', n * 3, o).reshape(n, 3).astype(float); o += n * 12
        nb = int(struct.unpack_from('f', data, o)[0]); o += 4; M = np.frombuffer(data, '<f4', nb * 12, o).reshape(nb, 4, 3).astype(float); o += nb * 48
        assert bag, f'{folder}: the bag is not on the body'
        frames += 1
        x, y, z, w = bag[3:7]
        R = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w)], [2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w)],
                      [2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)]])
        local = (P - np.array(bag[:3])) @ R.T / bag[7] + [0, push, 0]
        d = depth(grid, local) * bag[7]
        def put(key, value):
            if value > worst.get(key, (0,))[0]: worst[key] = (float(value), case, age)
        for g in ('tronco', 'perna', 'braço', 'cabeça'): put('saco/' + g, d[group == g].max())
        # Strap: signed distance to the nearest skin triangle.
        size = int(struct.unpack_from('f', band, at)[0]); moved = np.frombuffer(band, '<f4', size * 3, at + 4).reshape(size, 3).astype(float); at += 4 + size * 12
        if frames == 1: keep = np.unique(moved.round(3), axis=0, return_index=True)[1]   # without the repeated seam vertices
        moved = moved[keep]
        deep = inside(moved, P, tri, *near_skin)
        # The triangle side is wrong near the shoulder cut. A failure only counts if the point is also inside the whole body.
        odd = np.nonzero(deep > TOL)[0]
        if len(odd): deep[odd] *= inside(moved[odd], P, whole, *near_body) > 0
        for i in sorted(np.nonzero(deep > TOL)[0], key=lambda i: -deep[i]):
            if abs(winding(moved[i], P[whole])) > .5: break
            deep[i] = 0
        put('correia/tronco', deep.max())
        assert np.ptp(moved, axis=0).max() > 35, f'{folder} {case}: correia encolhida'
        # The bag must not hover either: distance from the flat face (7.7 cm in front of the origin) to the nearest back point.
        back = (group == 'tronco') & (np.abs(local[:, 0]) < 18) & (local[:, 2] > 6) & (local[:, 2] < 32) & (local[:, 1] > -15)
        put('folga às costas', max(0, (local[back, 1].min() - 7.7) * bag[7]) if back.any() else 99)
    assert at == len(band), 'the strap was not drawn on every frame'
    return f'{letter}_{name}', frames, worst


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('mode', choices=['run', 'check']); p.add_argument('folder', type=Path)
    p.add_argument('--project', type=Path, default=ROOT / 'Shadyport.uproject')
    p.add_argument('--editor', type=Path, default=Path('E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'))
    p.add_argument('--bodies', nargs='+', default=['0:0'], help=argparse.SUPPRESS)
    p.add_argument('--bodies-dir', type=Path, default=ROOT / 'output/duffel-1219/bodies')
    p.add_argument('--control', action='store_true'); p.add_argument('--shots', action='store_true')
    p.add_argument('--push', type=float, default=0, help='Negative control: pushes the bag N cm into the back. Must fail.')
    args = p.parse_args()
    sys.stdout.reconfigure(encoding='utf-8')
    if args.mode == 'run': run(args)
    folders = sorted(f for f in args.folder.iterdir() if re.fullmatch(r'0_0', f.name))
    assert folders, 'no captures'
    bad = False
    with ProcessPoolExecutor(5) as pool:
        for body, frames, worst in pool.map(check, [(f, args.bodies_dir, -args.push) for f in folders]):
            print(f'{body:11} {frames} fotogramas · ' + ' · '.join(f'{k} {v[0]:.1f} cm ({v[1]} {v[2]:.2f}s)' for k, v in sorted(worst.items()) if v[0] > 0))
            bad |= any(v[0] > (LOOSE if k.startswith('folga') else TOL) for k, v in worst.items())
    print('FAIL' if bad else 'PASS', f'tolerance {TOL} cm')
    sys.exit(bad)
