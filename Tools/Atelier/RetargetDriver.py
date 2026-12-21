"""Move the baked motion from the proportions of one driver skeleton to another.

    1. Gesture11Ref.py writes the bind pose of SK_Driver (SHADYPORT_GESTURE11_REF names the file).
    2. python -B Tools/Atelier/RetargetDriver.py --new driver.json

The exporters bake on StudyRig.json, the proportions the approved studies were made with, into
Assets/Characters/Motion. This tool turns those clips into the ones the game reads. Never edit the results.

Both skeletons share bone names and bone axes, so local rotations stay valid. This tool recomputes what
depends on lengths: pelvis height and travel, source speeds, hand contacts and the component-space cash clip.
Keep the bind pose of SK_Driver out of Git: the street characters are licensed.
Sniff.bin and syringe_gasp_grip.bin only carry offsets local to the hand and the head: copied unchanged.
"""
import argparse, json, shutil, struct
from pathlib import Path
import numpy as np


def mul(a, b):
    ax, ay, az, aw = np.moveaxis(a, -1, 0); bx, by, bz, bw = np.moveaxis(b, -1, 0)
    return np.stack([aw*bx+ax*bw+ay*bz-az*by, aw*by-ax*bz+ay*bw+az*bx,
                     aw*bz+ax*by-ay*bx+az*bw, aw*bw-ax*bx-ay*by-az*bz], -1)


def inv(q): return q*np.array([-1., -1., -1., 1.])


def rot(q, v):
    q, v = np.broadcast_arrays(q[..., :], np.concatenate([v, np.zeros(v.shape[:-1]+(1,))], -1))
    t = 2*np.cross(q[..., :3], v[..., :3])
    return v[..., :3]+q[..., 3:]*t+np.cross(q[..., :3], t)


def unit(v): return v/np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)


def between(a, b):
    a, b = unit(a), unit(b)
    return unit(np.concatenate([np.cross(a, b), 1+np.sum(a*b, -1, keepdims=True)], -1))


def smooth(a, b, x):
    x = np.clip((x-a)/(b-a), 0, 1)
    return x*x*(3-2*x)


FOLD = 143.   # The elbow limit is 145 degrees.


class Rig:
    """Joints of one skeleton with the axes of the old one."""
    def __init__(self, axes, joints):
        self.names = list(axes); self.at = {n: i for i, n in enumerate(self.names)}
        self.parent = [self.at.get(axes[n]['parent'], -1) for n in self.names]
        self.rest = np.array([axes[n]['rot'] for n in self.names], float)
        self.pos = np.array([joints[n]['pos'] for n in self.names], float)
        self.local = self.rest.copy(); self.off = self.pos.copy()
        for i, p in enumerate(self.parent):
            if p >= 0:
                assert p < i
                self.local[i] = mul(inv(self.rest[p]), self.rest[i])
                self.off[i] = rot(inv(self.rest[p]), self.pos[i]-self.pos[p])

    def solve(self, local, pelvis):
        n = local.shape[0]
        W = np.empty((n, len(self.names), 4)); P = np.empty((n, len(self.names), 3))
        hip = self.at['pelvis']
        for i, p in enumerate(self.parent):
            if p < 0: W[:, i] = local[:, i]; P[:, i] = self.off[i]; continue
            W[:, i] = mul(W[:, p], local[:, i])
            P[:, i] = P[:, p]+rot(W[:, p], pelvis if i == hip else np.broadcast_to(self.off[i], (n, 3)))
        return W, P

    def reach(self, local, pelvis, side, target, swing=0.):
        """Two-bone IK that keeps the bend side and the turn of the hand. Returns the miss in cm."""
        W, P = self.solve(local, pelvis)
        u, l, h = (self.at[f'{b}_{side}'] for b in ('upperarm', 'lowerarm', 'hand'))
        A, B, C = P[:, u], P[:, l], P[:, h]
        a, b = np.linalg.norm(B-A, axis=-1), np.linalg.norm(C-B, axis=-1)
        want = np.linalg.norm(target-A, axis=-1); d = np.clip(want, np.sqrt(a*a+b*b-2*a*b*np.cos(np.radians(180-FOLD))), (a+b)*.997)
        axis = unit(target-A); pole = (B-A)-axis*np.sum((B-A)*axis, -1, keepdims=True); pole = unit(pole)
        out = np.array([1. if side == 'l' else -1., 0, 0]); out = out-axis*(axis@out)[:, None]; pole = unit(pole+swing*(out-pole*np.sum(out*pole, -1, keepdims=True)))
        cos = np.clip((a*a+d*d-b*b)/(2*a*d), -1, 1)
        E = A+axis*(a*cos)[:, None]+pole*(a*np.sqrt(1-cos*cos))[:, None]
        q1 = between(B-A, E-A); Wu = mul(q1, W[:, u]); Wl = mul(q1, W[:, l])
        fore = rot(q1, C-B); q2 = between(fore, A+axis*d[:, None]-E); Wl = mul(q2, Wl)
        local[:, u] = mul(inv(W[:, self.parent[u]]), Wu)
        local[:, l] = mul(inv(Wu), Wl); local[:, h] = mul(inv(Wl), W[:, h])
        return np.maximum(0, want-(a+b)*.997)


