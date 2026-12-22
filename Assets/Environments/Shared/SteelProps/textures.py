"""SteelProps sheet, 1024: painted steel in nine colours, two woods, velvet, brushed steel, brass, black metal, the printed parts of
the cash machine and the file cabinet, and the bottles and packages of the shelves. OpenGL normal. Only tone and mark positions come
from the approved images. No light is painted into the colour."""
import json
from pathlib import Path
import cv2
import numpy as np
HERE = Path(__file__).resolve().parent
N, PAD = 1024, 4
rng = np.random.default_rng(2212)
lin = lambda *c: (np.array(c, 'f4')/255)**2.2
ss = lambda a, b, x: (lambda t: t*t*(3 - 2*t))(np.clip((x - a)/(b - a), 0, 1))
PAINT = dict(char=(74, 76, 79), green=(44, 72, 54), cream=(222, 211, 190), navy=(52, 68, 92), grey=(142, 148, 156),
             sage=(126, 141, 124), white=(222, 224, 222), mint=(160, 190, 181), evid=(40, 54, 90))
SIZE = {**{'p_' + k: (116, 290) for k in PAINT if k != 'evid'}, 'p_evid': (180, 116), 'velvet': (116, 116), 'pharm': (116, 116), 'dark': (70, 116), 'light': (70, 116),
        'dial': (110, 110), 'wood': (300, 150), 'walnut': (300, 150), 'screen': (96, 72), 'keypad': (64, 64), 'cardslot': (64, 40), 'cashslot': (110, 40),
        'label': (64, 40), 'pull': (64, 36), 'grille': (200, 28), 'lock': (28, 28),
        'steel': (300, 34), 'black': (300, 34), 'brass': (300, 24), 'ply': (300, 24),
        'l_red': (110, 64), 'l_tri': (110, 64), 'l_brown': (110, 64), 'l_blue': (110, 64), 'l_green': (110, 64), 'l_dot': (110, 64),
        'amber': (50, 64), 'gbottle': (50, 64), 'bbottle': (50, 64), 'frost': (50, 64), 'cork': (50, 64), 'perfume': (50, 64), 'tin': (110, 40),
        'card': (90, 110), 'cardgreen': (90, 110), 'bag': (110, 110), 'glass': (24, 24), **{'b_' + k: (240, 8) for k in [*PAINT, 'wood', 'walnut']}}
# rows, tallest first
R, x, y, row = {}, 0, 0, 0
for k, (w, h) in sorted(SIZE.items(), key=lambda i: (-i[1][1], -i[1][0])):
    if x + w + 2*PAD > N: x, y, row = 0, y + row, 0
    R[k] = (x + PAD, y + PAD, w, h); x += w + 2*PAD; row = max(row, h + 2*PAD)
assert y + row <= N, y + row
print('rows used', y + row)
col = np.zeros((N, N, 3), 'f4'); H = np.zeros((N, N), 'f4'); ro = np.full((N, N), .6, 'f4'); me = np.zeros((N, N), 'f4'); ao = np.ones((N, N), 'f4')


def an(h, w, sx, sy):
    p = int(3*max(sx, sy)) + 2
    a = cv2.GaussianBlur(rng.standard_normal((h + 2*p, w + 2*p)).astype('f4'), (0, 0), sigmaX=sx, sigmaY=sy)[p:p + h, p:p + w]
    return (a - a.mean())/(a.std() + 1e-6)


def put(n, c, h=0, r=.5, m=0, a=1):
    x, y, w, hh = R[n]; s = np.s_[y - PAD:y + hh + PAD, x - PAD:x + w + PAD]
    for d, v in ((col, c), (H, h), (ro, r), (me, m), (ao, a)):
        v = np.broadcast_to(np.asarray(v, 'f4'), (hh, w) + d.shape[2:])
        d[s] = np.pad(v, ((PAD, PAD), (PAD, PAD)) + ((0, 0),)*(v.ndim - 2), 'edge')


grid = lambda h, w: np.mgrid[:h, :w].astype('f4')
STEEL = np.array([.42, .41, .395], 'f4')


def mix(c, k, q): return c*(1 - k[..., None]) + k[..., None]*np.asarray(q, 'f4')
def scratch(h, w, p, q, t):
    yy, xx = grid(h, w); p, q = np.array(p, 'f4'), np.array(q, 'f4'); d = q - p; L = np.hypot(*d)
    u, v = ((xx - p[0])*d[0] + (yy - p[1])*d[1])/L, ((xx - p[0])*-d[1] + (yy - p[1])*d[0])/L
    return np.exp(-(v/t)**2)*ss(0, L*.2, u)*ss(L, L*.7, u)


