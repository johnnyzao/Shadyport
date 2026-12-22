"""python make_textures.py [Name ...]   Six seamless town surfaces, 1024 x 1024, seeded: T_Town_<Name>_{BaseColor,Normal,ORM}.png

Every layer is periodic by construction (noise filtered in frequency, wrapped remaps, cells on a torus), so nothing is blended at the seam.
Wavelengths longer than about a third of the tile are removed from the colour: they are what betrays a repeat on a long wall.
BaseColor sRGB. Tinted surfaces (Plaster, RoofTile, Brick, Concrete) are neutral with linear mean .5 per channel: colour * detail * 2.
Normal is DirectX (green points down the image), so the importer must NOT flip green; --opengl writes the other convention.
ORM is linear: occlusion, roughness, metal (always 0). Heights are in centimetres; +V runs down the wall and down the roof slope.
"""
import sys
from pathlib import Path
import cv2
import numpy as np
from scipy.spatial import cKDTree

OUT, N = Path(__file__).resolve().parent, 1024
SIZE = dict(Plaster=3., RoofTile=2., Asphalt=4., Paving=2., Brick=2., Concrete=3.)      # metres covered by one tile
TINTED = ('Plaster', 'RoofTile', 'Brick', 'Concrete')
FY, FX = np.meshgrid(np.fft.fftfreq(N), np.fft.rfftfreq(N), indexing='ij')
Y, X = np.mgrid[:N, :N].astype('f4')
ss = lambda a, b, x: (lambda t: t*t*(3 - 2*t))(np.clip((x - a)/(b - a), 0, 1))
mix = lambda a, b, k: a*(1 - k) + b*k
srgb = lambda c: np.where(c <= .0031308, c*12.92, 1.055*np.clip(c, 0, 1)**(1/2.4) - .055)
linear = lambda *c: ((np.array(c, 'f4')/255 + .055)/1.055)**2.4


class Tile:
    def __init__(self, metres, seed): self.rng, self.ppc = np.random.default_rng(seed), N/metres/100

    def an(self, sx, sy=None, angle=0., cut=None):
        """Periodic noise, mean 0, deviation 1. Sizes in cm; cut removes wavelengths above that many cm."""
        sx, sy = sx*self.ppc, (sx if sy is None else sy)*self.ppc
        a, b = FX*np.cos(angle) + FY*np.sin(angle), -FX*np.sin(angle) + FY*np.cos(angle)
        k = np.exp(-2*np.pi**2*((a*sx)**2 + (b*sy)**2))
        if cut: k *= 1 - np.exp(-((FX**2 + FY**2)*(cut*self.ppc)**2)**2)
        k[0, 0] = 0
        v = np.fft.irfft2(np.fft.rfft2(self.rng.standard_normal((N, N)))*k, s=(N, N))
        return (v/v.std()).astype('f4')

    def fbm(self, size, octaves=5, cut=None, gain=.65):
        v = sum(self.an(size/2**i, cut=cut)*gain**i for i in range(octaves))
        return v/v.std()

    def warp(self, a, dx, dy):
        return cv2.remap(a.astype('f4'), (X + dx*self.ppc) % N, (Y + dy*self.ppc) % N, cv2.INTER_LINEAR, borderMode=cv2.BORDER_WRAP)

    def blur(self, a, cm):
        s = cm*self.ppc
        return np.fft.irfft2(np.fft.rfft2(a)*np.exp(-2*np.pi**2*(FX**2 + FY**2)*s*s), s=(N, N)).astype('f4')

    def cells(self, pts, dx=0, dy=0, k=6):
        """Voronoi on a torus. Points in pixels. Returns the cell index and the distance to its border in cm."""
        pts = np.asarray(pts, 'f8') % N
        q = np.stack([(X + dx*self.ppc) % N, (Y + dy*self.ppc) % N], -1).reshape(-1, 2).astype('f8') % N
        _, i = cKDTree(pts, boxsize=N).query(q, k=k, workers=-1)
        wrap = lambda d: (d + N/2) % N - N/2
        a = wrap(pts[i[:, 0]] - q); best = np.full(len(q), 1e9)
        for j in range(1, k):
            b = wrap(pts[i[:, j]] - q); d = b - a
            best = np.minimum(best, ((b**2).sum(1) - (a**2).sum(1))/(2*np.sqrt((d**2).sum(1)) + 1e-9))
        return i[:, 0].reshape(N, N), (best/self.ppc).reshape(N, N).astype('f4')

    def cracks(self, count, width, keep, wander=5.):
        """Hairlines along the borders of large warped cells, broken where the noise says so, so no single one stands out."""
        dx, dy = self.an(9)*wander + self.an(2.2)*wander*.22, self.an(9)*wander + self.an(2.2)*wander*.22
        _, d = self.cells(self.rng.uniform(0, N, (count, 2)), dx, dy)
        w = width*(.7 + .35*self.an(5).clip(-1, 1.5))
        return ss(1., .15, d/np.maximum(w, .1))*ss(0, .5, self.fbm(14, 3) + keep)

    def even(self, v, cm, k=.75):
        """Evens the local mean over cm: no spot of the tile may be the one the eye finds again on the next repeat."""
        b = self.blur(v, cm); return v*(b.mean()/b)**k

    def shuffle(self, rows, cols):
        """One value per tile or brick, deviation 1, opposed to its neighbours so that dark ones never gather."""
        v = self.rng.standard_normal((rows, cols)); near = sum(np.roll(v, (a, b), (0, 1)) for a in (-1, 0, 1) for b in (-1, 0, 1)) - v
        v = v - near/8*1.6; return (v/v.std()).clip(-1.9, 1.9)

    def streaks(self, width, cut=60):
        """Marks of falling water: thin lanes that wander a little, each fading in and out on its own, denser in some places."""
        out = 0
        for w, a in ((width, 1.), (width*.45, .8), (width*2.2, .55)):
            lane = self.warp(self.an(w, 34), .9*self.an(6, 14), 0)
            out = np.maximum(out, a*ss(.9, 2.3, lane)*ss(-.5, 1.1, self.an(w*1.3, 11)))
        return self.blur(out, .15)*ss(-1.2, .7, self.fbm(13, 3, cut=cut))


