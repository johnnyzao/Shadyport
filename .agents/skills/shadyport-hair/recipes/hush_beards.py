"""Hush's eight beards as cards of separate short hairs. python hush_beards.py <out folder> <Name>...  ->  HushBeard<Name>0..3.npz
Names: Stubble Short Full Circle Anchor VanDyke Horseshoe Moustache.
Outline, direction, length and height come from the approved strands, so only the technique changes."""
import sys, numpy as np
from pathlib import Path
from scipy.spatial import cKDTree
from hush_beard_shape import F, G, tri, dens, parts, pick, unit, strands
PATCH = [(0, 640), (640, 1024)]
ease = lambda t: (lambda t: t * t * (3 - 2 * t))(np.clip(t, 0, 1))
# gap: spacing of the roots across and along. w: card width. long: card length against the strand (hairs fill about half a short patch)
C = dict(Short=dict(most=470, gap=(.74, .42), w=1.4, long=2.1, seg=2, least=.95),
         Full=dict(most=415, gap=(.62, .46), w=1.35, long=1.12, seg=3, least=1.0),
         Circle=dict(most=248, gap=(.36, .30), w=.80, long=1.7, seg=2),
         Anchor=dict(most=240, gap=(.36, .27), w=.75, long=1.7, seg=2),
         VanDyke=dict(most=248, gap=(.32, .25), w=.75, long=1.35, seg=2),
         Horseshoe=dict(most=240, gap=(.28, .22), w=.70, long=1.35, seg=2),
         Moustache=dict(most=200, gap=(.24, .17), w=.62, long=1.15, seg=2))
CM = 139        # points of the sheet per centimetre


def card(n, c, p, t, g, s, path, lip, rng):
    """One card from its root: middle line, half widths to each side."""
    ln = np.linalg.norm(np.diff(path, axis=0), axis=1).sum(); w = ((.5 if n == 'Short' else .6) if lip else c['w']) * rng.uniform(.88, 1.12); a, b = -w / 2, w / 2
    for _ in range(7):                                    # the sides keep to the outline
        lo, hi = dens(n, np.stack([p + s * a, p + s * b]))
        if lo < .35: a *= .72
        if hi < .35: b *= .72
        if lo >= .35 and hi >= .35: break
    if n in ('Short', 'Full') and not lip and dens(n, (p + t * .7)[None])[0] < .5 and ln < .75: a *= .55; b *= .55
    w = max(b - a, .16); off = s * (a + b) / 2
    if n == 'Full' and not lip and (ln > .75 or p[2] < 162.5):
        Q = np.stack([np.interp(np.linspace(0, 1, 12), np.linspace(0, 1, len(path)), path[:, x]) for x in range(3)], 1); Q = p + (Q - p) * c['long'] * rng.uniform(.88, 1.06) + off; back = np.vstack([Q[0] - t * .17 * ln, Q]); d0 = np.r_[0, np.cumsum(np.linalg.norm(np.diff(back, axis=0), axis=1))]; Q = np.stack([np.interp(np.linspace(0, d0[-1], 12), d0, back[:, x]) for x in range(3)], 1); hair = 1 if ln > .75 else 0
    else:
        far = ln * 1.15 if lip else max(ln * (1.9 if n == 'Full' else c['long']), c.get('least', 0) * rng.uniform(.8, 1.2))
        ends = dens(n, p + t * np.linspace(ln, far, 6)[:, None]) if far > ln * 1.05 else []      # longer than a strand only while the beard goes on under it
        for x, e in zip(np.linspace(ln, far, 6), ends):
            if e < .35: far = max(ln, x - .1); break
        far = max(far, .30); top = tri(F, path)[-1] * rng.uniform(.85, 1.1); edge = dens(n, (p - t * .25)[None])[0] < .4; far *= 1.18 if edge else 1; Q = [p + off - t * far * (.12 if edge else 0)]; st = far / 11; dr = t
        for u in range(11):
            gg = unit(tri(G, Q[-1][None]))[0]; dr = unit(dr - gg * (dr @ gg)); Q.append(Q[-1] + dr * st)
        Q = np.array(Q); gg = unit(tri(G, Q)); Q += gg * ((.02 + top * ease(np.linspace(0, 1, 12) * 1.3)) - tri(F, Q))[:, None]; hair = 0
    gg = unit(tri(G, Q)); Q += gg * np.clip(.03 - tri(F, Q), 0, .5)[:, None]
    return dict(P=Q, s=s, w=w, c=hair, flip=rng.random() < .5, at=rng.random(), seg=3 if hair else 2, tone=rng.uniform(.32, .355))


def seen(L, B, y):
    """Which points of B each card hides from an eye in direction y."""
    a, b = unit(np.cross(y, [0, 0, 1.])), np.array([0, 0, 1.]); R = np.zeros((len(L), len(B)), 'f4')
    pb = np.stack([B @ a, B @ b], 1); db = B @ y
    for j, l in enumerate(L):
        Q = l['P'][3:11]; q = np.stack([Q @ a, Q @ b], 1); s2 = np.array([l['s'] @ a, l['s'] @ b]) * l['w'] * .46; D = pb[:, None] - q[None]
        i = (D ** 2).sum(2).argmin(1); e = D[np.arange(len(B)), i]; u = np.clip((e @ s2) / (s2 @ s2 + 1e-6), -1, 1); z = Q[i] @ y - db
        R[j] = (np.linalg.norm(e - u[:, None] * s2, axis=1) < .13) & (z > -.12) & (z < 3)
    return R