class Reader:
    def __init__(self, data): self.data, self.i = data, 0
    def get(self, fmt):
        v = struct.unpack_from('<'+fmt, self.data, self.i); self.i += struct.calcsize('<'+fmt); return v
    def names(self, n):
        out = []
        for _ in range(n):
            size, = self.get('H'); out.append(self.data[self.i:self.i+size].decode()); self.i += size
        return out
    def floats(self, rows, width):
        a = np.frombuffer(self.data, '<f4', rows*width, self.i).reshape(rows, width).astype(float).copy()
        self.i += rows*width*4; return a


def expand(rig, names, q):
    local = np.repeat(rig.local[None], q.shape[0], 0)
    for k, n in enumerate(names):
        if n in rig.at: local[:, rig.at[n]] = q[:, k]
    return local


def quats(a): return unit(a.reshape(a.shape[0], -1, 4))


def pelvis(old, new, local, hips, ground):
    """Scale the travel by the legs and rest the lowest joint at the height it had."""
    _, P = old.solve(local, hips); moved = hips*LEG
    _, N = new.solve(local, moved)
    I = [old.at[n] for n in ground]
    moved[:, 2] += P[:, I, 2].min(1)-N[:, I, 2].min(1)
    return moved


# Reach in cm over which a contact fades, and its weight. The worn skins keep their thickness, so gaps are not scaled.
CONTACT = {'head': (16., 34., 1.), 'spine_05': (22., 42., 1.), 'spine_03': (18., 34., 1.),
           'thigh_l': (16., 32., 1.), 'thigh_r': (16., 32., 1.), 'calf_l': (14., 28., 1.), 'calf_r': (14., 28., 1.)}
FEET = ['foot_l', 'foot_r', 'ball_l', 'ball_r']


def lean(rig, local, pelvis, side, target, report):
    """Bend from the waist, only as far as the arm falls short of its target."""
    base = local.copy(); short = rig.reach(local.copy(), pelvis, side, target)
    W, P = rig.solve(base, pelvis); i, u = rig.at['spine_01'], rig.at['upperarm_'+side]
    arm = P[:, u]-P[:, i]; q = between(arm, arm+unit(target-P[:, u])*(short*1.35)[:, None])
    base[:, i] = mul(inv(W[:, rig.parent[i]]), mul(q, W[:, i]))
    angle = np.degrees(2*np.arccos(np.clip(np.abs(q[:, 3]), 0, 1))).max()
    report['lean_deg'] = round(float(max(angle, report.get('lean_deg', 0))), 2)
    return base


