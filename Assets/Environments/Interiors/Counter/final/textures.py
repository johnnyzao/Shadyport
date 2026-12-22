"""Shop furniture sheet, 1024: painted steel, bare steel, keypad, lining, and wood borrowed from HouseFurniture. OpenGL normal.
The wood pixels are copied as they are, the source sheet is only read. Run: python textures.py [HouseFurniture folder]"""
import json, os, sys
import cv2, numpy as np
D = os.path.dirname(os.path.abspath(__file__)); N, PAD = 1024, 5
def house():
    if len(sys.argv) > 1: return sys.argv[1]
    p = D
    while not os.path.isdir(p + '/Assets/Environments'): p = os.path.dirname(p)
    return p + '/Assets/Environments/Interiors/DrawerChest/final'
HOUSE = house(); HR = json.load(open(HOUSE + '/regions.json'))
R = dict(wood=(6, 6, 654, 366), steel=(672, 6, 346, 366), door=(6, 384, 190, 634), sheet=(208, 384, 178, 300), lining=(208, 696, 178, 150), deep=(208, 858, 178, 160),
    woodedge=(398, 384, 620, 28), woodbevel=(398, 424, 620, 12), band=(398, 448, 620, 40), bevel=(398, 500, 620, 12), plinth=(398, 524, 620, 50), handle=(398, 586, 410, 36),
    metal=(820, 586, 198, 36), runner=(398, 634, 620, 34), rail=(398, 680, 620, 20), keypad=(398, 712, 300, 176), screen=(398, 900, 300, 30), tray=(398, 942, 300, 76),
    drawer=(710, 712, 308, 82), lock=(710, 806, 60, 60), gauge=(782, 806, 236, 60), frame=(710, 878, 308, 24), post=(710, 914, 308, 20), sidechip=(710, 946, 148, 32), spare=(870, 946, 148, 72))
rng = np.random.default_rng(37)
col = np.zeros((N, N, 3), 'f4'); H = np.zeros((N, N), 'f4'); ro = np.full((N, N), .6, 'f4'); me = np.zeros((N, N), 'f4'); ao = np.ones((N, N), 'f4')
ss = lambda a, b, x: (lambda t: t*t*(3 - 2*t))(np.clip((x - a)/(b - a), 0, 1))
PAINT, BARE = np.array([.0262, .0264, .0262], 'f4'), np.array([.40, .375, .34], 'f4')
def an(h, w, sx, sy):
    p = int(3*max(sx, sy)) + 2
    a = cv2.GaussianBlur(rng.standard_normal((h + 2*p, w + 2*p)).astype('f4'), (0, 0), sigmaX=sx, sigmaY=sy)[p:p + h, p:p + w]
    return (a - a.mean())/(a.std() + 1e-6)
def put(n, c, h, r, m, a=None):
    x, y, w, hh = R[n]; s = np.s_[y - PAD:y + hh + PAD, x - PAD:x + w + PAD]
    e = lambda v: np.pad(v, ((PAD, PAD), (PAD, PAD)) + ((0, 0),)*(v.ndim - 2), 'edge')
    col[s], H[s], ro[s], me[s] = e(c), e(h), e(r), e(m)
    if a is not None: ao[s] = e(a)
def grid(h, w): return np.mgrid[:h, :w].astype('f4')
def paint(h, w, k=1.):
    """Satin powder coat: even colour, soft cloudy roughness, very fine peel. Scuffs stay low in contrast."""
    big, fine = an(h, w, 28, 28), an(h, w, 1.1, 1.1); scuff = ss(2.1, 3.2, an(h, w, 9, .8))
    c = PAINT*k*(1 + .045*big + .035*fine + .10*scuff)[..., None]
    return [c.astype('f4'), fine*.10, np.clip(.52 + .03*big + .015*fine + .05*scuff, .3, .8), np.zeros((h, w), 'f4')]
def bare(t, mask, depth=1.6):
    """Paint gone down to steel, with a darker lip. mask 0 to 1."""
    c, h, r, m = t; n = an(*mask.shape, 5, .8); g = mask[..., None]
    lip = np.clip(cv2.GaussianBlur(mask, (0, 0), 1.3) - mask, 0, 1)
    c[:] = (c*(1 - .5*lip[..., None]))*(1 - g) + g*BARE*(1 + .14*n)[..., None]
    h -= mask*depth; r[:] = r*(1 - mask) + mask*(.36 + .04*n); m[:] = np.maximum(m, mask)
def chip(t, cx, cy, rx, ry, rough=.30):
    h, w = t[1].shape; y, x = grid(h, w)
    bare(t, ss(1.12, .78, np.hypot((x - cx)/rx, (y - cy)/ry) + an(h, w, 2.0, 1.6)*rough))
def groove(t, d, width, depth=4., dark=.55):
    """d: distance in pixels to a line."""
    g = np.exp(-(d/width)**2); t[0] *= (1 - dark*g)[..., None]; t[1] -= depth*g