def build(n):
    """Cards go one by one where hair is still missing, so no rows and no bald spots, up to the agreed number."""
    c, rng = C[n], np.random.default_rng(31)
    X = strands(n); T = cKDTree(X[:, 0])
    p, nn = pick(60000); d = dens(n, p); ok = tri(F, p + nn * .3) > .15
    k = np.flatnonzero((d > .45) & ok); mo = parts(p[k])['mo'] > .3; k = np.r_[k[mo][:600], k[~mo][:2400]] if n in ('Short', 'Full') else k[:2600]; m = np.flatnonzero((d > .40) & ok)[-3200:]
    want, need = p[m], np.clip(d[m], 0, 1) * c.get('layers', 1.7); p, d = p[k], d[k]
    if n in ('Short', 'Full'): need[parts(want)['mo'] > .3] *= 1.6
    if n == 'Full': need[(want[:, 2] < 162.5) & (want[:, 1] < -7)] *= 2.2      # the chin, where the hair lifts off and the skin would show
    if n in ('Full', 'VanDyke'):                             # the part that hangs below the chin counts too, on its outer side
        h = X[np.linalg.norm(X[:, -1] - X[:, 0], axis=1) > .6][:, 3:8].reshape(-1, 3); f = tri(F, h); h = h[f > .2]; h = h[rng.choice(len(h), min(len(h), 1500), replace=False)]
        want, need = np.vstack([want, h]), np.r_[need, np.full(len(h), 1.8 if n == 'Full' else 1.3)]
    i = T.query(p, k=16)[1]; path = np.median(X[i] - X[i][:, :, :1] + p[:, None, None], 1)
    t, g = unit(path[:, -1] - path[:, 0]), unit(tri(G, p)); s = unit(np.cross(t, g)); lip = parts(p)['mo'] > .3 if n in ('Short', 'Full') else np.zeros(len(p), bool)
    L = [card(n, c, p[j], t[j], g[j], s[j], path[j], lip[j], rng) for j in range(len(p))]
    cloud = cKDTree(X.reshape(-1, 3)); fits = []              # a card may not leave the volume of the approved strands
    for l in L:
        e = np.vstack([l['P'][3:] + l['s'] * l['w'] * q for q in (-.45, 0, .45)]); fits.append(cloud.query(e)[0].max() < (.34 if n == 'Full' else .30))
    print(n, 'fit', sum(fits), 'of', len(L), end=' ')
    M = np.zeros((len(L), len(want)), 'f4')
    for j, l in enumerate(L):                                # how much hair the card lays over every point of the beard
        q = want - l['P'][0]; e = l['P'][-1] - l['P'][0]; ln = np.linalg.norm(e); v = (q @ e) / ln ** 2; x = np.abs(q @ l['s']); near = np.abs(q @ g[j]) < .9
        M[j] = np.interp(v, [0, .08, .4, .62, 1.0], [0, .35, 1, 1, 0], left=0, right=0) * (x < l['w'] * .48) * near
    M[~np.array(fits)] = 0
    print('no card reaches', (M.max(0) < .3).sum(), 'of', len(want), end=' ')
    first = np.zeros(len(want), bool) if n not in ('Short', 'Full') else parts(want)['mo'] > .2
    if n == 'Full':                                          # hair that hangs is judged by eye: no gap may show from five sides
        a = p[(p[:, 2] < 163.5) & (p[:, 1] < -5)]; a = a[rng.choice(len(a), min(len(a), 700), replace=False)]; B = np.vstack([a, h[rng.choice(len(h), 700, replace=False)]]); K, W = [], []
        for ang in (-90, -45, 0, 45, 90):
            y = np.array([np.sin(np.radians(ang)), -np.cos(np.radians(ang)), 0]); b = B[(unit(tri(G, B)) @ y) > .15]; K.append(seen(L, b, y)); W.append(np.full(len(b), 1.6))
        K = np.hstack(K); K[~np.array(fits)] = 0; M = np.hstack([M, K]); need = np.r_[need, np.concatenate(W)]; first = np.r_[first, np.zeros(K.shape[1], bool)]
    M0 = M.copy(); out, left = [], need.copy()
    tris = 0
    if n == 'Short':                                         # same moustache as the Circle, which is clean
        lipc = [l for l in build('Circle') if parts(l['P'][4:7]).get('mo').mean() > .3]; k0 = len(L); L += lipc; out += range(k0, len(L)); tris += sum(2 * l['seg'] for l in lipc)
        lipw = parts(want)['mo'] > .3; left[lipw] = 0; first[:] = False; M = np.vstack([M, np.zeros((len(lipc), M.shape[1]), 'f4')])
    while first.any():                                       # the moustache is small, so it takes its cards before the budget goes to the cheeks
        gain = np.minimum(M[:, first], left[None, first]).sum(1); j = int(gain.argmax())
        if gain[j] < 2.5 or len(out) > 120: break
        out.append(j); tris += 2 * L[j]['seg']; left = np.maximum(left - M[j], 0); M[j] = 0
    while tris < c['most'] * (6 if n == 'Full' else 4) - 5:
        gain = np.minimum(M, left[None]).sum(1); j = int(gain.argmax())
        if gain[j] < c.get('stop', 1.2): break
        out.append(j); tris += 2 * L[j]['seg']; left = np.maximum(left - M[j], 0); M[j] = 0
    print(n, 'still bare %.3f' % (left > need * .7).mean(), end=' ')
    for j in out: L[j]['M'] = M0[j] if j < len(M0) else None
    o = np.argsort([-L[j]['P'][0][2] for j in out]); return [L[out[j]] for j in o]