def plaster(T):
    # trowel: short curved strokes laid in crossing directions, each area worked in one of them
    s = [self_ for self_ in (T.an(1.5, 13, a) for a in (.5, 1.45, 2.5))]
    p = [T.an(13) for _ in s]; top = np.max(p, 0)
    k = [ss(-.5, 0, q - top) for q in p]; stroke = sum(a*b for a, b in zip(s, k))/sum(k)
    stroke = T.warp(stroke, 3*T.an(15), 3*T.an(15)); wave = np.tanh(T.an(10, cut=60))*1.2
    sand, grit = T.an(.32), ss(1.7, 2.6, T.an(.45))
    crack = T.cracks(12, .30, -1.15)                                             # rare
    patch, mott = np.tanh(.8*T.an(38) + .25*T.an(18)), T.fbm(5, 3)               # areas of 1.5 m and more, no edge to them
    run = T.streaks(1.6)
    v = 1 + .047*patch + .007*mott + .010*stroke + .026*sand
    v = v*(1 - .10*run)*(1 - .32*crack)*(1 - .07*grit)
    h = .11*wave + .036*stroke + .012*sand + .035*grit - .15*crack
    return v, h, .88 + .012*patch + .010*mott - .015*stroke, 1 - .40*crack - .03*ss(0, 2, -stroke)