def paint(h, w, base, worn=.9):
    v = 1 + .020*an(h, w, 1, 1) + .015*an(h, w, 26, 34) + .02*an(h, w, 5, 9)
    c, hh, r, m = np.asarray(base)*v[..., None], an(h, w, 1.3, 1.3)*.07, .42 + .02*an(h, w, 9, 9) + .012*an(h, w, 1, 1), np.zeros((h, w), 'f4')
    yy, xx = grid(h, w); d = np.minimum(np.minimum(yy, h - 1 - yy), np.minimum(xx, w - 1 - xx))
    corner = np.hypot(np.minimum(xx, w - 1 - xx), np.minimum(yy, h - 1 - yy))
    k = ss(.2, .6, an(h, w, 2, 2)*.4 + ss(16, 0, corner)*.9 - d*.30 + worn - 1.35)*.85           # bare metal at the corners
    c = mix(c, k, STEEL*.8); m = np.maximum(m, k*.8); hh -= k*1.2
    for a, b in (((.62, .20), (.78, .13)), ((.30, .70), (.46, .62)), ((.55, .86), (.62, .81))):
        g = scratch(h, w, (a[0]*w, a[1]*h), (b[0]*w, b[1]*h), .55)*.38; c = mix(c, g, np.asarray(base)*1.5 + .05); hh -= g*.8; r = r + g*.1
    return c.astype('f4'), hh, r, m


for k, t in PAINT.items():
    x, y, w, h = R['p_' + k]; put('p_' + k, *paint(h, w, lin(*t)))
    x, y, w, h = R['b_' + k]; e = ss(1.5, 2.6, an(h, w, 9, 1.6)); c = mix(np.ones((h, w, 3), 'f4')*(lin(*t)*1.22 + .012), e*.8, STEEL); put('b_' + k, c, 0, .40, e*.75)


def wood(h, w, tone, k=1.):
    warp = an(w, h, 24, 130).T*4; yy, xx = grid(h, w); s = lambda a: cv2.remap(a.astype('f4'), xx, yy + warp, 1, borderMode=cv2.BORDER_REFLECT)
    ring = s(np.sin((yy/(11*k) + an(h, w, 200, 30)*1.4)*2*np.pi)); fib = s(an(h, w, 26, 1.)*.7 + an(h, w, 60, 2.2)*.5); pore = ss(1.7, 2.5, s(an(h, w, 7, .62))); low = an(h, w, 60, 18)
    v = np.clip(1 + ring*.05 + fib*.085 + low*.05 - pore*.15, .2, 2)
    return (np.asarray(tone)*v[..., None]**np.array([.85, 1.05, 1.2], 'f4')).astype('f4'), fib*.25 - pore*.9, .46 - fib*.015 + pore*.12


for k, t in (('wood', (146, 92, 64)), ('walnut', (82, 48, 36))):
    x, y, w, h = R[k]; put(k, *wood(h, w, lin(*t))); x, y, w, h = R['b_' + k]; put('b_' + k, lin(*t)*(1.4 + .15*an(h, w, 12, 1.5))[..., None], 0, .42)
x, y, w, h = R['ply']; c, hh, r = wood(h, w, lin(196, 158, 118)); put('ply', c, hh*.5, r + .1)
x, y, w, h = R['velvet']; f = an(h, w, .8, .8); put('velvet', lin(28, 66, 48)*(1 + .12*f + .12*an(h, w, 14, 8))[..., None].clip(.4, 2), f*.5, .92)
for k, t, r in (('pharm', (148, 172, 146), .5), ('dark', (50, 51, 54), .62), ('light', (206, 210, 210), .45)):
    x, y, w, h = R[k]; put(k, lin(*t)*(1 + .025*an(h, w, 1, 1) + .04*an(h, w, 20, 20))[..., None], an(h, w, 1.2, 1.2)*.06, r)