def boxd(h, w, x0, y0, x1, y1, r):
    y, x = grid(h, w); qx, qy = np.abs(x - (x0 + x1)/2) - (x1 - x0)/2 + r, np.abs(y - (y0 + y1)/2) - (y1 - y0)/2 + r
    return np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r
def rivet(t, cx, cy, r=2.4):
    y, x = grid(*t[1].shape); d = np.hypot(x - cx, y - cy)
    t[1] += 5*ss(r + .9, r - 1.4, d); t[0] *= (1 - .75*np.exp(-((d - r - .9)/.9)**2))[..., None]; t[0] *= (1 + 1.9*ss(r + .2, 0, d))[..., None]; t[2] -= .12*ss(r, 0, d)
def keylock(t, cx, cy, r):
    y, x = grid(*t[1].shape); d = np.hypot(x - cx, y - cy); a = np.arctan2(y - cy, x - cx)
    k = ss(r + .5, r - .5, d); t[0][:] = t[0]*(1 - k[..., None]) + k[..., None]*BARE*1.1*(1 + .07*np.cos(a*2))[..., None]
    t[2][:] = t[2]*(1 - k) + k*.3; t[3][:] = np.maximum(t[3], k); t[1] += k*2.5
    groove(t, np.abs(d - r), 1.1, 2, .6); groove(t, np.abs(d - r*.62), .8, 1.2, .35)
    slot = ss(.6, -.4, boxd(*t[1].shape, cx - r*.11, cy - r*.42, cx + r*.11, cy + r*.42, .3)); t[0] *= (1 - .95*slot)[..., None]; t[1] -= slot*3; t[3] *= 1 - slot
def size(n): return R[n][3], R[n][2]
def edges(t, wear=.5, width=1.5):
    """Thin bare line on the border of a region that ends on real edges."""
    h, w = t[1].shape; y, x = grid(h, w); d = np.minimum(np.minimum(x, w - 1 - x), np.minimum(y, h - 1 - y))
    bare(t, ss(width, .2, d + an(h, w, 26, 26)*.55 + .5)*wear, .5)

# Painted steel ---------------------------------------------------------------------------------------------------------
t = paint(*size('steel')); put('steel', *t)
h, w = size('band'); t = paint(h, w)        # lower border of a big face: v down, chips on the bottom edge
for cx, rx, ry in ((172, 17, 9), (404, 17, 8), (443, 7, 3)): chip(t, cx, h + 1, rx, ry)
put('band', *t)
h, w = size('bevel'); t = paint(h, w, 1.55); bare(t, np.clip(ss(.95, 2.3, an(h, w, 13, 2.5))*.8, 0, 1), .3); put('bevel', *t)
h, w = size('sheet'); t = paint(h, w, .92); 
for x, y in [(6, 8), (w - 7, 8), (6, h/2), (w - 7, h/2), (6, h - 9), (w - 7, h - 9), (w/2, 6), (w/2, h - 7)]: rivet(t, x, y, 2.4)
put('sheet', *t)
h, w = size('deep'); t = paint(h, w, .60); y, x = grid(h, w); t[0] *= (.72 + .38*ss(0, 70, y))[..., None]; t[2] += .1; put('deep', *t, np.full((h, w), .5, 'f4'))
h, w = size('spare'); t = paint(h, w, 1.1); put('spare', *t)

# Cabinet door, 60 x 204 cm: viewer's left leaf. Lock and rub sit on the handle side, right of the region ------------------
h, w = size('door'); t = paint(h, w); d = boxd(h, w, 24, 26, w - 25, h - 27, 10)
A = np.ones((h, w), 'f4'); t[1] -= 5*ss(2.5, -2.5, d); t[0] *= (1 - .32*np.exp(-((d + 1.2)/1.8)**2))[..., None]; t[0] *= (1 + .30*np.exp(-((d - 2.6)/1.3)**2))[..., None]
for i in range(4):
    for j in range(4):
        x0, y0 = 45 + j*26, 56 + i*9; s = boxd(h, w, x0, y0, x0 + 21, y0 + 4.5, 2.2); k = ss(.8, -.6, s); t[0] *= (1 - .97*k)[..., None]; t[1] -= 5*k; t[2] += .45*k; A *= 1 - .95*k
        t[0] *= (1 + .5*np.exp(-((s - 1.4)/.8)**2)*(grid(h, w)[0] > y0 + 2))[..., None]
y, x = grid(h, w); rub = np.exp(-((x - 166)/16)**2 - ((y - 318)/62)**2); t[2] -= .09*rub; t[0] *= (1 + .25*rub*(.6 + .4*ss(0, 1.5, an(h, w, .8, 12))))[..., None]
y, x = grid(h, w)      # outer lower corner only, as in the image
bare(t, ss(1.1, .85, (x + 1)/17 + (h - y)/13 + an(h, w, 2.2, 1.8)*.16)); bare(t, ss(1.1, .8, np.hypot((x - 1)/3, (y - h + 17)/9) + an(h, w, 2, 2)*.2))
put('door', *t, A)