def rooftile(T):
    rows, cols = 6, 9; H, W = N/rows, N/cols
    rnd = lambda: T.rng.uniform(-1, 1, (rows, cols))
    row = np.floor(Y/H).astype(int); drift = (T.rng.uniform(-.35, .35, rows)*T.ppc)[row]      # rows are never quite in line
    lip = T.rng.uniform(-.55, .55, (rows, cols))*T.ppc
    c0 = np.floor((X + drift)/W).astype(int) % cols
    u0 = (X + drift)/W; u0 = u0 - np.floor(u0); arch = np.where(u0 < .58, np.sin(np.pi*np.clip(u0/.58, 0, 1))**.8, -.30*np.sin(np.pi*np.clip((u0 - .58)/.42, 0, 1)))
    y = Y + lip[row, c0] + (T.an(2.5)*.10 + 3.4*arch)*T.ppc                        # the barrel's end reads as an arch from the street
    row = np.floor(y/H).astype(int) % rows; t = y/H - np.floor(y/H)                 # t: 0 under the tile above, 1 at the lip
    xx = X + drift; col = np.floor(xx/W).astype(int) % cols; u = xx/W - np.floor(xx/W)
    val, warm, tilt, lift = (rnd()[row, col] for _ in range(4)); val = T.shuffle(rows, cols)[row, col]*.6
    roll = np.sin(np.pi*np.clip(u/.58, 0, 1))**.8; pan = np.sin(np.pi*np.clip((u - .58)/.42, 0, 1))      # barrel, then a shallow channel
    edge = ss(0, .018, u)*ss(1, .982, u)
    prof = 4.2*roll - 1.5*pan
    drop = (1 - t)*H/T.ppc                                                       # cm above the lip
    round_ = -.9*(1 - ss(0, 1.3, drop))**2
    h = prof + 2.1*t + round_ + .35*tilt*(u - .5) + .3*lift - .5*(1 - edge)
    pan_ = ss(.46, .72, u)*ss(1.02, .90, u)
    under = np.exp(-t*H/T.ppc/1.9)                                               # just below the tile above
    gap = np.exp(-np.minimum(u, 1 - u)*W/T.ppc/.45)
    fire, spot, clay = T.fbm(5, 4), T.fbm(2.2, 4), T.an(.35)
    lichen = ss(1.05, 1.5, T.fbm(3.4, 5) + .35*ss(.3, 1, t) + .25*val); soot = ss(-.5, 1.7, T.fbm(9, 5, cut=42) + .95*pan_ - .45*roll)
    v = (1 + .17*val + .06*fire + .05*spot + .035*clay)*(1 - .27*soot)*(1 - .50*under)*(1 - .38*gap)
    v = v*(1 + .13*(1 - ss(0, 2.2, drop))) ; v = mix(v, 1.22, .42*lichen); v *= 1 - .35*ss(2.0, 2.6, spot + .3*soot)
    v = T.even(v, 26, .6)
    c = v[..., None]*(1 + (.045*warm + .02*fire)[..., None]*np.array([1, -.1, -1.1], 'f4'))
    h = h + .035*spot + .015*clay + .06*lichen
    ao = (1 - .72*under)*(1 - .55*gap)*(1 - .38*pan_*(1 - under))
    return c, h, .84 + .04*spot + .05*lichen - .04*val, ao


def asphalt(T):
    pts = T.rng.uniform(0, N, (52000, 2)); i, d = T.cells(pts, k=4)
    tone, up = T.rng.standard_normal(len(pts))[i], T.rng.random(len(pts))[i]; stone = ss(.02, .28, d)*ss(.30, .55, up)
    broad, mott = np.tanh(T.fbm(15, 5, cut=62)*.7)*1.3, T.fbm(6, 4)
    # repairs: hand-laid irregular lozenges, finer and darker, a tar line round each; nine, faint, so none is the landmark
    P = [(T.rng.uniform(0, N), T.rng.uniform(0, N)) for _ in range(26)]
    ci, cd = T.cells(P, 5*T.an(20) + .5*T.an(3), 5*T.an(20) + .5*T.an(3))
    pick = T.rng.permutation(26)[:9]; inside = np.isin(ci, pick); age = np.where(inside, T.rng.uniform(.5, 1, 26)[ci], 0)
    signed = np.where(inside, cd, -cd); near = np.isin(ci, pick) | (T.blur(inside.astype('f4'), 3) > .02)
    patch = ss(0, 1.2, signed - 2)*age; seam = np.exp(-((signed - 2)/1.0)**2)*near*ss(-.9, .3, T.fbm(18, 3))
    crack = np.maximum(T.cracks(26, 1.9, .15, 8), .6*seam)
    fine = T.cracks(70, .55, -.75, 4)
    lane, oil = ss(.4, 2.4, T.fbm(13, 5, cut=60)), ss(1.5, 2.8, T.fbm(6, 4, cut=50))
    v = 1 + .15*broad + .06*mott + (.34*tone + .30)*stone*(1 - .6*patch) - .16*ss(.12, 0, d) + .05*T.an(.4)
    v = v*(1 - .19*patch)*(1 - .15*oil) + .11*lane
    v = T.even(v, 30, .8); v = mix(v, .38, .85*crack); v *= 1 - .45*fine
    hue = np.stack([1 + .05*lane + .03*tone*stone, np.ones_like(v), 1 - .06*lane - .03*tone*stone], 2)
    h = .22*stone*(1 - .5*patch) + .10*T.an(12, cut=110) + .10*patch + .12*crack - .20*fine
    return linear(86, 93, 104)*v[..., None]*hue, h, .90 - .10*crack - .07*oil + .02*mott, 1 - .20*ss(.14, 0, d) - .35*fine


