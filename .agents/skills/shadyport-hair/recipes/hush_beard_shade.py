"""The shade under each beard, painted hair by hair along the approved strands. python hush_beard_shade.py <out folder> <Name>...  ->  T_Hush_Beard_<Name>.png, 1024 x 2048. DOUBLE=2 for the stubble, whose hairs need twice the size."""
import sys, cv2, numpy as np
from scipy.spatial import cKDTree
from pathlib import Path
from hush_beard_shape import dens, unit, strands, HERE
import os
K = int(os.environ.get('DOUBLE', 1)); W, H, S = 1024 * K, 2048 * K, 4
z = np.load(HERE / 'hush_face.npz')
P, U = z['P'], z['U'] * [2 * W, H]
U[..., 1] = H - U[..., 1]
k = (P[..., 2].max(1) < 176) & (P[..., 1].min(1) < 2)
P, U = P[k], U[k]
pos = np.zeros((H, W, 3), 'f4'); hit = np.zeros((H, W), bool)
for q, w in zip(P, U):
    lo, hi = (np.floor(w.min(0)).astype(int) - 2).clip(0), np.minimum(np.ceil(w.max(0)).astype(int) + 3, [W, H])
    if np.ptp(w, axis=0).max() > 500 * K or (hi <= lo).any(): continue
    gx, gy = np.meshgrid(np.arange(lo[0], hi[0]) + .5, np.arange(lo[1], hi[1]) + .5)
    D, E = w[1] - w[0], w[2] - w[0]; det = D[0] * E[1] - D[1] * E[0]
    if abs(det) < 1e-9: continue
    a = ((gx - w[0, 0]) * E[1] - (gy - w[0, 1]) * E[0]) / det; b = (D[0] * (gy - w[0, 1]) - D[1] * (gx - w[0, 0])) / det
    s = (a > -.03) & (b > -.03) & (a + b < 1.03); yy, xx = np.nonzero(s)
    pos[yy + lo[1], xx + lo[0]] = q[0] + a[s][:, None] * (q[1] - q[0]) + b[s][:, None] * (q[2] - q[0]); hit[yy + lo[1], xx + lo[0]] = True
A, B, Cc = P[:, 0], P[:, 1], P[:, 2]
n = np.cross(B - A, Cc - A); area = np.linalg.norm(n, axis=1) / 2; nn = unit(n)
OUT = Path(sys.argv[1]); OUT.mkdir(parents=True, exist_ok=True)
for name in sys.argv[2:]:
    rng = np.random.default_rng(5)
    stub = name == 'Stubble'
    base = np.zeros((H, W), 'f4'); ok = hit & (pos[..., 1] < 1) & (pos[..., 2] < 174) & (pos[..., 2] > 154)
    base[ok] = dens(name, pos[ok].astype(float))
    N = int(area.sum() * (95 if stub else 260))
    i = rng.choice(len(area), N, p=area / area.sum()); a, b = rng.random((2, N)); f = a + b > 1; a[f], b[f] = 1 - a[f], 1 - b[f]
    p = A[i] + (B - A)[i] * a[:, None] + (Cc - A)[i] * b[:, None]
    d = dens(name, p); m = rng.random(N) < d * (.9 if stub else 1)
    i, a, b, p, d = i[m], a[m], b[m], p[m], d[m]
    X = strands(name); j = cKDTree(X[:, 0]).query(p)[1]
    t = X[j, -1] - X[j, 0]; t = unit(t - nn[i] * (t * nn[i]).sum(1, keepdims=True)); t = unit(t + unit(np.cross(nn[i], t)) * rng.normal(0, .22, (len(p), 1)))
    L = rng.uniform(.11, .20, len(p)) if stub else rng.uniform(.18, .38, len(p)) * (.5 + .5 * d)
    e1, e2 = (B - A)[i], (Cc - A)[i]; g11, g12, g22 = (e1 * e1).sum(1), (e1 * e2).sum(1), (e2 * e2).sum(1); r1, r2 = (e1 * t).sum(1), (e2 * t).sum(1); q = g11 * g22 - g12 ** 2 + 1e-12
    da, db = (r1 * g22 - r2 * g12) / q, (r2 * g11 - r1 * g12) / q
    r0 = U[i, 0] + (U[i, 1] - U[i, 0]) * a[:, None] + (U[i, 2] - U[i, 0]) * b[:, None]
    du = ((U[i, 1] - U[i, 0]) * da[:, None] + (U[i, 2] - U[i, 0]) * db[:, None]) * L[:, None]
    big = np.linalg.norm(du, axis=1); du *= np.minimum(1, 45 * K / np.maximum(big, 1e-6))[:, None]
    q2 = np.cross(nn[i], t); r1, r2 = (e1 * q2).sum(1), (e2 * q2).sum(1); da, db = (r1 * g22 - r2 * g12) / q, (r2 * g11 - r1 * g12) / q
    wide = .013 if stub else .016                             # the same thickness everywhere, whatever the layout gives that part of the face
    sv = ((U[i, 1] - U[i, 0]) * da[:, None] + (U[i, 2] - U[i, 0]) * db[:, None]) * wide / 2
    px = np.linalg.norm(sv, axis=1) * 4; tone = rng.uniform(.55, 1, len(p)) * np.minimum(1, px); sv *= np.maximum(1, 1 / np.maximum(px, 1e-6))[:, None]
    hair = np.zeros((H * 2, W * 2), 'f4')
    for x in rng.permutation(len(p)):
        end = r0[x] + du[x]; poly = np.round(np.stack([r0[x] + sv[x], r0[x] - sv[x], end - sv[x] * .5, end + sv[x] * .5]) * 32).astype('i4')
        cv2.fillConvexPoly(hair, poly, float(tone[x]), cv2.LINE_AA, 4)
    hair = cv2.resize(hair, (W, H), interpolation=cv2.INTER_AREA)
    v = np.clip(base ** 1.2 * .50 + hair * .85 * (base > .02), 0, .92) if stub else np.clip(base ** 1.2 * .84 + hair * .14 * (base > .02), 0, .90)
    v[~hit] = 0; grow, known = v.copy(), hit.astype('u1')
    for _ in range(12 * K):
        m2, g2 = cv2.dilate(known, np.ones((3, 3), 'u1')), cv2.dilate(grow, np.ones((3, 3), 'u1')); new = (m2 > 0) & (known == 0); grow[new] = g2[new]; known = m2
    cv2.imwrite(str(OUT / f'T_Hush_Beard_{name}.png'), (grow * 255).astype('u1')); print('PAINT', name, len(p), 'hairs', flush=True)
