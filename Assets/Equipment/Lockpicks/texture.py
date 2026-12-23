"""Base colour, normal (OpenGL) and occlusion/roughness/metallic of the lockpicks. python texture.py"""
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

import layout as L

HERE = Path(__file__).resolve().parent
S = L.SIZE
rng = np.random.default_rng(7)
row, col = np.mgrid[0:S, 0:S].astype(float)
smooth = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
mix = lambda a, b, k: a + (b - a) * k
noise = lambda sy, sx: (lambda n: n / n.std())(gaussian_filter(rng.standard_normal((S, S)), (sy, sx), mode="wrap"))

# Everything starts as warm steel, brushed along the tool. The recipe of the syringe: roughness near .29 that follows the grain.
grain = .6 * noise(.6, 26) + .4 * noise(1.6, 60)
blotch = noise(14, 30)
colour = np.array([.60, .565, .53])[None, None] * (1 + .045 * grain + .03 * blotch)[..., None]
rough = np.clip(.33 + .035 * grain + .03 * blotch, .2, .6)
metal = np.ones((S, S))
height = .0007 * grain                       # centimetres
ao = np.ones((S, S))

BLUE = np.array([22, 76, 138]) / 255
BLUE = np.where(BLUE <= .04045, BLUE / 12.92, ((BLUE + .055) / 1.055) ** 2.4)
paint = BLUE[None, None] * (1 + .06 * noise(3, 9) + .07 * blotch)[..., None]


def rounded(z, y, z0, z1, half, corner):
    """Signed distance to a rounded rectangle, negative inside."""
    dz, dy = abs(z - (z0 + z1) / 2) - (z1 - z0) / 2 + corner, abs(y) - half + corner
    return np.hypot(np.maximum(dz, 0), np.maximum(dy, 0)) + np.minimum(np.maximum(dz, dy), 0) - corner


def cover(area, k):
    """Paint over the steel: k is how much paint is left."""
    global colour, rough, metal
    colour = np.where(area[..., None], mix(colour, paint, k[..., None]), colour)
    rough = np.where(area, mix(rough, .40 + .05 * noise(2, 5) * .5, k), rough)
    metal = np.where(area, 1 - k, metal)


def stroke(z, y, z0, y0, z1, y1, width):
    dz, dy = z1 - z0, y1 - y0
    t = np.clip(((z - z0) * dz + (y - y0) * dy) / (dz * dz + dy * dy), 0, 1)
    return smooth(width, width * .35, np.hypot(z - z0 - t * dz, y - y0 - t * dy)) * smooth(0, .12, t) * smooth(1, .75, t)


# Marks of the concept: oblique strokes by the front rivet, chips on the lower edge at the front, scuffs by the rear rivet.
MARKS = dict(front=[(5.35, .20, 5.62, -.08, .018), (5.42, .02, 5.60, .16, .012), (5.52, -.20, 5.70, -.34, .014), (9.95, .42, 10.2, .20, .016),
                    (10.75, .05, 11.0, .32, .018), (10.7, -.30, 10.95, -.18, .013), (7.2, .55, 8.1, .52, .012)],
             back=[(5.4, -.30, 5.7, -.10, .015), (10.0, -.35, 10.25, -.48, .017), (10.8, .28, 10.9, -.02, .014), (6.4, -.56, 7.0, -.54, .012)])
