"""Colisões da pele visível, fotograma a fotograma (regra de anatomia do AGENTS.md).

Lê o que `-ShadyportPoseMotionTest -PoseSkin=<pasta>` grava em <pasta>/skin_topology.txt,
<pasta>/skin.bin e <pasta>/prop_*.txt (arma e mochila que o corpo leva) e aplica o mesmo critério do verificador do estudo de knockdown (anatomia.js):
cada vértice da pele pertence ao segmento do osso dominante; os membros são cápsulas com o raio mediano
da própria malha em pose de referência (a 80 %); o tronco e a bacia são fatias elípticas medidas na malha
(a 85 %). Uma parte que entre noutra, no chão, na arma ou na mochila mais de 1,2 cm é uma falha.
A pele com os morphs do corpo escolhido (-StreetPick -StreetSex= -StreetBody=) já vem aplicada.
Também mostra a folga da mão que segura a arma (palma a flutuar).

Uso: python Tests/skin.py <pasta> [--tol 1.2]
"""
import argparse, struct, sys, math
import numpy as np

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("folder")
parser.add_argument("--tol", type=float, default=1.2)
parser.add_argument("--frames")
parser.add_argument("--handoff", action="store_true",
                    help="Check either hand during the 180 ms switch/switch_l shoulder transfer")
parser.add_argument("--release", action="append", default=[], metavar="CASE:START:END",
                    help="Seconds during which the hand deliberately releases the prop")
args = parser.parse_args()
folder, TOL = args.folder, args.tol
if not math.isfinite(TOL) or TOL < 0:
    parser.error("Invalid tolerance")
releases = []
for spec in args.release:
    case, start, end = spec.split(":")
    if not case or not 0 <= float(start) <= float(end) < math.inf:
        parser.error("Invalid release interval")
    releases.append((case, float(start), float(end)))


def seg_of(name):
    s = 'l' if name.endswith('_l') else 'r' if name.endswith('_r') else ''
    if name.startswith('thigh'): return 'coxa_' + s
    if name.startswith('calf'): return 'perna_' + s
    if name.startswith(('foot', 'ball')): return 'pe_' + s
    if name.startswith('upperarm'): return 'braco_' + s
    if name.startswith('lowerarm'): return 'antebraco_' + s
    if name.startswith(('hand', 'index', 'middle', 'ring', 'pinky', 'thumb')): return 'mao_' + s
    if name.startswith('clavicle') or name.startswith(('spine_04', 'spine_05')): return 'tronco'
    if name.startswith(('spine_01', 'spine_02', 'spine_03', 'pelvis', 'root')): return 'bacia'
    if name.startswith('neck'): return 'pescoco'
    if name.startswith('head'): return 'cabeca'
    return None


def segs(s):
    return [('coxa_' + s, 'thigh_' + s, 'calf_' + s), ('perna_' + s, 'calf_' + s, 'foot_' + s),
            ('pe_' + s, 'foot_' + s, 'ball_' + s), ('braco_' + s, 'upperarm_' + s, 'lowerarm_' + s),
            ('antebraco_' + s, 'lowerarm_' + s, 'hand_' + s), ('mao_' + s, 'hand_' + s, 'middle_02_' + s)]


ALL = [('bacia', 'pelvis', 'spine_02'), ('tronco', 'spine_02', 'spine_05'), ('pescoco', 'neck_01', 'head'),
       ('cabeca', 'head', None)] + segs('l') + segs('r')
NEAR = set()
def near(a, b): NEAR.add((a, b)); NEAR.add((b, a))
for s in 'lr':
    near('coxa_' + s, 'perna_' + s); near('perna_' + s, 'pe_' + s); near('coxa_' + s, 'bacia')
    near('braco_' + s, 'antebraco_' + s); near('antebraco_' + s, 'mao_' + s); near('braco_' + s, 'tronco')
near('bacia', 'tronco'); near('tronco', 'pescoco'); near('pescoco', 'cabeca')

