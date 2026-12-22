"""Paints the maps of the loot sack from scratch: python Assets/Equipment/LootSack/textures.py

Atlas 2048 x 1024. Canvas and base from v=0 to .86, once around the sack. Rope from .88 to 1.
Normal is OpenGL. RM keeps roughness in G and metal in B.
"""
from pathlib import Path
import numpy as np, cv2
D = Path(__file__).resolve().parent
W, H = 4096, 2048      # painted at twice the size, then reduced
rng = np.random.default_rng(7)
SPLIT, BAND = .86, .30          # end of the canvas, and top of the dark base, both in v (see build.py)

def noise(fx, fy, seed, octaves=4):
    """Tileable around the sack (x), smooth value noise in 0..1."""
    r = np.random.default_rng(seed); out = np.zeros((H, W), np.float32); amp = 1; total = 0
    for o in range(octaves):
        nx, ny = int(fx*2**o), int(fy*2**o)+2
        g = r.random((ny, nx)).astype(np.float32); g = np.concatenate([g, g[:, :2]], 1)
        yy = np.linspace(0, ny-1.001, H, dtype=np.float32); xx = np.arange(W, dtype=np.float32)*nx/W
        m = cv2.remap(g, np.tile(xx, (H, 1)), np.tile(yy[:, None], (1, W)), cv2.INTER_CUBIC)
        out += m*amp; total += amp; amp *= .5
    return out/total

step = lambda a, b, x: (lambda t: t*t*(3-2*t))(np.clip((x-a)/(b-a), 0, 1))
v = 1-(np.arange(H)[:, None]+.5)/H; u = (np.arange(W)[None]+.5)/W
v = np.repeat(v, W, 1).astype(np.float32); u = np.repeat(u, H, 0).astype(np.float32)
# Plain weave: 420 warp threads around, threads of uneven width.
def weave(nx, ny, seed):
    wob = (noise(24, 14, seed)-.5)*.9
    a, b = u*nx+wob, v*ny+wob
    over = (np.floor(a)+np.floor(b)) % 2
    warp, weft = np.abs(np.sin(np.pi*a)), np.abs(np.sin(np.pi*b))
    thread = np.where(over > 0, warp*(.55+.45*weft), weft*(.55+.45*warp))
    slub = noise(300, 40, seed+1, 1)*over+noise(40, 170, seed+2, 1)*(1-over)
    return thread, slub
canvas, slub = weave(420, 230, 11)
nylon, nslub = weave(560, 310, 21)
base = v < BAND
big, mid, fine = noise(5, 4, 31), noise(16, 10, 32), noise(90, 50, 33)
# Canvas: warm beige, dirt gathering above the base, a few darker rubs and specks.
c = np.array([188, 171, 144], np.float32)*(1+.10*(big-.5)+.10*(mid-.5))[..., None]
c *= (.88+.15*canvas+.10*(slub-.5))[..., None]
low = step(.46, BAND, v)*step(.42, .72, mid*.6+big*.4)
rub = step(.63, .78, noise(9, 14, 34))*step(.80, .45, v)
dirt = np.clip(low*.42+rub*.20, 0, 1)[..., None]
c = c*(1-dirt)+np.array([122, 104, 79], np.float32)*(.82+.2*canvas)[..., None]*dirt
speck = step(.84, .90, noise(170, 95, 35, 3))[..., None]*step(.45, .7, mid)[..., None]*.35; c = c*(1-speck)+np.array([112, 92, 68])*speck
# Base: worn charcoal nylon with two tan scuffs.
n = np.array([51, 52, 51], np.float32)*(1+.22*(mid-.5)+.14*(big-.5))[..., None]*(.78+.30*nylon+.10*(nslub-.5))[..., None]
def spot(cu, cv, ru, rv):
    d = np.abs(u-cu); d = np.minimum(d, 1-d)
    return np.exp(-((d/ru)**2+((v-cv)/rv)**2))
scuff = np.clip((spot(.90, .165, .035, .025)+spot(.755, .16, .025, .03)+spot(.35, .17, .05, .03)+.5*spot(.55, .20, .04, .025))*step(.30, .62, noise(60, 34, 36)), 0, 1)
edge = step(.155, .12, v)*step(.12, .10, np.abs(v-.12))*step(.5, .75, noise(40, 10, 37))*.5
sc = np.clip(scuff*.62+edge, 0, .8)[..., None]; n = n*(1-sc)+np.array([128, 112, 80])*sc
col = np.where(base[..., None], n, c)
hgt = np.where(base, nylon*.5, canvas*.85+slub*.3+(mid-.5)*9)
rough = np.where(base, .74+.10*(mid-.5)+.12*sc[..., 0], .92-.05*canvas+.04*(big-.5))
# Join of the base: folded edge, shadow line and one row of thread.
hgt += 4*step(BAND+.004, BAND-.002, v)*step(BAND-.05, BAND-.01, v)
col *= (1-.45*np.exp(-((v-BAND-.003)/.0022)**2))[..., None]
def stitches(coord, off, width, pitch, colour, depth=2.2, shade=.25):
    global hgt, col
    t = (coord*pitch) % 1; m = step(width, width*.45, np.abs(off))*step(0, .10, t)*step(.74, .62, t)
    hgt = hgt+m*depth*1.2-depth*.5*step(width*2.6, width, np.abs(off))
    col = col*(1-shade*step(width*2.6, width, np.abs(off))[..., None]*(1-m[..., None])); col = col*(1-m[..., None])+np.array(colour, np.float32)*m[..., None]
stitches(u, v-(BAND-.018), .0034, 92, (150, 146, 118))
# Side seam: piping at u=0 and its thread, over canvas and base.
du = np.minimum(u, 1-u)
hgt += 9*np.exp(-(du/.0026)**2)-4*np.exp(-((du-.0062)/.0016)**2)
col *= (1-.20*np.exp(-((du-.0062)/.0018)**2))[..., None]
right = np.where(u < .5, u, u-1)
stitches(v, right+.0115, .0017, 62, (150, 136, 108), 1.4, .10)
# Loose hem of the mouth.
stitches(u, v-.815, .0022, 110, (164, 147, 118), 1.2, .10)
# Rope: three strands and their fibres. u runs along the rope.
r = v > .87
t = (v-.88)/.12; s = u*46+t*3
strand = np.abs(np.sin(np.pi*s)); fibre = np.sin(2*np.pi*(u*46*7-t*9)+4*noise(200, 60, 41, 2))*.5+.5
rc = np.array([66, 66, 67], np.float32)*(.45+.62*strand+.20*(fibre-.5)+.25*(fine-.5))[..., None]
col = np.where(r[..., None], rc, col); hgt = np.where(r, strand*6+fibre*.9, hgt); rough = np.where(r, .86, rough)
gx = (np.roll(hgt, -1, 1)-np.roll(hgt, 1, 1))*.5; gy = (np.roll(hgt, -1, 0)-np.roll(hgt, 1, 0))*.5
N = np.stack([-gx*1.5, gy*1.5, np.ones_like(gx)], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True)
save = lambda name, a: cv2.imwrite(str(D/f'T_LootSack_{name}.png'), np.clip(cv2.resize(a.astype(np.float32), (2048, 1024), interpolation=cv2.INTER_AREA), 0, 255).round().astype(np.uint8)[..., ::-1])
save('BaseColor', col); save('Normal', N*127.5+127.5)
save('RM', np.stack([np.full_like(rough, 255), rough*255, np.zeros_like(rough)], -1))
