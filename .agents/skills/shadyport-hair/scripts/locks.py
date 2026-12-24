"""Hair from separate locks, for any head. Import it from a cut script:

    from locks import Head, Cut, WIDE, MID, THIN
    head = Head('head.npz'); cut = Cut(head, seed=5)
    cut.throw(...)   # a lock that grows from its root and falls by its own weight
    cut.draw(...)    # a lock through points you choose, kept at a chosen height over the skin
    cut.save('out/Name')   # four levels: Name0.npz to Name3.npz

Centimetres, Z up, face towards -Y. Azimuth 0 is the front, 90 her or his left (+X), 180 the back.
The saved V is in metres, ready for Blender."""
import numpy as np
from scipy.interpolate import CubicSpline, PchipInterpolator
from scipy.spatial import cKDTree

# Columns of the shared lock sheet T_Hair_Locks, in pixels of 2048
COLUMNS = [(0, 220), (220, 440), (440, 660), (660, 880), (880, 1100), (1100, 1320), (1320, 1480), (1480, 1640), (1640, 1760), (1760, 1880), (1880, 1964), (1964, 2048)]
WIDE, MID, THIN = [0, 1, 2, 3, 4, 5], [6, 7, 8, 9], [10, 11]


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)


def ease(t):
    t = np.clip(t, 0, 1)
    return t * t * (3 - 2 * t)


class Head:
    """The skin as a distance from a centre inside the skull. The ears are left out, so hair does not climb over them."""

    def __init__(self, npz, centre=None, low=None, ear=(7.0, 1.5)):
        z = np.load(npz)
        P, T = z['P'], z['T']
        self.P, self.T, self.crown = P, T, P[:, 2].max()
        if centre is None:
            ring = P[(abs(P[:, 2] - (self.crown - 5)) < 1) & (abs(P[:, 0]) < 11)]
            centre = (0, (ring[:, 1].min() + ring[:, 1].max()) / 2, self.crown - 8.67)
        self.E = np.array(centre, float)
        low = self.E[2] - 15.5 if low is None else low
        a, b, c = (P[T[:, i]] for i in range(3))
        dense = np.vstack([a + (b - a) * (i + .33) / 5 + (c - a) * (j + .33) / 5 for i in range(5) for j in range(5 - i)])
        d = dense - self.E
        r = np.linalg.norm(d, axis=1)
        k = (dense[:, 2] > low) & (r < 15)
        is_ear = (abs(dense[k][:, 0]) > ear[0]) & (dense[k][:, 2] < self.E[2] + ear[1])
        self.tree, self.radius = cKDTree(unit(d[k])[~is_ear]), r[k][~is_ear]

    def skin(self, q):
        """Distance from the centre to the skin, in the direction of q (relative to the centre)."""
        i = self.tree.query(np.atleast_2d(unit(q)), k=24)[1]
        return np.median(self.radius[i], 1)

    def top(self, x, y):
        """Point of the scalp under a plan position."""
        q = np.array([[x, y, self.E[2] + 11.5]]) - self.E
        for _ in range(12):
            p = unit(q)[0] * self.skin(q)[0]
            q = np.array([[x - self.E[0], y - self.E[1], max(p[2], .1)]])
        return unit(q)[0] * self.skin(q)[0] + self.E

    def side(self, azimuth, z):
        """Point of the skin at an angle and a height."""
        a = np.radians(azimuth)
        d = np.array([np.sin(a), -np.cos(a), 0])
        up = np.array([0, 0, z - self.E[2]])
        lo, hi = 0., 14.
        for _ in range(20):
            m = (lo + hi) / 2
            q = d * m + up
            lo, hi = (m, hi) if np.linalg.norm(q) < self.skin(q)[0] else (lo, m)
        return d * lo + up + self.E


