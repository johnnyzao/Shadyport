"""The shade under his hair, painted hair by hair in the skin's own layout. python hush_shade.py <Cut> <out folder> [size]  ->  Scalp-<Cut>.png
Reads hush_body.npz, the skin of the game with its layout, so the seam on top is covered."""
import sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'scripts'))
import cv2
import numpy as np
from locks import Head, unit, ease
CUT, OUT, SIZE = sys.argv[1], Path(sys.argv[2]), int(sys.argv[3]) if len(sys.argv) > 3 else 2048
OUT.mkdir(parents=True, exist_ok=True)
Z = 4096
rng = np.random.default_rng(12)
head = Head(HERE / 'hush_head.npz')
z = np.load(HERE / 'hush_body.npz')
P, U = z['P'], z['U'] * Z
E = head.E
LINE = ([0, 18, 34, 44, 50, 56, 61, 65, 71, 75, 80, 96, 110, 116, 124, 150, 180],
        [177.6, 177.6, 177.6, 177.3, 176.2, 174.4, 172.0, 169.2, 168.8, 170.4, 172.2, 172.5, 171.2, 168.0, 164.6, 163.4, 163.0])
FADE = ([0, 40, 52, 62, 74, 84, 100, 114, 132, 155, 180], [165, 166.5, 167.3, 166.9, 167.6, 170.3, 170.6, 169.2, 166.6, 164.0, 163.0])
UP, SPAN, LOW = {'Buzz': (0, 4.5, .30), 'Crop': (0, 6.3, .16), 'Parted': (0, 6.0, .20), 'Knot': (1.2, 7.0, .10), 'Undercut': (1.6, 7.5, .10), 'Mohawk': (0, 9., .10)}.get(CUT, (0, 1., .9))
EDGE = {'Crop': 175.9, 'Parted': 175.7, 'Knot': 177.0, 'Undercut': 177.0}.get(CUT)
wave = lambda p, s: (np.sin(p[..., 0] * s + 1.3 * p[..., 2] * s) + np.sin(p[..., 1] * s * 1.31 - p[..., 2] * s * .7 + 2) + np.sin((p[..., 0] - p[..., 1]) * s * .83 + 4)) / 3


def dens(p):
    """0 bare skin, 1 full hair."""
    phi = np.degrees(np.arctan2(abs(p[:, 0]), -(p[:, 1] + 2.5)))
    h = p[:, 2] - np.interp(phi, *LINE) + .10 * wave(p, 5.7)
    d = ease((h + (.45 if CUT in ('Buzz', 'Mohawk', 'Crop') else .15)) / 1.1)
    f = p[:, 2] - UP - np.interp(phi, *FADE) + .15 * wave(p, 1.4)
    side = LOW + (1 - LOW) * ease(f / SPAN) ** 1.15
    if CUT == 'Mohawk':
        w = np.interp(-p[:, 1] + np.maximum(0, 176 - p[:, 2]) * -1.2, [-14, -6, 0, 8, 12], [.35, 1.0, 1.8, 2.0, 1.6])
        side = np.maximum(side * .42, ease(1 - (abs(p[:, 0]) - w) / .8) * (p[:, 2] > 165))
    elif EDGE:      # dark under the edge of the long hair, so the edge melts into the clipped part
        side = np.maximum(side, .96 * ease((p[:, 2] - EDGE + 2.6 + .35 * wave(p, 2.3)) / 2.8))
    q = p - E
    ear = np.linalg.norm(q, axis=1) - head.skin(q)
    return d * side * (1 - ease((ear - .30) / .35))


# base: every texel knows its place on the head
stretch = np.ptp(U[..., 0], axis=1) > 120
order = np.r_[np.flatnonzero(stretch), np.flatnonzero(~stretch)]
pos = np.zeros((SIZE, SIZE, 3), np.float32)
hit = np.zeros((SIZE, SIZE), bool)
for i in order:
    w = U[i] / Z * SIZE
    lo, hi = (np.floor(w.min(0)).astype(int) - 2).clip(0, SIZE - 1), (np.ceil(w.max(0)).astype(int) + 3).clip(0, SIZE)
    gx, gy = np.meshgrid(np.arange(lo[0], hi[0]) + .5, np.arange(lo[1], hi[1]) + .5)
    D, F = w[1] - w[0], w[2] - w[0]
    det = D[0] * F[1] - D[1] * F[0]
    if abs(det) < 1e-9:
        continue
    a = ((gx - w[0, 0]) * F[1] - (gy - w[0, 1]) * F[0]) / det
    b = (D[0] * (gy - w[0, 1]) - D[1] * (gx - w[0, 0])) / det
    s = (a > -.02) & (b > -.02) & (a + b < 1.02)
    yy, xx = np.nonzero(s)
    pos[yy + lo[1], xx + lo[0]] = P[i, 0] + a[s][:, None] * (P[i, 1] - P[i, 0]) + b[s][:, None] * (P[i, 2] - P[i, 0])
    hit[yy + lo[1], xx + lo[0]] = True