def contacts(old, new, local, hips, moved, report, other=None, room=0., swing=0.):
    """Hands keep their place against the body, the other hand and, if given, the second body."""
    W, P = old.solve(local, hips); out = local.copy(); miss = 0
    for side in 'lr':
        h = old.at['hand_'+side]; n_w, n_p = new.solve(out, moved)
        total = np.zeros(len(local)); shift = np.zeros((len(local), 3))
        def add(ow, op, nw, np_, limits):
            nonlocal total, shift
            near, far, weight = limits
            gap = P[:, h]-op; w = weight*(1-smooth(near, far, np.linalg.norm(gap, axis=-1)))
            goal = np_+rot(nw, rot(inv(ow), gap))
            total += w; shift += w[:, None]*(goal-n_p[:, h])
        for n, limits in CONTACT.items():
            i = old.at[n]; add(W[:, i], P[:, i], n_w[:, i], n_p[:, i], limits)
        if side == 'r':
            i = old.at['hand_l']; add(W[:, i], P[:, i], n_w[:, i], n_p[:, i], (24., 44., 40.))   # Both hands on one object.
        if other:
            for i in range(1, len(old.names)):
                add(other[0][:, i], other[1][:, i], other[2][:, i], other[3][:, i], (9., 20., 1.))
        target = n_p[:, h]+shift/np.maximum(total, 1)[:, None]
        if room:   # The shorter torso brings the belly closer to the hands.
            c = old.at['spine_05']; near = 1-smooth(26., 46., np.linalg.norm(P[:, h]-P[:, c], axis=-1))
            if side == 'r': near = np.maximum(near, given*(1-smooth(24., 44., np.linalg.norm(P[:, h]-P[:, old.at['hand_l']], axis=-1)))); pushed = near-given*(1-smooth(24., 44., np.linalg.norm(P[:, h]-P[:, old.at['hand_l']], axis=-1)))
            else: given = near; pushed = near
            front = rot(mul(n_w[:, c], np.broadcast_to(inv(new.rest[c]), n_w[:, c].shape)), np.array([0., 1., 0.]))
            target = target+front*(room*pushed)[:, None]
        if other: out = lean(new, out, moved, side, target, report)
        miss = max(miss, new.reach(out, moved, side, target, swing).max())
    report['reach_short_cm'] = round(float(max(miss, report.get('reach_short_cm', 0))), 2)
    return out


def write(names, source, local, rig, q, like):
    for k, n in enumerate(names):
        if n in rig.at and source(n): q[:, k] = local[:, rig.at[n]]
    q = q.reshape(like.shape); prev = like.reshape(like.shape[0], -1, 4)
    out = q.reshape(prev.shape); out *= np.where(np.sum(out*prev, -1, keepdims=True) < 0, -1, 1)
    return out.reshape(like.shape)


def cycles(old, new, data, report):
    r = Reader(data); magic, _, bones, count, _ = r.get('4s3If'); names = r.names(bones)
    if magic == b'GASP': r.get('10fI')
    out = bytearray(data)
    for _ in range(count):
        r.get('i')
        if magic == b'GASL': at = r.i; speed, = r.get('f'); struct.pack_into('<f', out, at, speed*LEG)
        _, frames = r.get('fi'); at = r.i; a = r.floats(frames, 5+4*bones)
        local = expand(old, names, quats(a[:, 5:])); a[:, 1:4] = pelvis(old, new, local, a[:, 1:4], FEET)
        out[at:r.i] = a.astype('<f4').tobytes()
    assert r.i == len(data)
    return bytes(out)