CHIPS = dict(front=[(5.35, -.64, .11), (5.6, -.66, .07), (10.95, .5, .09), (4.35, .35, .06)], back=[(6.1, .65, .08), (10.7, -.62, .10), (4.4, -.4, .07)])
wobble = noise(2.2, 2.2)
for name in ("front", "back"):
    left, top, z0, y0 = L.AREAS[name]
    z, y = z0 + (col - left) / L.PPC, y0 - (row - top) / L.PPC
    area = (row >= top - 8) & (row < top + 212) & (col >= left - 8) & (col < left + 880)
    edge = -rounded(z, y, L.Z0, L.Z1, L.HALF, L.CORNER)
    pz0, pz1, ph, pc, _ = L.PANEL
    inner = -rounded(z, y, pz0, pz1, ph, pc)
    # The light edge of the concept is paint worn thin where the bevel meets the face.
    # The line comes and goes, and the open face stays clean.
    comes = smooth(-1.1, .9, noise(3, 16))
    bare = .62 * comes * smooth(.030, .006, abs(edge - L.BEVEL * .95) + .004 * wobble)
    bare = np.maximum(bare, .5 * comes * smooth(.026, .006, abs(inner + .004) + .003 * wobble))
    for cz, cy, r in CHIPS[name]: bare = np.maximum(bare, smooth(r, r * .55, np.hypot(z - cz, (y - cy) * 1.7) + .012 * wobble) * .85)
    scratch = np.zeros((S, S))
    for m in MARKS[name]: scratch = np.maximum(scratch, stroke(z, y, *m))
    # Crossed grooves that leave small diamonds, worn bright on top where the fingers hold.
    pitch, slope = .155, .72
    a, b = (z * slope + y) / pitch, (z * slope - y) / pitch
    wave = lambda v: abs((v % 1) - .5) * 2                       # 0 in the groove, 1 on the ridge
    diamond = np.minimum(wave(a), wave(b))
    inside = smooth(.03, .07, inner)
    worn = inside * smooth(.55, .95, diamond) * smooth(-.6, 1.3, blotch + .8 * np.exp(-((z - 7.6) / 1.1) ** 2))
    bare = np.maximum(bare, .22 * worn)
    k = 1 - np.clip(bare + .38 * scratch, 0, 1)
    cover(area, k)
    groove = inside * (1 - smooth(.0, .5, diamond))
    colour = np.where(area[..., None], colour * (1 - .45 * groove)[..., None], colour)
    ao = np.where(area, 1 - .5 * groove - .25 * np.exp(-(np.maximum(inner, 0) / .03) ** 2) * (inner > 0), ao)
    rough = np.where(area, rough + .10 * scratch + .12 * groove - .07 * worn, rough)
    height = np.where(area, .0009 * noise(1.5, 4) * .5 + inside * .028 * smooth(0, .6, diamond) - .003 * scratch - .0025 * smooth(.2, .8, bare), height)
    for rz in L.RIVETS:
        d = np.hypot(z - rz, y) - L.RIVET_R
        ao = np.where(area & (d > -.05), ao * (1 - .5 * np.exp(-(np.maximum(d, 0) / .05) ** 2)), ao)

left, top, width, tall = L.STRIP
area = (row >= top - 5) & (row < top + tall + 5)
v = (row - top) / tall
bare = .5 * smooth(-.6, 1.2, noise(3, 16)) * smooth(.10, .02, np.minimum(v, 1 - v))
cover(area, 1 - bare)
height = np.where(area, .0008 * noise(1.5, 4) - .0025 * bare, height)

# Steel: strokes across the root of the blade, and a dark line where it leaves the handle.
for name, tall in (("pick", 108), ("hook", 210)):
    left, top, z0, y0 = L.AREAS[name]
    z = z0 + (col - left) / L.PPC
    area = (row >= top - 6) & (row < top + tall)
    y = y0 - (row - top) / L.PPC
    s = np.zeros((S, S))
    for m in ((3.35, .10, 3.42, -.16, .012), (2.7, .14, 2.85, -.08, .010), (3.0, -.05, 3.5, -.12, .009), (1.4, .10, 1.9, .02, .009)): s = np.maximum(s, stroke(z, y, *m))
    rough = np.where(area, rough + .14 * s, rough)
    height = np.where(area, height - .002 * s, height)
    dark = np.exp(-(np.maximum(L.Z0 - z, 0) / .10) ** 2)
    ao = np.where(area, 1 - .55 * dark, ao)
    # The tip is polished by the pins.
    rough = np.where(area, rough - .07 * smooth(-1.2, -2.6, z), rough)
    colour = np.where(area[..., None], colour * (1 - .12 * dark)[..., None], colour)

cx, cy, r = L.RIVET
d = np.hypot(col - cx, row - cy) / r
area = d < 1.35
spin = np.arctan2(row - cy, col - cx)
colour = np.where(area[..., None], np.array([.60, .565, .53]) * (1 - .35 * smooth(.82, 1.05, d))[..., None] * (1 + .03 * blotch)[..., None], colour)
rough = np.where(area, .30 + .02 * np.sin(d * 60) + .05 * smooth(.7, 1., d), rough)
height = np.where(area, .0006 * np.sin(d * 60) - .002 * stroke(col, row, cx - 9, cy - 5, cx + 10, cy + 6, 1.6), height)

gy, gx = np.gradient(height * L.PPC)
n = np.dstack([-gx, gy, np.ones_like(gx)])
n /= np.linalg.norm(n, axis=2, keepdims=True)
c = np.clip(colour, 0, 1)
c = np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)
save = lambda name, a: Image.fromarray(np.uint8(np.clip(a, 0, 1) * 255 + .5)).save(HERE / name)
save("T_Lockpick_BaseColor.png", c)
save("T_Lockpick_Normal.png", n * .5 + .5)
save("T_Lockpick_ORM.png", np.dstack([ao, np.clip(rough, .08, 1), metal]))
print("LOCKPICK maps", S)