def paving(T):
    n = 17; j = T.rng.normal(0, .075, (2, n, n, 2)).clip(-.15, .15); g = np.stack(np.meshgrid(np.arange(n), np.arange(n), indexing='xy'), -1)
    pts = np.concatenate([(g + j[0]).reshape(-1, 2), (g + .5 + j[1]).reshape(-1, 2)])*N/n                # setts laid on the diagonal
    i, d = T.cells(pts, .35*T.an(2.4) + .10*T.an(.6), .35*T.an(2.4) + .10*T.an(.6))
    m = len(pts); val, warm, lift, tx, ty = T.rng.standard_normal((5, m)).clip(-2.2, 2.2); grey = T.rng.random(m) < .11
    ctr = pts[i]; dx, dy = ((X - ctr[..., 0] + N/2) % N - N/2)/T.ppc, ((Y - ctr[..., 1] + N/2) % N - N/2)/T.ppc
    joint = .40 + .13*T.an(3).clip(-1.5, 2); stone = ss(joint - .12, joint + .22, d); dome = ss(0, 2.2, d - joint)
    vein, chip = T.fbm(1.6, 4), T.an(.35)
    soil, soot = ss(-.2, 2.2, T.fbm(17, 5, cut=62)), ss(1.2, 2.6, T.fbm(6, 4, cut=50))
    v = (1 + .125*val[i] + .045*vein + .03*chip)*(1 - .27*grey[i])*(1 - .22*soil)*(1 - .20*soot)*(1 - .16*(1 - dome))
    c = linear(212, 205, 191)*v[..., None]*(1 + (.028*warm[i] - .035*grey[i])[..., None]*np.array([.8, 0, -1.5], 'f4'))
    c *= (T.even(v, 24, .7)/v)[..., None]
    dirt = linear(92, 84, 70)*(1 + .22*T.fbm(2, 4) + .2*chip)[..., None]*mix(1., .75, soil)[..., None]
    moss = ss(.9, 1.6, T.fbm(9, 4, cut=60))[..., None]; dirt = mix(dirt, linear(84, 90, 56)*(1 + .2*chip)[..., None], .7*moss)
    c = mix(dirt, c, stone[..., None])
    h = stone*(.55 + .45*dome + .13*lift[i] + .035*(tx[i]*dx + ty[i]*dy)) + .03*vein*stone + .05*chip*(1 - stone)
    return c, h, mix(.95, .80 - .05*dome + .02*vein, stone), 1 - .55*(1 - ss(joint - .3, joint + .9, d))


