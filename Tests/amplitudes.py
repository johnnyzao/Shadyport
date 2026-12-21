"""Amplitudes articulares, fotograma a fotograma (regra de anatomia do AGENTS.md).

Lê o mesmo que `Tests/skin.py`: <pasta>/skin_topology.txt e <pasta>/skin.bin, gravados por
`-ShadyportPoseMotionTest -PoseSkin=<pasta>` (também com `-PoseRepair`). Mede os ângulos como o verificador
do estudo de knockdown (anatomia.js, `joints()` e `limits()`), a partir da pose de referência do corpo
visível, e acrescenta o punho (flexão, desvio e prono-supinação) da tabela do AGENTS.md.

O espaço do componente do Unreal (X à esquerda do corredor, Y à frente, Z para cima) passa para o do
anatomia.js (x à esquerda, y para cima, z à frente) trocando Y e Z.

Uso: python Tests/amplitudes.py <pasta> [--caso repair] [--strict]
Com --strict, compara cada ângulo antes do arredondamento, sem a folga de 1°.
"""
import math, struct, sys
import numpy as np

folder = sys.argv[1]
only = sys.argv[sys.argv.index('--caso') + 1] if '--caso' in sys.argv else None

# Amplitudes do AGENTS.md (graus); o anatomia.js aceita 1° de folga.
ROM = dict(hipFlex=(-20, 120), hipAbd=(-25, 45), hipRot=(-40, 40), knee=(0, 150), elbow=(0, 145),
           ankleFlex=(-20, 50), ankleSide=(-20, 20), wristFlex=(-70, 75), wristDev=(-25, 25), wristTwist=(-95, 95),
           neckPitch=(-60, 50), neckYaw=(-75, 75), neckRoll=(-40, 40),
           spinePitch=(-35, 70), spineYaw=(-40, 40), spineRoll=(-35, 35), shoulderExt=(0, 60), shoulderRot=(-90, 70))
SLACK = 0.0 if '--strict' in sys.argv[2:] else 1.0

names, bind = [], []
for line in open(folder + '/skin_topology.txt'):
    p = line.split()
    if p[0] in ('bones', 'v'): continue
    names.append(p[0]); bind.append([float(x) for x in p[2:5]])
index = {n: i for i, n in enumerate(names)}
P = np.array([[1, 0, 0], [0, 0, 1], [0, 1, 0]], float)  # troca Y e Z
bind = np.array(bind) @ P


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
        o += int(n_items) * 72
        n = int(struct.unpack_from('f', data, o)[0]); o += 4 + n * 12
        nb = int(struct.unpack_from('f', data, o)[0]); o += 4
        M = np.frombuffer(data, '<f4', nb * 12, o).reshape(nb, 4, 3).astype(float); o += nb * 48
        yield case, int(design), age, M


def unit(v): return v / max(np.linalg.norm(v), 1e-9)
def ang(a, b): return math.degrees(math.acos(np.clip(unit(a) @ unit(b), -1, 1)))


def quat(R):
    """Quaternião (x, y, z, w) de uma matriz de rotação (colunas)."""
    t = np.trace(R)
    if t > 0:
        s = math.sqrt(t + 1) * 2; w = s / 4
        x, y, z = (R[2, 1] - R[1, 2]) / s, (R[0, 2] - R[2, 0]) / s, (R[1, 0] - R[0, 1]) / s
    else:
        i = int(np.argmax(np.diag(R))); j, k = (i + 1) % 3, (i + 2) % 3
        s = math.sqrt(1 + R[i, i] - R[j, j] - R[k, k]) * 2
        q = [0, 0, 0]; q[i] = s / 4; q[j] = (R[j, i] + R[i, j]) / s; q[k] = (R[k, i] + R[i, k]) / s
        w = (R[k, j] - R[j, k]) / s; x, y, z = q
    return (np.array([x, y, z]), w) if w >= 0 else (-np.array([x, y, z]), -w)


def twist(R, axis):
    v, w = quat(R)
    return math.degrees(2 * math.atan2(v @ unit(axis), w))


def euler_yxz(R):
    x = math.asin(-np.clip(R[1, 2], -1, 1))
    if abs(R[1, 2]) < .9999999: y, z = math.atan2(R[0, 2], R[2, 2]), math.atan2(R[1, 0], R[1, 1])
    else: y, z = math.atan2(-R[2, 0], R[0, 0]), 0.
    return math.degrees(x), math.degrees(y), math.degrees(z)