def body(old, new, data, report, helper=None):
    r = Reader(data); _, _, bones, frames, _, _ = r.get('4s3I2f'); names = r.names(bones); at = r.i
    a = r.floats(frames, 4+4*bones+6); assert r.i == len(data)
    local = expand(old, names, quats(a[:, 4:-6])); hips = a[:, 1:4].copy()
    everything = [n for n in old.names if n != 'root' and not n.startswith('ik_') and n not in ('center_of_mass', 'interaction')]
    moved = pelvis(old, new, local, hips, everything)
    fixed = contacts(old, new, local, hips, moved, report, helper and helper(frames))
    a[:, 1:4] = moved
    a[:, 4:-6] = write(names, lambda n: True, fixed, old, quats(a[:, 4:-6]).copy(), a[:, 4:-6])
    return data[:at]+a.astype('<f4').tobytes(), (local, hips, fixed, moved)


def upper(old, new, data, report, pill=False):
    r = Reader(data); _, _, bones, frames, modes, _, _ = r.get('4s4I2f'); names = r.names(bones); at = r.i
    a = r.floats(frames*modes, 25+4*bones); assert r.i == len(data); q = quats(a[:, 25:])
    additive = [n.startswith(('spine_', 'neck_')) or n == 'head' for n in names]
    pose = q.copy()
    for k, n in enumerate(names):
        if additive[k]: pose[:, k] = mul(np.broadcast_to(old.local[old.at[n]], pose[:, k].shape), q[:, k])
    local = expand(old, names, pose); rest = np.repeat(old.pos[None, old.at['pelvis']], len(a), 0)
    moved = np.repeat(new.pos[None, new.at['pelvis']], len(a), 0)
    fixed = contacts(old, new, local, rest, moved, report, room=1.6, swing=.12)
    arms = lambda n: n.startswith(('upperarm_', 'lowerarm_', 'hand_')) and n[:-2] in ('upperarm', 'lowerarm', 'hand')
    a[:, 25:] = write(names, arms, fixed, old, q, a[:, 25:])
    if pill:   # The toss starts at the neck of the bottle, seen from the chest. The mouth belongs to the head and stays.
        W, P = old.solve(local, rest); X, N = new.solve(fixed, moved); early = a[:, 0] < 1; c, h = old.at['spine_05'], old.at['hand_r']
        place = P[:, c]+rot(W[:, c], a[:, 11:14]); there = N[:, h]+rot(X[:, h], rot(inv(W[:, h]), place-P[:, h]))
        a[early, 11:14] = rot(inv(X[:, c]), there-N[:, c])[early]
    return data[:at]+a.astype('<f4').tobytes()


def cash(old, new, data, report):
    r = Reader(data); _, _, bones, frames, kinds, *_ = r.get('4s4I5f'); names = r.names(bones); at = r.i
    k = np.frombuffer(data, '<i2', offset=at).reshape(kinds*frames, bones+1, 7).astype(float)
    P = k[:, :, :3]*.01; Q = unit(k[:, :, 3:]); I = [old.at[n] for n in names]
    W = np.repeat(old.rest[None], len(k), 0); W[:, I] = mul(Q[:, 1:], np.broadcast_to(old.rest[I], Q[:, 1:].shape))
    local = np.repeat(old.local[None], len(k), 0)
    for i in I:
        p = old.parent[i]; local[:, i] = mul(inv(W[:, p]), W[:, i])
    hip = old.at['pelvis']; root = old.parent[hip]
    hips = rot(np.broadcast_to(inv(old.rest[root]), (len(k), 4)), P[:, 1+names.index('pelvis')]-old.pos[root])
    moved = pelvis(old, new, local, hips, FEET); fixed = contacts(old, new, local, hips, moved, report)
    for side in 'lr':   # The stack stays on the table: the hand holding it goes where it went.
        h = old.at['hand_'+side]; was = P[:, 1+names.index('hand_'+side)]; _, now = new.solve(fixed, moved)
        near = 1-smooth(14., 26., np.linalg.norm(was-P[:, 0], axis=-1)); table = smooth(18., 34., P[:, 0, 1])
        short = new.reach(fixed, moved, side, now[:, h]+(near*table)[:, None]*(was-now[:, h]))
        report['cash_short_'+side] = round(float(short.max()), 2)
    W, N = new.solve(fixed, moved)
    for side in 'lr':   # Off the table the stack travels with the hand that carries it.
        i = 1+names.index('hand_'+side); h = old.at['hand_'+side]
        held = (1-smooth(14., 26., np.linalg.norm(P[:, i]-P[:, 0], axis=-1)))*(1-smooth(18., 34., P[:, 0, 1]))
        k[:, 0, :3] += np.rint(held[:, None]*(N[:, h]-P[:, i])*100)
    k[:, 1:, :3] = np.rint(N[:, I]*100)
    d = mul(W[:, I], np.broadcast_to(inv(old.rest[I]), W[:, I].shape)); d *= np.where(np.sum(d*Q[:, 1:], -1, keepdims=True) < 0, -1, 1)
    k[:, 1:, 3:] = np.rint(unit(d)*32767); assert np.abs(k).max() <= 32767
    return data[:at]+k.astype('<i2').tobytes()


