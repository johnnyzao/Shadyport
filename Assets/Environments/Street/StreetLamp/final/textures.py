"""Street furniture sheet, 1024: dark painted iron, pressed steel, warm wood, box hedge. OpenGL normal.
Iron, steel and diffuser start from the shared Dock07 maps, wood uses the recipe of the approved chest of drawers.
python textures.py, from any folder. Nothing here is light: marks are paint, metal, dirt and grain."""
import json
import os
import cv2
import numpy as np
D = os.path.dirname(os.path.abspath(__file__))
LIB = os.path.join(D, '../../../../Shared/Materials/Dock07')
N, PAD, rng = 1024, 4, np.random.default_rng(81)
R = dict(plank0=(6, 6, 1012, 58), plank1=(6, 74, 1012, 58), plank2=(6, 142, 1012, 58), plank3=(6, 210, 1012, 58),
         wwood=(6, 278, 1012, 12), wiron=(6, 300, 1012, 12), wpanel=(6, 322, 1012, 12), slats=(6, 344, 270, 410),
         panel=(286, 344, 466, 270), leaves=(762, 344, 256, 270), flange=(286, 624, 130, 130), ironbar=(426, 624, 592, 60),
         rim=(426, 694, 592, 60), iron=(6, 764, 500, 254), dark=(516, 764, 160, 120), soil=(686, 764, 160, 120),
         cream=(856, 764, 162, 50), steel=(856, 824, 162, 60), glow=(516, 894, 124, 124), leaf=(650, 894, 70, 36),
         end=(650, 940, 100, 78), rubber=(760, 894, 258, 56),
         boltbar=(760, 960, 258, 36))
col, H = np.zeros((N, N, 3), 'f4'), np.zeros((N, N), 'f4')
ro, me, ao = np.full((N, N), .6, 'f4'), np.zeros((N, N), 'f4'), np.ones((N, N), 'f4')
lin = lambda v: np.where(v <= .04045, v/12.92, ((v + .055)/1.055)**2.4).astype('f4')
srgb = lambda v: np.where(v <= .0031308, 12.92*v, 1.055*np.clip(v, 1e-6, 1)**(1/2.4) - .055)
ss = lambda a, b, x: (lambda t: t*t*(3 - 2*t))(np.clip((x - a)/(b - a), 0, 1))


def an(h, w, sx, sy):
    p = int(3*max(sx, sy)) + 2
    a = cv2.GaussianBlur(rng.standard_normal((h + 2*p, w + 2*p)).astype('f4'), (0, 0), sigmaX=sx, sigmaY=sy)[p:p + h, p:p + w]
    return (a - a.mean())/(a.std() + 1e-6)


def put(n, c, h, r, m=0, a=1):
    x, y, w, hh = R[n]
    s = np.s_[y - PAD:y + hh + PAD, x - PAD:x + w + PAD]
    full = lambda v: np.broadcast_to(np.asarray(v, 'f4'), (hh, w))
    e = lambda v: np.pad(v, ((PAD, PAD), (PAD, PAD)) + ((0, 0),)*(v.ndim - 2), 'edge')
    col[s], H[s], ro[s], me[s], ao[s] = e(c), e(full(h)), e(full(r)), e(full(m)), e(full(a))


def lib(name, w, h, scale=1.):
    """A crop of a shared map: linear colour and roughness."""
    k = [cv2.imread(f'{LIB}/{name}/{name}_{t}.png')[:, :, ::-1].astype('f4')/255 for t in ('basecolor', 'orm')]
    k = [cv2.resize(v[:int(h*scale), :int(w*scale)], (w, h), interpolation=cv2.INTER_AREA) for v in k]
    return lin(k[0]), k[1][..., 1]


WOOD = np.array([.262, .118, .050], 'f4')
BARE = np.array([.36, .35, .34], 'f4')


def wood(h, w, k=1., bend=1.):
    """Grain along y, the recipe of the chest of drawers."""
    warp = (an(h, w, 26*k, 150*k)*7 + an(h, w, 9*k, 70*k)*1.6)*bend
    xx, yy = np.meshgrid(np.arange(w, dtype='f4'), np.arange(h, dtype='f4'))
    samp = lambda a: cv2.remap(a.astype('f4'), xx + warp, yy, 1, borderMode=cv2.BORDER_REFLECT)
    ring = samp(np.sin((xx/(13*k) + an(h, w, 40*k, 260*k)*1.6)*2*np.pi))
    fib = samp(an(h, w, 1., 26*k)*.7 + an(h, w, 2.4, 70*k)*.5)
    fine, pore, tone = samp(an(h, w, .6, 8*k)), ss(1.7, 2.5, samp(an(h, w, .62, 7))), an(h, w, 18*k, 60*k)
    v = 1 + ring*.08 + fib*.14 + fine*.085 + tone*.10 - pore*.22 - ss(.7, 2.3, samp(an(h, w, 3.2*k, 90*k)))*.13
    v = 1 + (v - 1)*.78
    c = WOOD*np.clip(v, .15, 3)[..., None]**np.array([.92, 1.08, 1.2], 'f4')
    return np.clip(c, .004, .9), fib*.30 + fine*.30 - pore*1.3, np.clip(.55 + fine*.02 + pore*.12, .2, .9)