# Topologia: ossos em pose de referência e vértices amostrados com o osso dominante.
names, bind, vb, vp = [], [], [], []
for line in open(folder + '/skin_topology.txt'):
    p = line.split()
    if p[0] == 'bones': continue
    if p[0] == 'v': vb.append(int(p[1])); vp.append([float(x) for x in p[2:5]])
    else: names.append(p[0]); bind.append([float(x) for x in p[2:5]])
bind, vp = np.array(bind), np.array(vp)
index = {n: i for i, n in enumerate(names)}
vseg = np.array([seg_of(names[b]) or '' for b in vb])


def capsules(bp):
    caps = {}
    for k, a, b in ALL:
        A = bp[index[a]]
        B = bp[index[b]] if b else A + (bp[index['head']] - bp[index['neck_01']]) / np.linalg.norm(bp[index['head']] - bp[index['neck_01']]) * 17
        caps[k] = (A, B)
    return caps


def seg_dist(P, A, B):
    d = B - A; t = np.clip(((P - A) @ d) / max(d @ d, 1e-9), 0, 1)
    return np.linalg.norm(P - (A + t[:, None] * d), axis=1), t


# Raios: mediana da distância da própria pele ao eixo, em pose de referência.
caps0 = capsules(bind)
R = {}
for k in caps0:
    m = vseg == k
    if m.sum(): R[k] = float(np.median(seg_dist(vp[m], *caps0[k])[0]))

# Tronco e bacia em fatias elípticas (largura e profundidade reais da malha a cada altura).
sp = ['pelvis', 'spine_01', 'spine_02', 'spine_03', 'spine_04', 'spine_05', 'neck_01']
bz = [bind[index[n]][2] for n in sp]
lo, hi, N = bz[0] - 12, bz[6], 14
trunk_mask = (vseg == 'tronco') | (vseg == 'bacia')
bands = []
for k in range(N):
    z0, z1 = lo + k / N * (hi - lo), lo + (k + 1) / N * (hi - lo)
    m = trunk_mask & (vp[:, 2] >= z0) & (vp[:, 2] < z1)
    if m.sum() < 20: continue
    xs, ys = vp[m, 0], vp[m, 1]
    q = lambda a, f: np.quantile(a, f)
    z = (z0 + z1) / 2
    bone = min(sp[:6], key=lambda n: abs(bind[index[n]][2] - z))
    bands.append(dict(z=z, x0=(q(xs, .03) + q(xs, .97)) / 2, y0=(q(ys, .03) + q(ys, .97)) / 2,
                      a=(q(xs, .97) - q(xs, .03)) / 2, b=(q(ys, .97) - q(ys, .03)) / 2, bone=index[bone], h=(hi - lo) / N))


def trunk_depth(P, M):
    best = np.zeros(len(P))
    for b in bands:
        m = M[b['bone']]
        pb = (P - m[3]) @ np.linalg.inv(m[:3])  # de volta à pose de referência deste osso
        ok = np.abs(pb[:, 2] - b['z']) <= b['h'] / 2
        u = (pb[:, 0] - b['x0']) / (b['a'] * .85); v = (pb[:, 1] - b['y0']) / (b['b'] * .85)
        r = np.hypot(u, v)
        d = np.where(ok & (r < 1), (1 - r) * min(b['a'], b['b']) * .85, 0)
        best = np.maximum(best, d)
    return best


def frames():
    import mmap
    with open(folder + '/skin.bin', 'rb') as source:
        if not source.seek(0, 2):
            return
        data = mmap.mmap(source.fileno(), 0, access=mmap.ACCESS_READ)
    o = 0
    while o < len(data):
        case = data[o:o + 16].split(b'\0')[0].decode(); o += 16
        design, age, floor, n_items = struct.unpack_from('4f', data, o); o += 16
        items = []
        for _ in range(int(n_items)):
            name = data[o:o + 32].split(b'\0')[0].decode(); o += 32
            items.append((name, struct.unpack_from('10f', data, o))); o += 40
        n = int(struct.unpack_from('f', data, o)[0]); o += 4
        P = np.frombuffer(data, '<f4', n * 3, o).reshape(n, 3).astype(float); o += n * 12
        nb = int(struct.unpack_from('f', data, o)[0]); o += 4
        M = np.frombuffer(data, '<f4', nb * 12, o).reshape(nb, 4, 3).astype(float); o += nb * 48
        yield case, int(design), age, floor, items, P, M