x, y, w, h = R['steel']; b = an(h, w, 24, .7); put('steel', np.array([.50, .49, .47], 'f4')*(1 + .10*b + .05*an(h, w, 30, 8))[..., None], b*.1, .34 + .03*b, .95)
x, y, w, h = R['brass']; b = an(h, w, 24, .7); put('brass', np.array([.50, .34, .15], 'f4')*(1 + .10*b + .08*an(h, w, 30, 8))[..., None], b*.1, .36 + .03*b, .95)
x, y, w, h = R['black']; b = an(h, w, 14, .8); put('black', lin(50, 51, 54)*(1 + .10*b + .1*an(h, w, 12, 6))[..., None], b*.12, .45, .2)
# dial: turned steel with ticks on the rim
x, y, w, h = R['dial']; yy, xx = grid(h, w); q, a = np.hypot(xx - w/2 + .5, yy - h/2 + .5)/(w/2), np.arctan2(yy - h/2 + .5, xx - w/2 + .5)
c = np.array([.47, .46, .44], 'f4')*(1 + .10*np.cos(2*a + .7) + .06*np.sin(q*150) + .03*an(h, w, 1, 1))[..., None]
tick = ss(.35, .1, np.abs((a/(2*np.pi)*40) % 1 - .5))*ss(.78, .80, q)*ss(.95, .93, q); c = mix(c, tick*.85, lin(30, 30, 32)); g = np.exp(-((q - .70)/.025)**2) + np.exp(-((q - .33)/.02)**2); c *= (1 - .5*np.clip(g, 0, 1))[..., None]
mark = ss(1.6, .8, np.abs(xx - w/2 + .5))*ss(.36, .40, q)*ss(.68, .64, q)*(yy < h/2); c = mix(c, mark, lin(190, 60, 45)); put('dial', c, -g*3 - tick*1.5, .30 + .03*np.sin(q*150), .95*(1 - .9*np.maximum(tick, mark)))
# printed parts
x, y, w, h = R['screen']; yy, xx = grid(h, w); d = np.minimum(np.minimum(yy, h - 1 - yy), np.minimum(xx, w - 1 - xx)); f = ss(9, 7, d); put('screen', mix(np.ones((h, w, 3), 'f4')*lin(30, 36, 42), f, lin(72, 76, 82)), f*3, .16 + .3*f, 0)
x, y, w, h = R['keypad']; yy, xx = grid(h, w); u, v = (xx - 6)/(w - 12)*3, (yy - 6)/(h - 12)*4; inn = (u > 0)*(u < 3)*(v > 0)*(v < 4); q = np.maximum(np.abs(u % 1 - .5), np.abs(v % 1 - .5)); key = ss(.40, .34, q)*inn; put('keypad', mix(np.ones((h, w, 3), 'f4')*lin(64, 67, 72), key, lin(176, 180, 184)), key*4, .42, .3*key, 1 - .4*(inn*(1 - key)))
def slot(n, base, hole, metal, inset=.24, half=.10):
    x, y, w, h = R[n]; yy, xx = grid(h, w); d = np.minimum(np.minimum(yy, h - 1 - yy), np.minimum(xx, w - 1 - xx)); k = ss(half*h + 1, half*h - 1, np.abs(yy - h/2 + .5))*ss(inset*w - 1, inset*w + 1, xx)*ss(inset*w - 1, inset*w + 1, w - 1 - xx); b = 1 + .06*an(h, w, 12, .8)
    put(n, mix(np.ones((h, w, 3), 'f4')*np.asarray(base)*b[..., None], k, hole), ss(0, 3, d)*2 - k*7, .36, metal*(1 - k), 1 - .7*k)