def dent(c, h, r, cx, cy, rx, ry):
    yy, xx = np.mgrid[:h.shape[0], :h.shape[1]]
    d = np.hypot((xx - cx)/rx, (yy - cy)/ry) + an(*h.shape, 2.2, 2.2)*.13
    m = ss(1.1, .45, d)*.85
    c[:] = c*(1 - m[..., None]) + m[..., None]*np.array([.47, .245, .125], 'f4')
    c *= (1 - .42*np.exp(-((d - 1.05)/.16)**2))[..., None]
    h -= ss(1.1, .1, d)*9
    r += m*.2


def ends(w, reach):
    """Wear gathers at both ends of a strip, where corners rub."""
    d = np.minimum(np.arange(w), w - 1 - np.arange(w))
    return (2.1*np.exp(-(d/reach)**2))[None]


def paint(name, w, h, tint=None, scale=1.):
    c, r = lib(name, w, h, scale)
    if tint is not None:
        g = c.mean(2, keepdims=True)
        c = np.array(tint, 'f4')*(1 + .28*(g/g.mean() - 1))
        r = r.mean() + (r - r.mean())*.45
    f = an(h, w, 2.2, 2.2)
    return (c*(1 + .035*f)[..., None]).astype('f4'), f*.16, r.copy()


def chip(c, h, r, m, k):
    """Bare metal where k is 1, with a dark lip of broken paint."""
    k = np.clip(k, 0, 1)
    lip = np.clip(cv2.GaussianBlur(k.astype('f4'), (0, 0), 1.3) - k, 0, 1)
    c[:] = (c*(1 - .5*lip)[..., None])*(1 - k[..., None]) + BARE*k[..., None]
    h -= k*1.6
    r[:] = r*(1 - k) + .38*k
    return np.maximum(m, k*.95)


# Boards: grain along u, bolts 69 cm from the middle at 562 px per metre, only the bench reaches them.
tone = [1.0, .90, 1.09, .97]
for i in range(4):
    x, y, w, h = R[f'plank{i}']
    c, hh, r = [np.swapaxes(v, 0, 1).copy() for v in wood(w, h, .9, .5)]
    c *= tone[i]
    d = np.minimum(np.arange(h), h - 1 - np.arange(h))[:, None]
    c *= (1 - .16*np.exp(-(d/3.)**2))[..., None]
    if i == 0: dent(c, hh, r, 300, 5, 13, 8); dent(c, hh, r, 716, 53, 10, 7)
    m, a = np.zeros((h, w), 'f4'), np.ones((h, w), 'f4')
    yy, xx = np.mgrid[:h, :w]
    for cx in (506 - 388, 506 + 388):
        q = np.hypot(xx - cx, yy - h/2 + .5)
        k, ring = ss(8.2, 7., q), np.exp(-((q - 9.2)/1.5)**2)
        c[:] = c*(1 - .6*ring[..., None])*(1 - k[..., None]) + k[..., None]*np.array([.022, .026, .030], 'f4')
        hh[:] = hh*(1 - k) + ss(8.2, 3., q)*5
        r[:] = r*(1 - k) + .45*k
        a *= 1 - .5*ring
    put(f'plank{i}', c, hh, r, m, a)
x, y, w, h = R['end']
c, hh, r = wood(h, w, 1.6, 2.)
put('end', c*.72, hh, r + .12)
c, hh, r = [np.swapaxes(v, 0, 1).copy() for v in wood(1012, 12)]
put('wwood', c*np.clip(1.6 + .3*an(12, 1012, 16, 1.5), 1.05, 2.2)[..., None]*np.array([.95, 1.02, 1.12], 'f4'), hh*.3, r - .04)