def joints(M):
    # Linha do Unreal: p_vivo = p_ref @ M[:3] + M[3]. Em colunas e já no referencial do anatomia.js:
    delta = {n: P @ M[i, :3].T @ P for n, i in index.items()}
    pos = {n: bind[i] @ (P @ M[i, :3] @ P) + M[i, 3] @ P for n, i in index.items()}
    d = lambda a, c: unit(pos[c] - pos[a])
    in_frame = lambda n, v: delta[n].T @ v
    bdir = lambda a, c: unit(bind[index[c]] - bind[index[a]])
    out = {}
    for s in 'lr':
        sg = 1 if s == 'l' else -1
        out['joelho_' + s] = ang(d('thigh_' + s, 'calf_' + s), d('calf_' + s, 'foot_' + s))
        out['cotovelo_' + s] = ang(d('upperarm_' + s, 'lowerarm_' + s), d('lowerarm_' + s, 'hand_' + s))
        th, th0 = in_frame('pelvis', d('thigh_' + s, 'calf_' + s)), bdir('thigh_' + s, 'calf_' + s)
        out['anca_flexao_' + s] = math.degrees(math.atan2(th[2], -th[1]) - math.atan2(th0[2], -th0[1]))
        out['anca_abducao_' + s] = math.degrees(math.asin(np.clip(sg * th[0], -1, 1)) - math.asin(np.clip(sg * th0[0], -1, 1)))
        f, f0 = in_frame('calf_' + s, d('foot_' + s, 'ball_' + s)), bdir('foot_' + s, 'ball_' + s)
        out['tornozelo_flexao_' + s] = math.degrees(math.atan2(-f[1], f[2]) - math.atan2(-f0[1], f0[2]))
        out['tornozelo_lado_' + s] = math.degrees(math.asin(np.clip(f[0], -1, 1)) - math.asin(np.clip(f0[0], -1, 1)))
        ua = in_frame('spine_05', d('upperarm_' + s, 'lowerarm_' + s))
        out['ombro_extensao_' + s] = max(0., math.degrees(math.atan2(-ua[2], -ua[1])) if ua[1] <= 0 else
                                         math.degrees(math.atan2(-ua[2], math.hypot(ua[0], ua[1]))))
        out['ombro_rotacao_' + s] = twist(delta['clavicle_' + s].T @ delta['upperarm_' + s], bdir('upperarm_' + s, 'lowerarm_' + s)) * sg
        # Punho: a mão no referencial do antebraço, contra a pose de referência.
        rel = delta['lowerarm_' + s].T @ delta['hand_' + s]
        axis = bdir('lowerarm_' + s, 'hand_' + s)
        out['punho_pronacao_' + s] = twist(rel, axis) * sg
        h0 = bdir('hand_' + s, 'middle_01_' + s) if 'middle_01_' + s in index else axis
        h = rel @ h0
        # Flexão no plano da palma (normal = eixo de flexão da referência), desvio fora dele.
        palm = unit(np.cross(axis, bind[index['thumb_01_' + s]] - bind[index['hand_' + s]])) if 'thumb_01_' + s in index else np.array([0, 1., 0])
        side = unit(np.cross(palm, axis))
        flex = math.degrees(math.atan2(h @ side, h @ axis) - math.atan2(h0 @ side, h0 @ axis))
        dev = math.degrees(math.asin(np.clip(h @ palm, -1, 1)) - math.asin(np.clip(h0 @ palm, -1, 1)))
        out['punho_flexao_' + s], out['punho_desvio_' + s] = flex, dev
    nk = euler_yxz(delta['spine_05'].T @ delta['head'])
    sp = euler_yxz(delta['pelvis'].T @ delta['spine_05'])
    out.update(pescoco_pitch=nk[0], pescoco_yaw=nk[1], pescoco_roll=nk[2], coluna_pitch=sp[0], coluna_yaw=sp[1], coluna_roll=sp[2])
    return out


LIMIT = {'joelho': 'knee', 'cotovelo': 'elbow', 'anca_flexao': 'hipFlex', 'anca_abducao': 'hipAbd',
         'tornozelo_flexao': 'ankleFlex', 'tornozelo_lado': 'ankleSide', 'ombro_extensao': 'shoulderExt',
         'ombro_rotacao': 'shoulderRot', 'punho_flexao': 'wristFlex', 'punho_desvio': 'wristDev',
         'punho_pronacao': 'wristTwist', 'pescoco_pitch': 'neckPitch', 'pescoco_yaw': 'neckYaw',
         'pescoco_roll': 'neckRoll', 'coluna_pitch': 'spinePitch', 'coluna_yaw': 'spineYaw', 'coluna_roll': 'spineRoll'}

series = sys.argv[sys.argv.index('--serie') + 1].split(',') if '--serie' in sys.argv else []
step = float(sys.argv[sys.argv.index('--passo') + 1]) if '--passo' in sys.argv else .25
span, bad, count, last = {}, {}, 0, -1.
for case, design, age, M in frames():
    if only and not case.startswith(only): continue
    count += 1
    values = joints(M)
    # --serie a,b [--passo s]: those angles every quarter of a second (or every s), to see when a limit is reached.
    if series and (age - last >= step - 1e-4 or age < last):
        last = age
        print(f'{case} {age:6.3f} ' + ' '.join(f'{k}={values[k]:.1f}' for k in series))
    for k, v in values.items():
        lo, hi = span.get(k, (v, v)); span[k] = (min(lo, v), max(hi, v))
        rom = ROM[LIMIT[k.rsplit('_', 1)[0] if k[-2] == '_' else k]]
        if v < rom[0] - SLACK or v > rom[1] + SLACK:
            key = (case, design, k)
            if key not in bad or abs(v) > abs(bad[key][0]): bad[key] = (v, age)

print(f'{count} fotogramas')
for k in sorted(span):
    lo, hi = span[k]
    print(f'  {k:22s} {lo:7.1f} .. {hi:7.1f}')
if bad:
    for (case, design, k), (v, age) in sorted(bad.items()):
        print(f'FORA {case} d{design} {k} = {v:.1f} aos {age:.3f} s')
    print('SHADYPORT_TEST FAIL amplitudes')
    sys.exit(1)
print('SHADYPORT_TEST PASS amplitudes' if count else 'SHADYPORT_TEST FAIL amplitudes (sem fotogramas)')
sys.exit(0 if count else 1)
