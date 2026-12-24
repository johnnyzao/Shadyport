"""Beard sheet, 1024x512: two fields of separate short hairs. R tone, G shade between hairs, B sideways slope, A cover, as the hair material reads them.
Left field short (hairs start over the upper half), right field long. python hush_beard_sheet.py <out>.png"""
import sys, numpy as np, cv2
rng = np.random.default_rng(77); K = 3; W, H = 1024 * K, 512 * K
P = [(0, 640, 0), (640, 1024, 1)]       # one wide field of each kind: a card takes any window of it
R = np.full((H, W), .74, 'f4'); G = np.full((H, W), .56, 'f4'); B = np.full((H, W), .5, 'f4'); A = np.zeros((H, W), 'f4')
for x0, x1, long in P:
    n = 300 if long else 210
    order = np.linspace(0, 1, n)                      # low hairs first, darker
    for k in range(n):
        w = rng.uniform(2.7, 4.3) * K * (.9 if long else 1)
        L = .74 * H * (rng.uniform(.55, .80) if long else rng.uniform(.36, .52))
        y0 = (.26 + .74 * rng.uniform(.01, .30 if long else .50)) * H; L = min(L, H * .99 - y0)      # the top quarter stays empty: the hair material darkens it as roots
        m = 14 * K; x = (x0 * K + m) + rng.random() * ((x1 - x0) * K - 2 * m); lean = rng.normal(0, 9) * K; bend = rng.normal(0, 6) * K
        q = np.linspace(0, 1, 26); px = np.clip(x + lean * q + bend * np.sin(q * 3.1), (x0 + 5) * K, (x1 - 5) * K); py = y0 + L * q
        ww = w * np.minimum(1, .55 + q * 4) * (1 - .8 * q ** 2.4)
        lft, rgt = np.stack([px - ww / 2, py], 1), np.stack([px + ww / 2, py], 1); poly = np.round(np.vstack([lft, rgt[::-1]])).astype(int)
        tone = .56 + .44 * rng.random(); lit = .60 + .07 * order[k]      # low on purpose: this channel also drives the shine, and a beard must not turn grey
        sh = np.zeros((H, W), 'u1'); yy0, yy1 = max(0, int(py[0]) - 4), int(py[-1]) + 4
        cv2.fillPoly(sh, [poly], 1); s = sh[yy0:yy1] > 0; xs = np.arange(W)[None] ; yy = np.arange(yy0, yy1)
        cx = np.interp(yy, py, px)[:, None]; hw = np.interp(yy, py, ww / 2)[:, None] + .5
        under = np.abs(xs - cx - 2 * K) < hw * 1.25                       # soft shade a hair throws on the ones below
        G[yy0:yy1][under & ~s] *= .97
        e = np.clip((xs - cx) / hw, -1, 1)
        R[yy0:yy1][s] = tone; G[yy0:yy1][s] = lit; A[yy0:yy1][s] = 1
        B[yy0:yy1][s] = (.5 + .30 * e)[s]
im = [cv2.resize(c, (1024, 512), interpolation=cv2.INTER_AREA) for c in (R, G, B, A)]
cv2.imwrite(sys.argv[1], (np.stack([im[2], im[1], im[0], im[3]], -1) * 255).round().astype('u1'))
for i, (x0, x1, _) in enumerate(P): print('patch', i, 'cover', round(float(im[3][:, x0:x1].mean()), 2))