# Bin: seven upright slats, dents near the floor, rain dirt on the last centimetres.
x, y, w, h = R['slats']
c, hh, r, a = np.zeros((h, w, 3), 'f4'), np.zeros((h, w), 'f4'), np.zeros((h, w), 'f4'), np.ones((h, w), 'f4')
sw = w/7
for i, t in enumerate((.98, 1.08, .9, 1.02, 1.1, .93, 1.03)):
    p, q = int(round(i*sw)), int(round((i + 1)*sw))
    v = wood(h, q - p + 8, .8, .32)
    c[:, p:q], hh[:, p:q], r[:, p:q] = v[0][:, 4:4 + q - p]*t, v[1][:, 4:4 + q - p], v[2][:, 4:4 + q - p]
dent(c, hh, r, 1.5*sw, 352, 8, 6); dent(c, hh, r, 4.6*sw, 380, 7, 8)
for i in range(1, 7):
    d = abs(np.arange(w) - i*sw)
    g = np.exp(-(d/2.1)**2)
    c *= (1 - .9*g)[None, :, None]; c *= (1 + .12*np.exp(-((d - 4.2)/1.4)**2))[None, :, None]
    hh += (-10*g)[None]; r += (.25*g)[None]; a *= (1 - .6*g)[None]
e = np.arange(h)[:, None]
c *= (1 - .45*np.exp(-(e/7.)**2) - .35*np.exp(-((h - e)/26.)**2)*(1 + .3*an(h, w, 9, 3)))[..., None]
put('slats', c, hh, r, 0, a)

# Painted iron and its worn strips.
IRON = (.023, .035, .046)
x, y, w, h = R['iron']
put('iron', *paint('lamp', w, h, IRON, 1.6))
x, y, w, h = R['ironbar']
c, hh, r = paint('lamp', w, h, IRON, 1.6)
d = np.minimum(np.arange(h), h - 1 - np.arange(h))[:, None]
put('ironbar', c, hh, r, chip(c, hh, r, np.zeros((h, w), 'f4'), ss(2.7, 3.1, an(h, w, 5, 2.6) + 1.9*np.exp(-(d/3.5)**2))))
x, y, w, h = R['wiron']
c, hh, r = paint('lamp', w, h, IRON, 1.6)
c *= 1.55
put('wiron', c, hh, r, chip(c, hh, r, np.zeros((h, w), 'f4'), ss(1.9, 2.5, an(h, w, 14, 2.4) + ends(w, 26))))
x, y, w, h = R['flange']
c, hh, r = paint('lamp', w, h, IRON, 1.6)
m, (yy, xx) = np.zeros((h, w), 'f4'), np.mgrid[:h, :w]
for cx in (17, 112):
    for cy in (17, 112):
        q = np.hypot(xx - cx, yy - cy)
        c *= (1 - .6*np.exp(-((q - 10)/1.8)**2))[..., None]; hh += ss(9.5, 7.5, q)*5 + ss(5, 3, q)*4
m = chip(c, hh, r, m, ss(1.15, .8, np.hypot((xx - 60)/9, (yy - 4)/5) + an(h, w, 2, 2)*.12) + ss(1.15, .8, np.hypot((xx - 126)/5, (yy - 74)/7) + an(h, w, 2, 2)*.12))
put('flange', c, hh, r, m)

# Pressed steel of the container, same paint: dirt climbs from the bottom, one dent on the front.
x, y, w, h = R['panel']
c, hh, r = paint('lamp', w, h, IRON, 1.8)
yy, xx = np.mgrid[:h, :w]
q = ((xx - 172)/30)**2 + ((yy - 168)/20)**2
hh -= 26*np.exp(-q*1.4)
g = np.clip(ss(64, 0, h - yy + an(h, w, 16, 9)*9)*.62, 0, 1)
c = c*(1 - g[..., None]) + g[..., None]*np.array([.075, .066, .048], 'f4')
r += g*.25
run = ss(1.2, 2.6, an(h, w, 1.6, 60))*ss(0, 90, yy)*.22
c *= (1 - run)[..., None]
put('panel', c.astype('f4'), hh, r)
x, y, w, h = R['rim']
c, hh, r = paint('lamp', w, h, IRON, 1.8)
put('rim', c, hh, r, chip(c, hh, r, np.zeros((h, w), 'f4'), ss(2.5, 3., an(h, w, 2.6, 3.4) + ends(w, 9)*1.1)))
x, y, w, h = R['wpanel']
c, hh, r = paint('lamp', w, h, IRON, 1.8)
c *= 1.6
put('wpanel', c, hh, r, chip(c, hh, r, np.zeros((h, w), 'f4'), ss(1.9, 2.5, an(h, w, 14, 2.4) + ends(w, 34))))