class Cut:
    def __init__(self, head, seed=5, smooth=8, pinch=.10):
        self.head, self.rng, self.locks, self.smooth, self.pinch = head, np.random.default_rng(seed), [], smooth, pinch

    def jitter(self, s):
        return self.rng.normal(0, s)

    def _grow(self, p0, v0, L, off, grav, side, flick, up, ri, n=40):
        h, E, rng = self.head, self.head.E, self.rng
        roof, low, ear = E[2] + 9.1, E[2] - 2., E[2] + 1.5
        ds = L / (n - 1)
        az = np.arctan2(p0[0] + v0[0] * 3, -(p0[1] + v0[1] * 3))
        ph = 2.2 * np.sin(az * 2 + .6) + rng.normal(0, .12)
        am = (.17 if abs(az) < 2.2 else .10) * (1 + rng.normal(0, .12))
        lat = np.array([np.cos(az), np.sin(az), 0])
        turn = np.array([rng.normal(0, .10), rng.normal(.45, .10), 0])
        p, n0 = p0.copy(), unit(p0 - E)
        v = unit(v0 - n0 * (v0 @ n0) + n0 * up)
        P = [p - n0 * .15]
        for i in range(1, n):
            s = i / (n - 1)
            rad = unit(p - E)
            hor = unit(rad * [1, 1, 0] + 1e-6)
            f = ease((s - .66) / .34)
            clear = np.linalg.norm(p - E) - h.skin(p - E)[0] - off * (.80 + .20 * ease((roof - p[2]) / 7.))
            hold = -rad * np.clip(clear, 0, 3) * .30 * (1 - ease((s - .62) / .2)) * ease(s / .15) * ease((p[2] - low) / 4.5)
            v = unit(v + ds * (np.array([0, 0, -1.]) * grav * (1 - .55 * f) * ease(s / .12) + np.asarray(side) * (1 - ease((s - .5) / .4))
                               + (hor * .8 + turn * .5 + np.array([0, 0, -.10])) * flick * f + hold
                               + lat * am * np.sin(s * 5.4 + ph) * ease((s - .15) / .3)
                               - hor * self.pinch * ease((s - .35) / .2) * (1 - f) * (p[2] < ear)))
            p = p + v * ds
            cap = .80 + .20 * ease((roof - p[2]) / 7.)
            need = h.skin(p - E)[0] + off * cap * (.80 * ease((s * L + .1) / ri) + .20 * ease(s * L / 5.)) + .10
            q = p - E
            rr = np.linalg.norm(q)
            if rr < need:
                nn = q / rr
                p = E + nn * need
                v = unit(v - nn * min(0, v @ nn))
            P.append(p.copy())
        return np.array(P)

    def throw(self, root, direction, length, off, width, kind=WIDE, grav=.15, side=(0, 0, 0), flick=0., roll=0., seg=9, rw=.62, m=0, up=.30, ri=1.7, **extra):
        """off: height this layer keeps over the skin. flick: outward turn of the tip. rw: width at the root. m: points across."""
        P = self._grow(np.asarray(root, float), np.asarray(direction, float), length, off, grav, side, flick, up, ri)
        self.locks.append(dict(P=P, w=width, c=int(self.rng.choice(kind)), roll=roll + self.rng.normal(0, .06), seg=seg, flip=self.rng.random() < .5, rw=rw, m=m, **extra))
        return self.locks[-1]

    def draw(self, points, off, width, kind=WIDE, seg=11, rw=.45, m=3, tw=1., roll=.02, free=None, n=40, **extra):
        """points: where the lock passes. off: heights over the skin, first one at the root. free: from this share on the drawn place wins."""
        E, skin = self.head.E, self.head.skin
        c = np.array(points, float)
        t = np.r_[0, np.cumsum(np.linalg.norm(np.diff(c, axis=0), axis=1))]
        u = np.linspace(0, 1, n)
        P = CubicSpline(t / t[-1], c)(u)
        q = P - E
        r = np.linalg.norm(q, axis=1)
        o = PchipInterpolator(np.linspace(0, 1, len(off)), off)(u)
        R = skin(q) + o
        if free is not None:
            R = R + (np.maximum(r, R) - R) * ease((u - free) / .2)
        P = E + q / r[:, None] * R[:, None]
        for _ in range(8):
            P[1:-1] = P[1:-1] * .5 + (P[:-2] + P[2:]) * .25
        q = P - E
        r = np.linalg.norm(q, axis=1)
        P = E + q / r[:, None] * np.maximum(r, skin(q) + np.minimum(o, .16 + 2.2 * u) * .85)[:, None]
        self.locks.append(dict(P=P, w=width, c=int(self.rng.choice(kind)), roll=self.jitter(roll), seg=seg, flip=self.rng.random() < .5, rw=rw, m=m, tw=tw, **extra))
        return self.locks[-1]

    def level(self, lv, keep=(1., 1., .52, .27)):
        """Locks of a lighter level. Level 1 is the one a player sees most, so it keeps every lock and only loses divisions."""
        if not lv:
            return self.locks
        out, E = [], self.head.E
        for i, l in enumerate(self.locks):
            centred = 'centre' in l
            k = keep[lv] * (1.2 if centred and lv > 1 else 1)
            if int((i + 1) * k) == int(i * k) and not (lv == 1 and l.get('always')):
                continue
            l = dict(l)
            l['m'] = 3 if lv == 1 and l['w'] >= 2.3 else 2
            l['seg'] = [0, min(l['seg'], max(7, round(l['seg'] * .75))), 8 if centred else 5, 6 if centred else 4][lv]
            l['w'] *= [0, 1.05, 1.5, 2.1][lv]
            if not centred:
                l['ar'] = min(l.get('ar', .16), .16 if lv == 1 else .05)
                q = l['P'] - E   # flat locks cut the corner of the skull, so they stand a little higher
                l['P'] = E + q * (1 + [0, .08, .22, .35][lv] * ease(np.linspace(0, 1, len(q)) / .12) / np.linalg.norm(q, axis=1))[:, None]
            out.append(l)
        return out

    def mesh(self, locks=None):
        V, N, U, F, b = [], [], [], [], 0
        for l in self.locks if locks is None else locks:
            P = l['P'].copy()
            for _ in range(self.smooth):
                P[1:-1] = P[1:-1] * .5 + (P[:-2] + P[2:]) * .25
            n = l['seg'] + 1
            e = np.linspace(0, 1, n) ** 1.2
            Q = np.stack([np.interp(e, np.linspace(0, 1, len(P)), P[:, i]) for i in range(3)], 1)
            tg = unit(np.gradient(Q, axis=0))
            rad = unit(Q - l.get('centre', self.head.E + [0, 0, -1.]))
            rad = unit(rad * [1, 1, .8] + [0, 0, .05])
            sd = unit(np.cross(tg, rad))
            for i in range(1, n):   # a strip must never turn over half way
                if sd[i] @ sd[i - 1] < 0:
                    sd[i] *= -1
            sd = unit(np.vstack([sd[:1], sd[:-1] * .35 + sd[1:] * .65]))
            nr = np.cross(sd, tg)
            nr *= np.sign((nr * rad).sum(1, keepdims=True) + 1e-9)
            a = l['roll'] * (1 + e)[:, None]
            sd, nr = sd * np.cos(a) + nr * np.sin(a), nr * np.cos(a) - sd * np.sin(a)
            x0, x1 = COLUMNS[l['c']]
            x0, x1 = (x0 + 5) / 2048, (x1 - 5) / 2048
            rw = l['rw']
            wd = (1 - (1 - l.get('tw', 1)) * ease((e - .55) / .45)) * l['w'] / 2 * (rw + (1 - rw) * ease(e / (.22 if rw > .5 else .30)))
            m = l['m'] or (3 if l['w'] < 1.6 else 4)
            for q in np.linspace(-1, 1, m):   # arched across, edges tucked in
                V.append(Q + sd * (q * wd)[:, None] - nr * (l.get('ar', .16) * l['w'] * q * q))
                N.append(unit(nr * .75 + rad * .45 + sd * q * .42))
                across = (1 - q) / 2 if l['flip'] else (q + 1) / 2
                U.append(np.stack([np.full(n, x0 + (x1 - x0) * across), 1 - l.get('v0', 0.) - (e + l.get('quick', 0.) * (1 - e) * (1 - np.exp(-e / l.get('soon', .03)))) * (l.get('vf', 1.) - l.get('v0', 0.))], 1))
            for i in range(n - 1):
                for j in range(m - 1):
                    a0, a1 = b + j * n + i, b + (j + 1) * n + i
                    F += [(a0, a1, a1 + 1), (a0, a1 + 1, a0 + 1)]
            b += n * m
        V, N, U, F = map(np.vstack, (V, N, U, F))
        back = (np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]) * N[F].mean(1)).sum(1) < 0
        F[back] = F[back][:, ::-1]
        return V, N, U, F

    def check(self):
        """What a picture hides: roots off the scalp and surface sunk under the skin."""
        E, skin = self.head.E, self.head.skin
        gap = np.array([np.linalg.norm(l['P'][0] - E) - skin(l['P'][0] - E)[0] for l in self.locks if 'centre' not in l])
        V = self.mesh([l for l in self.locks if 'centre' not in l])[0]
        k = V[:, 2] > E[2]
        sunk = np.linalg.norm(V[k] - E, axis=1) - skin(V[k] - E) < -.05
        print(f'CHECK {len(self.locks)} locks, roots over .5 cm off the scalp: {np.where(gap > .5)[0].tolist()}, surface under the skin: {sunk.mean():.1%}')

    def save(self, prefix, levels=4):
        for lv in range(levels):
            V, N, U, F = self.mesh(self.level(lv))
            np.savez(f'{prefix}{lv}.npz', V=V / 100, N=N, U=U, F=F)
            print('LEVEL', lv, 'triangles', len(F), 'box', V.min(0).round(1), V.max(0).round(1))
        self.check()
