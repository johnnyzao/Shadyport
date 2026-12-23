"""What is drawn on the Lambo's own atlas: colour, relief, roughness, metal and lacquer of every piece, in car centimetres."""
import numpy as np

from raster import boxed, honeycomb, step, twill

LINEAR = lambda h: np.array([((int(h[i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)])
NAMED = dict(paint=(.932277, .827726, .666117), ruby=(.425905, .044553, .051122), aluminium=(.35, .37, .40), disc=(.42, .43, .45), rubber=(.013, .013, .014),
             LampHouse=(.012, .012, .014), LampRim=(.62, .63, .66), LampRun=(.62, .64, .68), LampHead=(.45, .48, .55), LampTail=(.42, .008, .008),
             LampDark=(.03, .003, .003), LampBrake=(.48, .012, .008), LampReverse=(.62, .62, .64))
# roughness, metal and lacquer of the finishes in Assets/Vehicles/Surface, by number
FINISH = {0: (.5, 0, 0), 1: (.38, 0, 1), 2: (.86, 0, 0), 3: (.48, 0, 0), 4: (.72, 0, 0), 5: (.34, .85, 0), 6: (.24, 0, 1), 7: (.92, 0, 0), 8: (.8, 0, 0), 9: (.3, 0, 1)}
OWN = dict(rubber=(.78, 0, 0), disc=(.26, 1, 0), Bay26292C=(.3, .85, 0), Bay8E1418=(.3, 0, 1), LampHouse=(.4, 0, 0), LampRim=(.2, 1, 0), LampRun=(.3, 0, 0),
           LampHead=(.08, 0, 0), LampTail=(.22, 0, 0), LampDark=(.3, 0, 0), LampBrake=(.22, 0, 0), LampReverse=(.25, 0, 0), onyx=(.62, 0, 0))


def draw(s, slot, first, finish, part, pivot):
    """s: the sheet. slot, first (its slot before it became part of the steering wheel), finish, part: one value per texel."""
    shape = s.face.shape
    colour, rough, metal, lacquer, height = np.zeros((*shape, 3)), np.zeros(shape), np.zeros(shape), np.zeros(shape), np.zeros(shape)
    name = np.where(slot == "Bay272A30", first, slot)
    for k in np.unique(name[s.own]):
        k = str(k)
        m = name == k
        colour[m] = NAMED[k] if k in NAMED else LINEAR(k[3:]) if k.startswith("Bay") else (.0065, .0072, .0085)
        for f in np.unique(finish[m]):
            rough[m & (finish == f)], metal[m & (finish == f)], lacquer[m & (finish == f)] = OWN[k] if k in OWN else FINISH[int(f)]
    x, y, z = np.moveaxis(s.p, -1, 0)
    a, b = boxed(s.p, s.n)
    paint = slot == "paint"
    grain = np.random.default_rng(7).normal(0, 1, shape)
    wheel = np.char.startswith(part, "Roda_")

    # carbon: a weave of 1.9 cm that shows in the light more than in the colour
    carbon = np.isin(name, ["Bay121820", "Bay141920", "Bay151A22"])
    h, over = twill((a + b) * .7071, (a - b) * .7071, 1.9)
    colour[carbon] = (np.array([.011, .012, .014]) * (.55 + .6 * h * np.where(over, 1.25, .8))[..., None])[carbon]
    rough[carbon], lacquer[carbon] = np.where(over, .34, .46)[carbon], 1
    # soft cloth and leather
    cloth = np.isin(name, ["Bay414D59", "Bay252D38"]) & ~wheel
    colour[cloth] *= (1 + .10 * grain)[cloth][:, None]
    seat = (name == "Bay414D59") & (part == "Body")
    along = np.where(abs(s.n[..., 2]) > .7, x, z)
    line = np.minimum(abs((y + along * .8 + 200) % 6 - 3), abs((y - along * .8 + 200) % 6 - 3))
    height[seat] = (-.35 * np.exp(-(line / .55) ** 2))[seat]
    colour[seat] *= (1 - .55 * np.exp(-(line / .35) ** 2))[seat][:, None]
    # honeycomb behind the front mouth and in the tail
    grille = (name == "Bay131920") & (part == "Body") & (abs(s.n[..., 0]) > .45) & ((x > 170) & (z > 16) & (z < 45) | (x < -196) & (z > 53) & (z < 78))
    grille &= ~((abs(y) < 24.2) & ((x > 215) | (x < -209)) & (abs(z - np.where(x > 0, 31.5, 63.4)) < 7.6))  # the number plates
    d = honeycomb(y, z * 1.25, 3.3)
    rib = 1 - step(.36, d, .2)
    colour[grille] = (np.array([.0022, .0022, .0025]) + rib[..., None] * [.017, .018, .020])[grille]
    rough[grille], height[grille] = (.85 - .45 * rib)[grille], (.55 * rib)[grille]

    # lamps
    lamp = np.char.startswith(name, "Lamp")
    rows = lambda c, pitch, deep: deep * (.5 + .5 * np.cos(2 * np.pi * c / pitch))
    m = name == "LampHouse"
    height[m] = rows(x * .55 + y, 1.15, .09)[m]
    m = np.isin(name, ["LampRun", "LampTail", "LampBrake", "LampReverse"])
    height[m] = rows(np.where(x > 0, x, y), .8, .05)[m]
    m = name == "LampHead"
    r = np.linalg.norm(s.p - [178.6, -61.6, 0], axis=2)
    colour[m] *= (.65 + .5 * np.cos(np.linalg.norm(s.p - s.p[m].mean(0), axis=2) * 2.2) ** 2)[m][:, None]

    # wheels, in the coordinates of their own axle
    for w in ("Roda_DE", "Roda_TE"):
        here = part == w
        if not here.any():
            continue
        q = s.p - pivot[w]
        r, turn, wide = np.hypot(q[..., 0], q[..., 2]), np.arctan2(q[..., 2], q[..., 0]), q[..., 1]
        R, side = pivot[w][2], s.n[..., 1]
        rubber = here & (name == "rubber")
        road = rubber & (r > R - 1.2)
        lo, hi = wide[rubber].min(), wide[rubber].max()
        t = (wide - lo) / (hi - lo)
        groove = np.zeros(shape)
        for c in (.27, .42, .58, .73):
            groove = np.maximum(groove, 1 - step(.35, abs(wide - (lo + c * (hi - lo))), .3))
        blocks = turn * 44 / (2 * np.pi) + 2.2 * abs(t - .5)
        cut = (1 - step(.055, abs(blocks % 1 - .5), .05)) * ((t < .25) | (t > .75) | (abs(t - .5) < .06))
        dark = np.maximum(groove, cut)
        height[road], colour[road] = (-.5 * dark)[road], (np.array([.017, .017, .018]) * (1 - .8 * dark)[..., None])[road]
        wall = rubber & ~road & (side < 0)
        v = r - r[wall].min()
        band = 1 - step(.12, abs(v - 1.2), .15) + (1 - step(.12, abs(v - 4.6), .15))
        ribs = ((v > 1.9) & (v < 2.7)) * (.5 + .5 * np.sign(np.sin(turn * 90)))
        height[wall], rough[wall] = (.16 * band + .07 * ribs)[wall], (.74 - .2 * band - .1 * ribs)[wall]
        disc = here & (name == "disc")
        lane, slotted = (r - .40 * R) / 2.6, turn * 24 / (2 * np.pi)
        near = np.hypot((lane % 1 - .5) * 2.6, ((slotted + .33 * np.floor(lane)) % 1 - .5) * 2 * np.pi * np.maximum(r, 1) / 24)
        face_ = disc & (r > .36 * R)
        hole = 1 - step(.42, near, .25)
        colour[face_] *= (1 - .93 * hole)[face_][:, None]
        height[face_], rough[face_] = (-.4 * hole)[face_], (.27 + .08 * np.sin(r * 9) + .5 * hole)[face_]
        cal = here & (name == "Bay8E1418") & (side < -.6)
        centre = np.pi if w == "Roda_DE" else 0
        far = np.minimum.reduce([np.hypot(((turn - centre - c + np.pi) % (2 * np.pi) - np.pi) * r, r - .56 * R) for c in (-.38, .38)])
        bolt = 1 - step(1.15, far, .2)
        colour[cal] = (colour * (1 - bolt)[..., None] + bolt[..., None] * [.10, .10, .11])[cal]
        height[cal] = (.35 * bolt * (.6 + .4 * step(.55, far, .2)))[cal]
    return dict(colour=colour, rough=rough, metal=metal, lacquer=lacquer, height=height, paint=paint.astype(float), lamp=lamp)