slot('cardslot', STEEL, lin(14, 14, 16), .9, .20, .10); slot('cashslot', STEEL, lin(14, 14, 16), .9, .10, .16)
x, y, w, h = R['label']; yy, xx = grid(h, w); d = np.minimum(np.minimum(yy, h - 1 - yy), np.minimum(xx, w - 1 - xx)); f = ss(7, 5, d); put('label', mix(np.ones((h, w, 3), 'f4')*lin(214, 206, 186)*(1 + .03*an(h, w, 3, 3))[..., None], f, STEEL), f*4, .7 - .35*f, .92*f)
x, y, w, h = R['pull']; yy, xx = grid(h, w); d = np.minimum(np.minimum(yy, h - 1 - yy), np.minimum(xx, w - 1 - xx)); f = ss(6, 4, d); sh = .35 + .65*yy/h; put('pull', mix(STEEL*.55*sh[..., None], f, STEEL), f*5, .36, .92, .45 + .55*np.maximum(f, yy/h))
x, y, w, h = R['grille']; yy, xx = grid(h, w); b = ss(-.2, .4, np.cos(yy/h*2*np.pi*5)); put('grille', lin(26, 27, 29)*(.4 + b)[..., None], b*4, .5, 0, .5 + .5*b)
x, y, w, h = R['lock']; yy, xx = grid(h, w); q = np.hypot(xx - w/2 + .5, yy - h/2 + .5)/(w/2); k = ss(2, 1, np.abs(xx - w/2 + .5))*ss(.5, .42, q); put('lock', mix(np.ones((h, w, 3), 'f4')*STEEL, k, lin(12, 12, 12)), -k*4, .32, .95*(1 - k))
# shelf goods
KRAFT = lin(203, 178, 142)
def paper(h, w, t=KRAFT): return np.asarray(t)*(1 + .035*an(h, w, 1, 1) + .05*an(h, w, 5, 2))[..., None]
RED, OLIVE, BROWN, BLUE = lin(122, 48, 44), lin(84, 100, 52), lin(108, 78, 62), lin(92, 114, 138)
yyl, xxl = grid(64, 110); band = ss(9.5, 8.5, np.abs(yyl - 32)); disc = ss(20, 19, np.hypot(xxl - 55, yyl - 32)); tri = ((yyl > 14) & (yyl < 50) & (np.abs(xxl - 55) < (yyl - 14)*.58)).astype('f4')
for n, k, t in (('l_red', band, RED), ('l_green', band, OLIVE), ('l_brown', band, BROWN), ('l_tri', cv2.GaussianBlur(tri, (0, 0), .6), OLIVE), ('l_blue', disc, BLUE), ('l_dot', disc, RED)): put(n, mix(paper(64, 110), k*.92, t), an(64, 110, 1, 1)*.1, .74)
for n, t, r in (('amber', (166, 96, 30), .10), ('gbottle', (38, 50, 22), .10), ('bbottle', (56, 28, 16), .10), ('frost', (198, 204, 208), .42), ('perfume', (214, 200, 156), .10)):
    x, y, w, h = R[n]; put(n, lin(*t)*(1 + .04*an(h, w, 10, 14))[..., None], 0, r)
x, y, w, h = R['cork']; put('cork', lin(140, 92, 60)*(1 + .12*an(h, w, 1.2, 1.2))[..., None], an(h, w, 1.2, 1.2)*.3, .8)
x, y, w, h = R['tin']; b = an(h, w, 20, .8); put('tin', np.array([.55, .54, .52], 'f4')*(1 + .07*b)[..., None], b*.1, .30, .95)
x, y, w, h = R['card']; put('card', paper(h, w, lin(178, 142, 100)), an(h, w, 1, 1)*.15, .84)
x, y, w, h = R['cardgreen']; yy, xx = grid(h, w); put('cardgreen', mix(paper(h, w, lin(178, 142, 100)), ss(10, 9, np.abs(yy - h*.55))*.92, OLIVE), an(h, w, 1, 1)*.15, .82)
x, y, w, h = R['bag']; yy, xx = grid(h, w); cr = an(h, w, 6, 9) + .6*an(h, w, 3, 3); q = ss(24, 23, np.abs(xx - w/2) + np.abs(yy - h*.58)); fold = np.exp(-((yy - h*.20)/1.2)**2); c = mix(paper(h, w, lin(172, 128, 84))*(1 + .05*cr)[..., None], q*.9, RED); put('bag', c*(1 - .35*fold)[..., None], cr*1.3 - fold*3, .86)
put('glass', lin(214, 226, 226), 0, .08)
S = .115; dy, dx = np.gradient(H); n = np.stack([-dx*S, dy*S, np.ones_like(H)], 2); n /= np.linalg.norm(n, axis=2, keepdims=True)
sr = lambda v: np.where(v <= .0031308, 12.92*v, 1.055*np.clip(v, 1e-6, 1)**(1/2.4) - .055)
for tag, v in (('BaseColor', sr(np.clip(col, 0, 1))), ('Normal', n*.5 + .5), ('ORM', np.stack([ao, np.clip(ro, .05, 1), np.clip(me, 0, 1)], 2))):
    cv2.imwrite(str(HERE/f'T_SteelProps_{tag}.png'), (np.clip(v, 0, 1)*255 + .5).astype('u1')[..., ::-1])
json.dump(R, open(HERE/'regions.json', 'w'))