base = np.zeros((SIZE, SIZE), np.float32)
base[hit] = dens(pos[hit])

# hairs
A, B, C = P[:, 0], P[:, 1], P[:, 2]
n = np.cross(B - A, C - A)
area = np.linalg.norm(n, axis=1) / 2
N = int(area.sum() * 300)
i = rng.choice(len(area), N, p=area / area.sum())
a, b = rng.random((2, N))
f = a + b > 1
a[f], b[f] = 1 - a[f], 1 - b[f]
p = A[i] + (B - A)[i] * a[:, None] + (C - A)[i] * b[:, None]
d = dens(p)
k = rng.random(N) < ease(d / .45) * .97 + .0
i, a, b, p, d = i[k], a[k], b[k], p[k], d[k]
nn = unit(n[i])
W = np.array([.4, 5.4 if CUT == 'Knot' else 3.0, 182.])
t = (W - p) if CUT == 'Knot' else (p - W)
t = unit(t - nn * (t * nn).sum(1, keepdims=True))
t = unit(t + unit(np.cross(nn, t)) * rng.normal(0, .24, (len(p), 1)))
L = rng.uniform(.20, .42, len(p)) * (.45 + .55 * ease(d / .7))
e1, e2 = (B - A)[i], (C - A)[i]     # 3D direction to a, b of its triangle, then to the layout
g11, g12, g22 = (e1 * e1).sum(1), (e1 * e2).sum(1), (e2 * e2).sum(1)
r1, r2 = (e1 * t).sum(1), (e2 * t).sum(1)
q = g11 * g22 - g12 ** 2 + 1e-12
da, db = (r1 * g22 - r2 * g12) / q, (r2 * g11 - r1 * g12) / q
u1, u2 = U[i, 1] - U[i, 0], U[i, 2] - U[i, 0]
r0 = U[i, 0] + u1 * a[:, None] + u2 * b[:, None]
du = (u1 * da[:, None] + u2 * db[:, None]) * L[:, None]
big = np.linalg.norm(du, axis=1) > 90
du[big] *= (90 / np.linalg.norm(du[big], axis=1))[:, None]
hair = np.zeros((Z, Z), np.float32)
tone = rng.uniform(.15, 1., len(p))
X = [(r0 + du * s) for s in (0, .55, 1.)]
S = 16
for j in rng.permutation(len(p)):
    for m, w in ((0, 2), (1, 1)):
        c, e = X[m][j] * S, X[m + 1][j] * S
        cv2.line(hair, (int(c[0]), int(c[1])), (int(e[0]), int(e[1])), float(tone[j]), w, cv2.LINE_AA, 4)
hair = cv2.resize(hair, (SIZE, SIZE), interpolation=cv2.INTER_AREA)
# q 0 is skin, 1 the full colour of the hair. The gaps between hairs stay lighter than the hairs
full = .5 + np.zeros_like(base)      # under long hair the shade is as dark as the roots
if CUT in ('Classic', 'Middle'):
    full[hit] = .46 + .28 * ease((pos[hit][:, 2] - 170.6 + .5 * wave(pos[hit], 2.3)) / 4.2)
elif EDGE:
    full[hit] = .5 + .26 * ease((pos[hit][:, 2] - EDGE + 1.6 + .3 * wave(pos[hit], 2.3)) / 1.8)
elif CUT == 'Mohawk':
    full[hit] = .5 + .25 * ease((base[hit] - .88) / .12)
q = base * full + hair * (.14 + (.92 - full) * np.sqrt(base)) * (base > .004)
v = 1 - .03 ** np.clip(q, 0, 1.04)
v[~hit] = 0
grow = v.copy()
known = hit.astype(np.uint8)
for _ in range(16):     # colour runs over the seams, or they show as light lines
    m = cv2.dilate(known, np.ones((3, 3), np.uint8))
    g = cv2.dilate(grow, np.ones((3, 3), np.uint8))
    new = (m > 0) & (known == 0)
    grow[new] = g[new]
    known = m
img = (grow[::-1] * 255 + .5).clip(0, 255).astype(np.uint8)
cv2.imwrite(str(OUT / f'Scalp-{CUT}.png'), np.dstack([img] * 3))
print('PAINT', CUT, 'hairs', len(p), 'mean', v[hit].mean().round(3))