# Malhas que o corpo leva (arma, mochila), no seu próprio espaço.
props = {}
open_meshes = set()
def prop(name):
    if name not in props:
        try:
            v, f = [], []
            for line in open(f'{folder}/prop_{name}.txt'):
                p = line.split()
                (v if p[0] == 'v' else f).append([float(x) for x in p[1:]] if p[0] == 'v' else [int(x) for x in p[1:]])
            props[name] = (np.array(v), np.array(f))
            # As costuras UV duplicam posições. Soldar apenas para contar arestas.
            if f:
                _, ids = np.unique(np.asarray(v), axis=0, return_inverse=True)
                faces = ids.reshape(-1)[np.asarray(f)]
                edges = np.sort(np.stack((faces, np.roll(faces, 1, axis=1)), axis=2).reshape(-1, 2), axis=1)
                if np.any(np.unique(edges, axis=0, return_counts=True)[1] != 2):
                    open_meshes.add(name)
        except FileNotFoundError:
            props[name] = None
    return props[name]


def quat_matrix(x, y, z, w):
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def tri_distance(P, A, B, C):
    """Distância de cada ponto a cada triângulo (N x T)."""
    ab, ac = B - A, C - A
    ap = P[:, None, :] - A[None]
    d1, d2 = (ap * ab).sum(-1), (ap * ac).sum(-1)
    bp = P[:, None, :] - B[None]; d3, d4 = (bp * ab).sum(-1), (bp * ac).sum(-1)
    cp = P[:, None, :] - C[None]; d5, d6 = (cp * ab).sum(-1), (cp * ac).sum(-1)
    va = d3 * d6 - d5 * d4; vb = d5 * d2 - d1 * d6; vc = d1 * d4 - d3 * d2
    den = np.where(np.abs(va + vb + vc) < 1e-12, 1e-12, va + vb + vc)
    v = np.clip(vb / den, 0, 1); w = np.clip(vc / den, 0, 1)
    s = np.maximum(v + w, 1); v, w = v / s, w / s
    Q = A[None] + v[..., None] * ab[None] + w[..., None] * ac[None]
    best = np.linalg.norm(P[:, None, :] - Q, axis=-1)
    # Arestas, para os casos fora da face.
    for X, Y in ((A, B), (B, C), (C, A)):
        e = Y - X; t = np.clip(((P[:, None, :] - X[None]) * e[None]).sum(-1) / np.maximum((e * e).sum(-1), 1e-12)[None], 0, 1)
        best = np.minimum(best, np.linalg.norm(P[:, None, :] - (X[None] + t[..., None] * e[None]), axis=-1))
    return best.min(1)


def inside(P, A, B, C):
    """Paridade de um raio inclinado: dentro de uma malha fechada."""
    D = np.array([.0131, .0071, 1.]); D /= np.linalg.norm(D)
    e1, e2 = B - A, C - A
    h = np.cross(D, e2); a = (e1 * h).sum(-1)
    ok = np.abs(a) > 1e-9; f = np.where(ok, 1 / np.where(ok, a, 1), 0)
    s = P[:, None, :] - A[None]
    u = f[None] * (s * h[None]).sum(-1)
    q = np.cross(s, e1[None])
    v = f[None] * (q * D).sum(-1)
    t = f[None] * (q * e2[None]).sum(-1)
    hit = ok[None] & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1e-6)
    return hit.sum(1) % 2 == 1


