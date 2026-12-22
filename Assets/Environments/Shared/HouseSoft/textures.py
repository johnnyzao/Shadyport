"""python textures.py. HouseSoft sheet, 1024: olive weave, blue blanket, off-white linen, all procedural, plus wood and steel
copied from HouseFurniture so a bed or a sofa needs one material. OpenGL normal. The concept images only give the tone."""
import json
import os
import cv2
import numpy as np
D = os.path.dirname(os.path.abspath(__file__))
WOOD = D + '/../../Interiors/DrawerChest/final'
N, PAD, rng = 1024, 5, np.random.default_rng(12)
R = dict(cushion=(6, 6, 500, 500), blue=(518, 6, 500, 500), slats=(6, 518, 634, 204), linen=(652, 518, 366, 204), olive=(6, 734, 500, 284),
         beam=(518, 734, 500, 100), edge=(518, 846, 500, 28), bevel=(518, 886, 500, 12), plinth=(518, 910, 500, 40), metal=(518, 962, 200, 36), dark=(730, 962, 288, 36))
col, H = np.zeros((N, N, 3), 'f4'), np.zeros((N, N), 'f4')
ro, me, ao = np.ones((N, N), 'f4')*.85, np.zeros((N, N), 'f4'), np.ones((N, N), 'f4')
lin = lambda v: np.where(v <= .04045, v/12.92, ((v + .055)/1.055)**2.4)
srgb = lambda v: np.where(v <= .0031308, 12.92*v, 1.055*np.clip(v, 1e-6, 1)**(1/2.4) - .055)


def noise(h, w, sx, sy):
    p = int(3*max(sx, sy)) + 2
    a = cv2.GaussianBlur(rng.standard_normal((h + 2*p, w + 2*p)).astype('f4'), (0, 0), sigmaX=sx, sigmaY=sy)[p:p + h, p:p + w]
    return (a - a.mean())/(a.std() + 1e-6)


def tone(piece, box):
    """Median colour of a clean rectangle of the image, 0..1 of its size, linear."""
    im = cv2.imread(f'{D}/../{piece}/concept.png')[:, :, ::-1].astype('f4')/255
    h, w = im.shape[:2]
    c = im[int(box[1]*h):int(box[3]*h), int(box[0]*w):int(box[2]*w)].reshape(-1, 3)
    print(piece, (np.median(c, 0)*255).round())
    return lin(np.median(c, 0)).astype('f4')


def weave(h, w, colour, period, depth, slub, cast=0.):
    """Plain weave: warp and weft pass over each other, with uneven yarns."""
    y, x = np.mgrid[:h, :w].astype('f4')
    x, y = x + noise(h, w, 9, 60)*.45, y + noise(h, w, 60, 9)*.45
    a, b = np.sin(np.pi*x/period), np.sin(np.pi*y/period)
    over = np.sign(a*b)
    top = np.where(over > 0, 1 - np.cos(2*np.pi*x/period)*.5, 1 - np.cos(2*np.pi*y/period)*.5) - 1
    yarn = np.where(over > 0, noise(h, w, .8, 22), noise(h, w, 22, .8))
    broad = noise(h, w, 45, 45)
    v = 1 + top*depth + yarn*slub + broad*.025 + noise(h, w, .7, .7)*.035
    c = colour*np.clip(v, .3, 2)[..., None]*np.stack([1 + broad*cast, np.ones_like(v), 1 - broad*cast], 2)
    return c, top*.55 + yarn*.22


def put(name, c, h, r, a=None, m=0.):
    x, y, w, hh = R[name]
    s = np.s_[y - PAD:y + hh + PAD, x - PAD:x + w + PAD]
    e = lambda v: np.pad(v, ((PAD, PAD), (PAD, PAD)) + ((0, 0),)*(v.ndim - 2), 'edge')
    col[s], H[s], ro[s], me[s] = e(c), e(h), e(r), m
    if a is not None: ao[s] = e(a)


OLIVE = tone('sofa', (.60, .43, .78, .51))*np.array([.80, .79, .80], 'f4')
BLUE = tone('bed', (.24, .47, .33, .52))*np.array([.64, .71, .80], 'f4')
LINEN = tone('bed', (.30, .33, .36, .37))*.86


def crease(h, w, x0, y0, x1, y1, wide, high):
    """One broad soft fold, fading at both ends."""
    y, x = np.mgrid[:h, :w].astype('f4')
    dx, dy = x1 - x0, y1 - y0
    L = np.hypot(dx, dy)
    t = ((x - x0)*dx + (y - y0)*dy)/L/L
    d = ((x - x0)*dy - (y - y0)*dx)/L + np.sin(t*3.1)*wide*.6
    return high*np.exp(-(d/wide)**2)*np.exp(-((t - .5)/.36)**4)