def brick(T):
    rows, cols = 28, 8; H, W = N/rows, N/cols
    y = Y + .10*T.ppc*T.an(12) + .05*T.ppc*T.an(1.6); x = X + .10*T.ppc*T.an(12) + .05*T.ppc*T.an(1.6)
    row = np.floor(y/H).astype(int) % rows; x = x + (row % 2)*W/2 + (T.rng.uniform(-.5, .5, rows)*T.ppc)[row]
    col = np.floor(x/W).astype(int) % cols; fy, fx = y/H - np.floor(y/H), x/W - np.floor(x/W)
    val, warm, tilt, lift = (T.rng.standard_normal((4, rows, cols)).clip(-2, 2))[:, row, col]; val = T.shuffle(rows, cols)[row, col]
    dy, dx = np.minimum(fy, 1 - fy)*H/T.ppc, np.minimum(fx, 1 - fx)*W/T.ppc
    r = .55; q = np.minimum(np.minimum(dx, dy), np.where((dx < r + .5) & (dy < r + .5), r + .5 - np.hypot(r + .5 - dx, r + .5 - dy), 9))      # rounded arrises
    d = q - .58 - .10*T.fbm(1.4, 3).clip(-2, 1.2); body = ss(-.10, .16, d); arris = ss(0, .8, d)
    drag, pit, sand = T.an(2.4, .16), ss(1.6, 2.4, T.an(.32)), T.an(.3); fire = T.fbm(4, 4)
    burnt = val < -1.35
    soil, salt = ss(0, 2.2, T.fbm(9, 5, cut=36)), ss(1.15, 1.75, T.fbm(7, 5, cut=40)); run = T.streaks(1.3)
    b = (1 + .15*val + .06*fire + .03*drag + .04*sand)*(1 - .17*burnt)*(1 - .4*pit)*(1 - .10*(1 - arris))
    mortar = 1.75 + .10*T.fbm(3, 4) + .07*sand
    c = mix(mortar, b, body)*(1 - .23*soil)*(1 - .16*run); c = mix(c, 1.45, .34*salt)
    c = T.even(c, 20, .8)
    c = c[..., None]*(1 + (.04*warm*body)[..., None]*np.array([1, -.1, -1.1], 'f4'))
    h = body*(.62 + .18*arris + .05*lift + .05*tilt*(fx - .5)) + .02*drag*body + .035*sand - .10*pit*body
    return c, h, mix(.93, .85 + .03*fire - .05*burnt, body), mix(.62, 1., ss(-.35, .35, d))


def concrete(T):
    cloud, mott, sand = np.tanh(.8*T.an(36) + .3*T.an(17)), T.fbm(6, 4), T.an(.32)
    pool = ss(-.2, 1.9, T.an(30) + .15*T.fbm(6, 3))                              # damp areas, wide and soft
    run = T.streaks(1.7)
    pore = ss(2.35, 2.75, T.an(.42)); spall = ss(2.3, 2.6, T.fbm(3, 4))
    agg = ss(1.2, 2.2, T.an(.5)); crack = T.cracks(11, .36, -.75, 6)
    v = 1 + .064*cloud + .024*mott + .035*sand + .07*agg
    v = v*(1 - .11*pool)*(1 - .19*run)*(1 - .50*pore)*(1 - .32*crack); v = mix(v, .86 + .10*agg, .5*spall)
    h = .10*T.an(10, cut=90) + .02*mott + .014*sand - .16*pore - .22*spall - .16*crack
    return v, h, .89 + .015*mott - .03*pool, 1 - .5*pore - .45*crack - .25*spall


GAIN = dict(Plaster=1.1, RoofTile=1., Asphalt=1., Paving=1.25, Brick=1.25, Concrete=1.2)      # relief that still reads at 10 m


def build(name, opengl=False):
    T = Tile(SIZE[name], 4100 + list(SIZE).index(name)); c, h, r, ao = globals()[name.lower()](T)
    c = np.asarray(c, 'f8'); c = np.repeat(c[..., None], 3, 2) if c.ndim == 2 else c
    c = np.clip(c, .02, None)
    if name in TINTED:
        c /= c.mean((0, 1))/.5
        for _ in range(4): c = np.clip(c, .03, .98); c *= .5/c.mean((0, 1))
    g = GAIN[name]*T.ppc                                                          # cm of height over cm of surface
    gx, gy = (np.roll(h, -1, 1) - np.roll(h, 1, 1))*g/2, (np.roll(h, -1, 0) - np.roll(h, 1, 0))*g/2
    n = np.stack([-gx, gy if opengl else -gy, np.ones_like(gx)], 2); n /= np.linalg.norm(n, axis=2, keepdims=True)
    orm = np.stack([np.clip(ao, .15, 1), np.clip(r, .6, .98), np.zeros((N, N))], 2)
    dither = np.random.default_rng(7).random((N, N, 1)) - .5
    for tag, a in (('BaseColor', srgb(np.clip(c, 0, 1))), ('Normal', n*.5 + .5), ('ORM', orm)):
        q = a*255 + (dither if tag == 'BaseColor' else 0)
        cv2.imwrite(str(OUT/f'T_Town_{name}_{tag}.png'), np.clip(np.round(q), 0, 255).astype('u1')[..., ::-1])


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    for name in args or SIZE: build(name, '--opengl' in sys.argv); print(name)