def contact_inside(points, A, B, C, name):
    # A paridade de um raio isolado depende de onde sai numa malha aberta.
    # Verificar os dois sentidos em três eixos. Um empate conta como contacto.
    first = inside(points, A, B, C)
    if name not in open_meshes:
        return first
    votes = first.astype(np.uint8)
    for axis, sign in ((0, -1), (1, 1), (1, -1), (2, 1), (2, -1)):
        votes += inside(*(sign * np.roll(x, axis, axis=1) for x in (points, A, B, C)))
    return votes >= 3


_hulls = {}


def reject_exterior(name, points, inside_mask, rotation, translation, scale):
    """A split ray vote on an open surface cannot put an exterior point inside."""
    if name not in open_meshes or not inside_mask.any():
        return
    if name not in _hulls:
        from scipy.spatial import ConvexHull, QhullError
        try:
            _hulls[name] = ConvexHull(props[name][0]).equations
        except QhullError:
            # A flat or degenerate mesh supplies no reliable volume bound.
            _hulls[name] = None
    planes = _hulls[name]
    if planes is None or min(map(abs, scale)) < 1e-8:
        return
    # Test supporting planes in mesh space, including reflected attachments.
    # Leave ambiguous points to the original ray test.
    candidates = np.flatnonzero(inside_mask)
    local = np.linalg.solve(rotation, (points[candidates] - translation).T).T / scale
    for i in range(0, len(local), 64):
        outside = (local[i:i+64] @ planes[:, :3].T + planes[:, 3]).max(axis=1) > 1e-5
        inside_mask[candidates[i:i+64][outside]] = False


accessories = {'SM_' + part for part in (
    'Boia', 'VigiaFarol', 'Astrolabio', 'DobraCais', 'EstivaDupla', 'PorDoSol',
    'Concha', 'Rebojo', 'BrumaBaixa', 'TagFarol', 'TagMare')}
worst = {}
count = 0
grips = {}
missing = set()
report = None
if args.frames:
    import csv
    report = open(args.frames, 'w', newline='', encoding='utf-8')
    writer = csv.writer(report)
    writer.writerow(['frame', 'case', 'design', 'seconds', 'contact', 'depth_cm'])
# On a banked bike, the road is not horizontal in the rider's frame.
from pathlib import Path
road_file = Path(folder) / 'skin_road.txt'
road_planes = {}
if road_file.exists():
    for row in road_file.read_text(encoding='utf-8').splitlines():
        model, time, nx, ny, nz, offset = map(float, row.split())
        road_planes[int(model), float(np.float32(time))] = (np.array([nx, ny, nz]), offset)