def mesh(L):
    V, N, U, A, Fc, b = [], [], [], [], [], 0
    for l in L:
        n = l['seg'] + 1; e = np.linspace(0, 1, n)
        Q = np.stack([np.interp(e, np.linspace(0, 1, len(l['P'])), l['P'][:, a]) for a in range(3)], 1)
        tg, g = unit(np.gradient(Q, axis=0)), unit(tri(G, Q)); sd = unit(np.cross(tg, g)); sd *= np.sign((sd * l['s']).sum(1, keepdims=True) + 1e-9)
        lo, hi = PATCH[l['c']]; span = min(l['w'] * CM * (.8 if l['c'] else 1), hi - lo - 12); x0 = lo + 6 + (hi - lo - 12 - span) * l['at']; x1 = x0 + span
        for q in (-1, 1):                                    # the under side takes the light of the front, or it shines grey
            E = Q + sd * (q * l['w'] / 2); h, want = tri(F, E), tri(F, Q); E = E + unit(tri(G, E)) * np.clip(want - h, -.15, .4)[:, None]    # both sides lie as high as the middle
            V.append(E); nr = unit(tri(G, E) + tg * .15); nr[:, 2] = np.maximum(nr[:, 2], -.2); N.append(unit(nr)); U.append(np.stack([np.full(n, (x0 if (q < 0) != l['flip'] else x1) / 1024), 1 - (.262 + .733 * e)], 1)); A.append(np.full(n, l['tone']))
        for i in range(n - 1): Fc += [(b + i, b + n + i, b + n + i + 1), (b + i, b + n + i + 1, b + i + 1)]
        b += 2 * n
    V, N, U, Fc = map(np.vstack, (V, N, U, Fc)); A = np.concatenate(A)
    back = (np.cross(V[Fc[:, 1]] - V[Fc[:, 0]], V[Fc[:, 2]] - V[Fc[:, 0]]) * N[Fc].mean(1)).sum(1) < 0; Fc[back] = Fc[back][:, ::-1]
    return V, N, U, A, Fc


def level(L, lv):
    """Fewer, wider cards; the ones that stay are those that together cover most."""
    if not lv: return L
    k, wide = (.62, .34, .16)[lv - 1], (1.15, 1.5, 2.0)[lv - 1]
    own = [i for i, l in enumerate(L) if l['M'] is not None]; keep = [i for m, i in enumerate(i for i, l in enumerate(L) if l['M'] is None) if int((m + 1) * k) != int(m * k)]
    M = np.stack([L[i]['M'] for i in own]); left = np.full(M.shape[1], 1., 'f4')
    for _ in range(int(len(own) * k)):
        g = np.minimum(M, left).sum(1); j = int(g.argmax())
        if g[j] < .5: left[:] = 1.; j = int(np.minimum(M, left).sum(1).argmax())
        keep.append(own[j]); left = np.maximum(left - M[j], 0); M[j] = 0
    return [dict(L[i], w=L[i]['w'] * (wide if L[i]['w'] > .4 else 1.1), seg=2 if lv == 1 and L[i]['seg'] > 2 else 1) for i in sorted(keep)]


if __name__ == '__main__':
    OUT = Path(sys.argv[1]); OUT.mkdir(parents=True, exist_ok=True)
    for n in sys.argv[2:]:
        if n == 'Stubble': L = [dict(P=np.linspace([x, -6., 163.], [x, -6., 162.], 12), s=np.array([1., 0, 0]), w=.2, c=0, flip=False, at=0, seg=1, tone=.3) for x in (-1., 1.)]   # only paint; the game wants a mesh, so two slivers hide in the head
        else: L = build(n)
        out = []
        for lv in range(4):
            V, N, U, A, Fc = mesh(L if n == 'Stubble' else level(L, lv)); np.savez(OUT / f'HushBeard{n}{lv}.npz', V=V / 100, N=N, U=U, A=A, F=Fc); out.append(len(Fc))
            if not lv: h = tri(F, V); print(n, 'cards', len(L), 'height', h.min().round(2), h.max().round(2), 'box', V.min(0).round(1), V.max(0).round(1), end=' ')
        print('triangles', out, flush=True)
