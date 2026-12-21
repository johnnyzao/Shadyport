"""Compare the equipped mesh in wrist space with a pre-change TestZone catalog.
Run on the same body, loadout and pose sequence. Use --partial only for diagnostics.
"""
import argparse
from pathlib import Path
import struct
import numpy as np
from scipy.spatial.transform import Rotation

MODELS = ('MK4A','PX9S','R880','AWX','KA47','MX7','GR12','VX9','DesertHawk')
CASES = ('idle','run','sprint','aim','aim_fwd')


def read(folder, partial=False):
    bones = {}
    for line in (folder/'skin_topology.txt').read_text(encoding='utf8').splitlines():
        name, _, *rest = line.split()
        if name == 'v':
            break
        if name != 'bones':
            bones[name] = len(bones), np.array(rest, dtype=float)
    with (folder/'skin.bin').open('rb') as f:
        while header := f.read(32):
            try:
                case, design, age, _, count = struct.unpack('<16s4f', header)
                case, design = case.rstrip(b'\0').decode(), int(design)
                items = {}
                for _ in range(int(count)):
                    model, *pose = struct.unpack('<32s10f',f.read(72))
                    items[model.rstrip(b'\0').decode()] = pose
                f.seek(12*int(struct.unpack('<f',f.read(4))[0]),1)
                n = int(struct.unpack('<f',f.read(4))[0])
                raw = f.read(48*n)
                if len(raw) != 48*n:
                    raise struct.error('truncated bones')
            except struct.error:
                if partial:
                    return
                raise
            if not 0 <= design < len(MODELS):
                continue
            side = 'l' if case.endswith('_l') else 'r'
            action = case.removesuffix('_l')
            if action not in CASES:
                continue
            model = 'SM_' + MODELS[design]
            if model not in items:
                raise ValueError((folder, case, age, model, list(items)))
            pose = np.asarray(items[model])
            M = np.frombuffer(raw,'<f4').reshape(n,4,3)
            def point(name):
                idx, v = bones[name + '_' + side]
                return v @ M[idx,:3] + M[idx,3]
            wrist = M[bones['hand_'+side][0],:3]
            weapon = Rotation.from_quat(pose[3:7]).as_matrix()
            position = (pose[:3] - point('hand')) @ wrist.T
            orientation = wrist @ weapon
            curls = []
            for finger in ('middle','ring','pinky'):
                a,b,c = (point(finger+'_0'+str(j)) for j in (1,2,3))
                u,v = b-a,c-b
                curls.append(np.degrees(np.arctan2(np.linalg.norm(np.cross(u,v)),u@v)))
            yield (design,side,action), (position,orientation,np.asarray(curls))


def compare(ref, trial, partial):
    def group(folder):
        rows = {}
        for key, row in read(folder,partial):
            rows.setdefault(key,[]).append(row)
        return rows
    old, new = group(ref), group(trial)
    missing = []
    errors = 0
    for i, model in enumerate(MODELS):
        for side in 'rl':
            pos, ang, curls, flex = [],[],[],[]
            aim = old.get((i,side,'aim'),[])
            target = np.median([c for _,_,c in aim],axis=0) if aim else None
            for action in CASES:
                key = i,side,action
                if key not in old or key not in new:
                    missing.append(key)
                    continue
                a,b = old[key], new[key]
                # The calibrated grip is rigid in wrist space. Compare every
                # sample against the reference even if capture counts differ.
                p = np.median([x for x,_,_ in a],axis=0)
                r = Rotation.from_matrix(np.stack([x for _,x,_ in a])).mean().as_matrix()
                for q,s,c in b:
                    pos.append(np.linalg.norm(q-p))
                    ang.append(np.degrees(Rotation.from_matrix(r.T@s).magnitude()))
                    if target is not None:
                        flex.append(np.max(np.abs(c-target)))
                    if action=='idle':
                        curls.append(c)
            if pos and flex:
                print(model,side,len(pos),'max cm/deg',round(max(pos),3),round(max(ang),3),
                      'max finger delta', round(max(flex),2),
                      'idle bend',np.round(np.median(curls,axis=0),1) if curls else 'missing')
                if not np.isfinite(pos+ang+flex).all() or max(pos)>.1 or max(ang)>1 or max(flex)>1:
                    errors += 1
    print('missing',len(missing),missing[:4],'divergent',errors)
    return 3 if missing or partial else int(errors>0)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('reference',type=Path)
    parser.add_argument('trial',type=Path)
    parser.add_argument('--partial',action='store_true')
    args=parser.parse_args()
    raise SystemExit(compare(args.reference,args.trial,args.partial))