previous_case = None
transfer_start = -math.inf
for case, design, age, floor, items, P, M in frames():
    count += 1
    if args.handoff and case != previous_case:
        # SetHandMirror changes the preferred side before the weapon changes hands.
        transfer_start = age if {previous_case, case} == {'switch', 'switch_l'} else -math.inf
        previous_case = case
    transferring = 0 <= age - transfer_start < .18
    bp = np.einsum('i j, i j k -> i k', bind, M[:, :3]) + M[:, 3]
    caps = capsules(bp)
    hits = {}
    def put(key, d):
        if d > hits.get(key, 0): hits[key] = d
    plane = road_planes.get((design, age)) if case in ('Vento', 'Faisca') else None
    under = plane[1] - P @ plane[0] if plane is not None else floor - P[:, 2]
    for s in set(vseg[under > TOL]): put('chao<-' + s, under[(vseg == s)].max())
    for k, (A, B) in caps.items():
        if k in ('tronco', 'bacia') or k not in R: continue
        dist, _ = seg_dist(P, A, B)
        d = R[k] * .8 - dist
        for s in set(vseg[d > TOL]):
            if s and s != k and (s, k) not in NEAR: put(s + '->' + k, d[vseg == s].max())
    td = trunk_depth(P, M)
    for s in set(vseg[td > TOL]):
        if not s or s in ('tronco', 'bacia', 'pescoco'): continue
        m = vseg == s
        A, B = caps[s]
        _, t = seg_dist(P[m], A, B)
        keep = ~((s.startswith('braco_') & (t < .35)) | (s.startswith('coxa_') & (t < .4)))
        if keep.any() and td[m][keep].max() > TOL: put(s + '->tronco', td[m][keep].max())
    for name, (lx, ly, lz, qx, qy, qz, qw, sx, sy, sz) in items:
        mesh = prop(name)
        if mesh is None or not len(mesh[1]):
            missing.add(name)
            continue
        V = (mesh[0] * [sx, sy, sz]) @ quat_matrix(qx, qy, qz, qw).T + [lx, ly, lz]
        margin = max(3, TOL)
        lo_, hi_ = V.min(0) - margin, V.max(0) + margin
        near_ = np.all((P >= lo_) & (P <= hi_), axis=1) & (vseg != '')
        required = (name != 'SM_Duffel' and name not in accessories and
                    not any(c == case and a <= age <= b for c, a, b in releases))
        palm = vseg == ('mao_l' if case.endswith('_l') else 'mao_r')
        if transferring:
            palm = (vseg == 'mao_l') | (vseg == 'mao_r')
        if required and not (palm & near_).any():
            if not palm.any():
                missing.add(case + '/hand')
            else:
                # Far away is still a measurement. Include the palm in the distance query.
                near_ |= palm
        if not near_.any(): continue
        A, B, C = V[mesh[1][:, 0]], V[mesh[1][:, 1]], V[mesh[1][:, 2]]
        idx = np.nonzero(near_)[0]
        dist = np.concatenate([tri_distance(P[idx[i:i + 64]], A, B, C) for i in range(0, len(idx), 64)])
        ins = np.concatenate([contact_inside(P[idx[i:i + 64]], A, B, C, name) for i in range(0, len(idx), 64)])
        reject_exterior(name, P[idx], ins, quat_matrix(qx, qy, qz, qw), [lx, ly, lz], [sx, sy, sz])
        depth = np.where(ins, dist, 0)
        for s_ in set(vseg[idx][depth > TOL]): put(s_ + '->' + name, depth[vseg[idx] == s_].max())
        hand = palm[idx]
        # Attachments participate in collisions but are not the palm contact.
        if required and hand.any():
            gap = np.where(ins[hand], 0, dist[hand]).min()
            key = (case + '_transfer' if transferring else case, design, name)
            if not np.isfinite(gap):
                missing.add(case + '/' + name)
            elif gap > TOL and report:
                writer.writerow([count - 1, case, design, age, 'grip_gap:' + name, gap])
            grips[key] = max(grips.get(key, 0), gap)
    for k, d in hits.items():
        if report:
            writer.writerow([count - 1, case, design, age, k, d])
        key = (case, design, k)
        if d > worst.get(key, (0, 0))[0]: worst[key] = (d, age)

if report:
    report.close()
if not count:
    print('SHADYPORT_TEST INCOMPLETE skin: sem fotogramas')
    sys.exit(3)
print(f'{count} fotogramas verificados, tolerância {TOL} cm')
for (case, design, name), gap in sorted(grips.items()):
    side = 'esquerda' if case.endswith('_l') else 'direita'
    if case.endswith('_transfer'):
        side = 'mais próxima'
    print(f'PEGA {case} d{design} {name}: folga máxima da mão {side} {gap:.1f} cm' + ('  <- a flutuar' if gap > TOL else ''))
if not worst:
    print('SEM COLISOES')
for (case, design, k), (d, age) in sorted(worst.items(), key=lambda x: -x[1][0]):
    print(f'COLISAO {case} d{design} {k}: {d:.1f} cm (t={age:.2f} s)')
if missing:
    print('Missing measurements:', sorted(missing))
if worst or any(gap > TOL for gap in grips.values()):
    print('SHADYPORT_TEST FAIL skin')
    sys.exit(1)
if missing:
    print('SHADYPORT_TEST INCOMPLETE skin')
    sys.exit(3)
print('SHADYPORT_TEST PASS skin')