def main():
    global LEG
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    root = Path(__file__).resolve().parents[2]
    p.add_argument('--new', type=Path, required=True, help='Bind pose of SK_Driver, from Gesture11Ref.py')
    p.add_argument('--old', type=Path, default=root/'Tools/Atelier/StudyRig.json')
    p.add_argument('--source', type=Path, default=root/'Assets/Characters/Motion')
    p.add_argument('--out', type=Path, default=root/'Content/Shadyport/Motion')
    p.add_argument('--helper', type=float, nargs=3, default=(-60., -7.7, 0.), help='ShadyportDownClip::HelperPlace')
    a = p.parse_args()
    T, R = ({n: {'parent': b['parent'], 'pos': b['position'], 'rot': b['world']} for n, b in json.loads(f.read_text()).items()} for f in (a.old, a.new))
    assert a.source.resolve() != a.out.resolve(), 'Retarget from the originals into another folder'
    old, new = Rig(T, T), Rig(T, R)
    leg = lambda x: sum(np.linalg.norm(x.pos[x.at[m]]-x.pos[x.at[n]]) for m, n in (('thigh_l', 'calf_l'), ('calf_l', 'foot_l')))
    LEG = leg(new)/leg(old); print(f'leg ratio {LEG:.4f}')
    pair = {}; place, near = np.array([-66., -8., 0.]), np.array(a.helper); yaw = np.radians(-90)/2; turn = np.array([0, 0, np.sin(yaw), np.cos(yaw)])
    files = sorted(a.source.rglob('*.bin'), key=lambda f: ('helper' in f.name, f.name))
    for f in files:
        data = f.read_bytes(); magic = data[:4]; report = {}; to = a.out/f.relative_to(a.source); to.parent.mkdir(parents=True, exist_ok=True)
        if magic in (b'G11B', b'GASP', b'GASL'): done = cycles(old, new, data, report)
        elif magic == b'ERGB':
            helper = None
            if f.stem.endswith('_helper'):
                l0, h0, l1, h1 = pair[f.stem.replace('_helper', '_downed')]
                def helper(n):
                    # The patient seen from the helper's own frame.
                    out = []
                    for rig, loc, hip, spot in ((old, l0, h0, place), (new, l1, h1, near)):
                        w, x = rig.solve(loc, hip); b = np.broadcast_to(inv(turn), w.shape)
                        out += [mul(b, w), rot(b, x-spot)]
                    assert len(out[0]) == n; return out
            done, pair[f.stem] = body(old, new, data, report, helper)
        elif magic == b'PSTB': done = upper(old, new, data, report, f.stem == 'PillsToss')
        elif magic == b'CASH': done = cash(old, new, data, report)
        elif f.name in ('Sniff.bin', 'syringe_gasp_grip.bin'): shutil.copyfile(f, to); print(f.name, 'unchanged'); continue
        else: raise SystemExit(f'Unknown clip {f}')
        assert len(done) == len(data); to.write_bytes(done); print(f.name, report)


if __name__ == '__main__': main()