# cushion: top of a seat. u left to right, v back (0) to front (500). One seam all around, soft folds towards the back.
x, y, w, h = R['cushion']
c, hh = weave(h, w, OLIVE, 3.4, .20, .085, .004)
folds = sum(crease(h, w, *f) for f in ((90, 60, 210, 250, 17, 11), (200, 40, 260, 230, 20, 12), (330, 50, 300, 260, 18, 11), (430, 80, 340, 240, 15, 9), (60, 190, 170, 330, 22, 7), (400, 210, 330, 350, 24, 6)))
yy, xx = np.mgrid[:h, :w].astype('f4')
edge = np.minimum(np.minimum(xx, w - 1 - xx), np.minimum(yy, h - 1 - yy))
seam = np.exp(-((edge - 25)/1.5)**2)
stitch = np.exp(-((edge - 30)/1.0)**2)*(np.sin(np.where(np.minimum(xx, w - 1 - xx) < np.minimum(yy, h - 1 - yy), yy, xx)*2*np.pi/7) > -.2)
front = np.exp(-((yy - 468)/26)**2)*np.clip(1 - abs(xx - 250)/250, 0, 1)**.5      # polished front edge of the seat
c = c*(1 - .6*seam + .45*stitch + .10*front)[..., None]
put('cushion', c, hh + folds*2.2 - seam*5 + stitch*1.2, .90 - front*.10 + noise(h, w, 30, 30)*.012, 1 - .35*seam)
x, y, w, h = R['olive']
c, hh = weave(h, w, OLIVE, 3.4, .20, .085, .004)
put('olive', c, hh, .90 + noise(h, w, 30, 30)*.012)
# blanket: chunkier twill feel, very broad folds
x, y, w, h = R['blue']
c, hh = weave(h, w, BLUE, 3.0, .12, .05, .003)
folds = sum(crease(h, w, *f) for f in ((60, 120, 420, 170, 26, 7), (120, 330, 460, 280, 30, 7), (240, 40, 210, 260, 28, 5), (330, 300, 380, 480, 26, 5)))
put('blue', c, hh + folds*2, .93 + noise(h, w, 30, 30)*.01)
x, y, w, h = R['linen']
c, hh = weave(h, w, LINEN, 2.2, .035, .018, .003)
folds = sum(crease(h, w, *f) for f in ((30, 40, 150, 90, 11, 5), (330, 50, 230, 100, 12, 5), (40, 170, 140, 130, 11, 4), (320, 165, 240, 130, 11, 4)))
put('linen', c, hh*.5 + folds, .82 + noise(h, w, 30, 30)*.01)

dy, dx = np.gradient(H)
S = .115
n = np.stack([-dx*S, dy*S, np.ones_like(H)], 2)
n /= np.linalg.norm(n, axis=2, keepdims=True)
out = {'BaseColor': srgb(np.clip(col, 0, 1)), 'Normal': n*.5 + .5, 'ORM': np.stack([ao, np.clip(ro, .05, 1), me], 2)}
out = {k: (np.clip(v, 0, 1)*255 + .5).astype('u1') for k, v in out.items()}
# wood and steel, copied as they are. (source x, y) of each region, beam is the plain board on its side.
src = json.load(open(WOOD + '/regions.json'))
take = {'slats': (src['slats'][0], src['slats'][1] + 224), 'edge': src['edge'][:2], 'bevel': (src['bevel'][0] + 60, src['bevel'][1]), 'plinth': (src['plinth'][0], src['plinth'][1] + 5),
        'metal': src['metal'][:2], 'dark': src['dark'][:2]}
for k, im in out.items():
    w0 = cv2.imread(f'{WOOD}/T_HouseFurniture_{k}.png')[:, :, ::-1]
    for name, (sx, sy) in take.items():
        x, y, w, h = R[name]
        e = 5 if name != 'slats' else 4
        im[y - e:y + h + e, x - e:x + w + e] = w0[sy - e:sy + h + e, sx - e:sx + w + e]
    x, y, w, h = R['beam']
    sx, sy = src['board'][0] + 120, src['board'][1] + 60
    b = np.rot90(w0[sy - 5:sy + w + 5, sx - 5:sx + h + 5], 1).copy()     # counter-clockwise: the grain now runs along u
    if k == 'Normal':       # turning the picture turns the slope with it
        r, g = b[..., 0].astype(int), b[..., 1].astype(int)
        b[..., 0], b[..., 1] = 255 - g, r
    im[y - 5:y + h + 5, x - 5:x + w + 5] = b
    cv2.imwrite(f'{D}/T_HouseSoft_{k}.png', im[:, :, ::-1])
json.dump({k: list(v) for k, v in R.items()}, open(D + '/regions.json', 'w'))