# Black steel, runner and wood come from the house sheet ----------------------------------------------------------------
sr = lambda v: np.where(v <= .0031308, 12.92*v, 1.055*np.clip(v, 1e-6, 1)**(1/2.4) - .055)
h, w = size('plinth'); t = paint(h, w, .42); t[2] += .1
s = ss(1.75, 2.6, an(h, w, 11, .9))*ss(.25, .75, grid(h, w)[0]/h); t[0] += (s*.05)[..., None]*np.array([1, .93, .85], 'f4'); t[2] += .08*s; put('plinth', *t)
h, w = size('rail'); f = an(h, w, 40, .7); c = np.full((h, w, 3), .27, 'f4')*np.array([1, .99, .97], 'f4')*(1 + .07*f)[..., None]; put('rail', c.astype('f4'), f*.1, .34 + .04*f, np.ones((h, w), 'f4'))
h, w = size('frame'); t = paint(h, w, 1.25); edges(t, .4); put('frame', *t)

# Lining, tray, keypad, screen ---------------------------------------------------------------------------------------------
h, w = size('lining'); f, g = an(h, w, .8, .8), an(h, w, 16, 16); y, x = grid(h, w)
c = np.array([.27, .255, .235], 'f4')*(1 + .07*f + .04*g)[..., None]*(.80 + .2*ss(0, 60, y))[..., None]; put('lining', c.astype('f4'), f*.35, np.full((h, w), .92, 'f4'), np.zeros((h, w), 'f4'))
h, w = size('tray'); f = an(h, w, .9, .9); put('tray', (np.full((h, w, 3), .022, 'f4')*(1 + .1*f)[..., None]).astype('f4'), f*.25, np.full((h, w), .58, 'f4'), np.zeros((h, w), 'f4'), np.full((h, w), .5, 'f4'))
h, w = size('screen'); t = [np.full((h, w, 3), .010, 'f4')*np.array([.9, 1.1, 1.], 'f4'), np.zeros((h, w), 'f4'), np.full((h, w), .26, 'f4'), np.zeros((h, w), 'f4')]
d = boxd(h, w, 9, 6, w - 10, h - 6, 3); k = ss(-.5, .8, d); t[0][:] = t[0]*(.45 - .45*k[..., None]) + k[..., None]*PAINT*(1.15 + 1.4*np.exp(-((d - 1.6)/.8)**2))[..., None]; t[2] += .35*k; t[1] += 3*k; put('screen', *t, .15 + .85*k)
h, w = size('drawer'); t = paint(h, w); y, x = grid(h, w)
for u in (x, w - 1 - x): bare(t, ss(1.1, .8, u/11 + (h - 1 - y)/9 + an(h, w, 2.2, 2)*.2)*.9)
put('drawer', *t)
h, w = size('post'); t = paint(h, w, 1.12); y, x = grid(h, w)      # side edge, left end is the floor
bare(t, ss(1.1, .8, x/19 + .5*(1 - y/h) + an(h, w, 3, 2)*.16)); put('post', *t)
h, w = size('sidechip'); t = paint(h, w); y, x = grid(h, w)        # lower border of a side, front edge on the left
bare(t, ss(1.1, .8, x/9 + (h - y)/26 + an(h, w, 1.8, 2.2)*.16)); put('sidechip', *t)
h, w = size('lock'); t = paint(h, w); keylock(t, w/2 - .5, h/2 - .5, 24); put('lock', *t)
h, w = size('gauge'); t = paint(h, w, .8); put('gauge', *t)
exec(open(D + '/keypad.py').read()) if os.path.exists(D + '/keypad.py') else None

dy, dx = np.gradient(H); S = .115; nm = np.stack([-dx*S, dy*S, np.ones_like(H)], 2); nm /= np.linalg.norm(nm, axis=2, keepdims=True)
B, NO, O = sr(np.clip(col, 0, 1)), nm*.5 + .5, np.stack([ao, np.clip(ro, .05, 1), me], 2)
src = {k: cv2.imread(f'{HOUSE}/T_HouseFurniture_{k}.png')[:, :, ::-1].astype('f4')/255 for k in ('BaseColor', 'Normal', 'ORM')}
for name, (own, turn) in dict(wood=('board', 1), woodedge=('edge', 0), woodbevel=('bevel', 0), handle=('handle', 0), metal=('metal', 0), runner=('runner', 0)).items():
    x, y, w, h = HR[own]; X, Y, W, HH = R[name]
    for k, out in (('BaseColor', B), ('Normal', NO), ('ORM', O)):
        p = src[k][y:y + h, x:x + w]
        if turn:
            p = np.rot90(p, -1).copy()
            if k == 'Normal': p = np.stack([p[..., 1], 1 - p[..., 0], p[..., 2]], 2)
        out[Y - PAD:Y + HH + PAD, X - PAD:X + W + PAD] = np.pad(p[:HH, :W], ((PAD, PAD), (PAD, PAD), (0, 0)), 'edge')
save = lambda n, v: cv2.imwrite(f'{D}/T_ShopFurniture_{n}.png', (np.clip(v, 0, 1)*255 + .5).astype('u1')[:, :, ::-1])
save('BaseColor', B); save('Normal', NO); save('ORM', O); json.dump(R, open(D + '/regions.json', 'w'))