# Small parts.
w, h = R['dark'][2:]
put('dark', np.array([.010, .011, .012], 'f4')*(1 + .2*an(h, w, 7, 5))[..., None], an(h, w, 1, 1)*.1, .8)
w, h = R['rubber'][2:]
put('rubber', np.array([.013, .013, .014], 'f4')*(1 + .16*an(h, w, 5, 3))[..., None], an(h, w, 1, 1)*.2, .82)
w, h = R['boltbar'][2:]     # back of the bench post, one bolt behind each back slat
c, hh, r = paint('lamp', w, h, IRON, 1.6)
yy, xx = np.mgrid[:h, :w]
for cx in (92, 157, 222):
    q = np.hypot(xx - cx, yy - h/2 + .5)
    c *= (1 - .6*np.exp(-((q - 9.2)/1.5)**2))[..., None]; hh += ss(8.2, 3., q)*5; c *= (1 + .8*ss(8.2, 6.5, q))[..., None]
put('boltbar', c, hh, r)
w, h = R['soil'][2:]
n = an(h, w, 1.6, 1.6)
put('soil', np.array([.030, .020, .013], 'f4')*(1 + .4*n)[..., None].clip(.2, 2), n*1.8, .92, 0, np.clip(1 + .2*n, .5, 1))
w, h = R['cream'][2:]
put('cream', *paint('light', w, h, (.62, .55, .40)))
w, h = R['steel'][2:]
c, r = lib('steel', w, h)
put('steel', c, an(h, w, 1, 14)*.2, r, 1)
w, h = R['glow'][2:]
c, r = lib('light', w, h)
put('glow', c*np.array([1., 1.06, 1.35], 'f4')*.92, 0, .45)

# Box hedge: small overlapping leaves painted back to front.
x, y, w, h = R['leaves']
c, hh, a = np.ones((h, w, 3), 'f4')*np.array([.006, .012, .005], 'f4'), np.full((h, w), -9, 'f4'), np.full((h, w), .35, 'f4')
yy, xx = np.mgrid[:h, :w].astype('f4')


def blade(cx, cy, ang, l, depth, tint):
    s = int(l) + 3
    y0, y1, x0, x1 = max(int(cy) - s, 0), min(int(cy) + s, h), max(int(cx) - s, 0), min(int(cx) + s, w)
    if y1 <= y0 or x1 <= x0: return
    u, v = xx[y0:y1, x0:x1] - cx, yy[y0:y1, x0:x1] - cy
    u, v = (u*np.cos(ang) + v*np.sin(ang))/l, (-u*np.sin(ang) + v*np.cos(ang))/(l*.52)
    k = ss(1.06, .92, np.hypot(u, v*(1 + .25*u)))
    vein = np.exp(-(v/.14)**2)
    cc = tint*(1 + .22*vein - .20*abs(v))[..., None]
    c[y0:y1, x0:x1] = c[y0:y1, x0:x1]*(1 - k[..., None]) + cc*k[..., None]
    hh[y0:y1, x0:x1] = hh[y0:y1, x0:x1]*(1 - k) + k*(depth*7 - 2*vein + 1.5*(1 - v*v).clip(0))
    a[y0:y1, x0:x1] = a[y0:y1, x0:x1]*(1 - k) + k*(.45 + .55*depth)


count = 3800
for i in range(count):
    t = i/count
    tint = np.array([.092, .118, .022], 'f4')*(.14 + 1.25*t**3)*rng.uniform(.75, 1.25)*np.array([rng.uniform(.85, 1.35), 1, rng.uniform(.8, 1.1)])
    blade(rng.uniform(0, w), rng.uniform(0, h), rng.uniform(0, 6.28), rng.uniform(5.5, 8), t, tint)
put('leaves', c, hh, .8, 0, a)
x, y, w, h = R['leaf']
u = np.linspace(-1, 1, h)[:, None]
c = np.array([.112, .142, .028], 'f4')*(1 + .3*np.exp(-(u/.12)**2) - .15*abs(u) + .06*an(h, w, 6, 2))[..., None]
put('leaf', c.astype('f4'), -3*np.exp(-(u/.12)**2)*np.ones((1, w)), .72)

dy, dx = np.gradient(H)
n = np.stack([-dx*.115, dy*.115, np.ones_like(H)], 2)
n /= np.linalg.norm(n, axis=2, keepdims=True)
out = lambda f, v: cv2.imwrite(f'{D}/T_StreetFurniture_{f}.png', (np.clip(v, 0, 1)*255 + .5).astype('u1')[:, :, ::-1])
out('BaseColor', srgb(np.clip(col, 0, 1))); out('Normal', n*.5 + .5); out('ORM', np.stack([ao, np.clip(ro, .05, 1), me], 2))
json.dump(R, open(D + '/regions.json', 'w'))
