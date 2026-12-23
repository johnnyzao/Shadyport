"""What is drawn on the Nightline's own atlas: colour, relief, roughness, metal and lacquer of every piece, in car centimetres."""
import numpy as np

from raster import boxed, honeycomb, step, twill

LINEAR = lambda h: np.array([((int(h[i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)])
NAMED = dict(paint=(.932277, .827726, .666117), ruby=(.425905, .044553, .051122), aluminium=(.35, .37, .40), rim=(.35, .37, .40), disc=(.42, .43, .45), rubber=(.013, .013, .014),
             LampHouse=(.012, .012, .014), LampRim=(.62, .63, .66), LampRun=(.62, .64, .68), LampHead=(.45, .48, .55), LampTail=(.42, .008, .008),
             LampDark=(.03, .003, .003), LampBrake=(.50, .030, .022), LampReverse=(.62, .62, .64), LampAmber=(.68, .185, .025), BayD9772B=(.68, .185, .025))
# roughness, metal and lacquer of the finishes in Assets/Vehicles/Surface, by number
FINISH = {0: (.5, 0, 0), 1: (.38, 0, 1), 2: (.86, 0, 0), 3: (.48, 0, 0), 4: (.72, 0, 0), 5: (.34, .85, 0), 6: (.24, 0, 1), 7: (.92, 0, 0), 8: (.8, 0, 0), 9: (.3, 0, 1)}
OWN = dict(rubber=(.78, 0, 0), disc=(.26, 1, 0), rim=(.32, .85, 0), LampHouse=(.4, 0, 0), LampRim=(.2, 1, 0), LampRun=(.3, 0, 0), LampHead=(.08, 0, 0), LampTail=(.2, 0, 1),
           LampDark=(.3, 0, 0), LampBrake=(.2, 0, 1), LampReverse=(.25, 0, 1), LampAmber=(.2, 0, 1), BayD9772B=(.2, 0, 1), onyx=(.62, 0, 0))


def draw(s, slot, first, finish, part, pivot):
    """s: the sheet. slot, first (its slot before it became part of the steering wheel), finish, part: one value per texel."""
    shape = s.face.shape
    colour, rough, metal, lacquer, height = np.zeros((*shape, 3)), np.zeros(shape), np.zeros(shape), np.zeros(shape), np.zeros(shape)
    name = slot
    for k in np.unique(name[s.own]):
        k = str(k)
        m = name == k
        colour[m] = NAMED[k] if k in NAMED else LINEAR(k[3:]) if k.startswith("Bay") else (.0065, .0072, .0085)
        for f in np.unique(finish[m]):
            rough[m & (finish == f)], metal[m & (finish == f)], lacquer[m & (finish == f)] = OWN[k] if k in OWN else FINISH.get(int(f), FINISH[0])
    x, y, z = np.moveaxis(s.p, -1, 0)
    a, b = boxed(s.p, s.n)
    paint = slot == "paint"
    grain = np.random.default_rng(7).normal(0, 1, shape)
    wheel = np.char.startswith(part, "Roda_")
    body = part == "Body"

    # dark blade of the wing and front splitter: a fine weave that shows in the light more than in the colour
    carbon = (name == "Bay121820") & ((part == "Boot") | body & (x > 160) & (z < 24))
    h, over = twill((a + b) * .7071, (a - b) * .7071, 1.6)
    colour[carbon] = (np.array([.011, .012, .014]) * (.6 + .5 * h * np.where(over, 1.2, .85))[..., None])[carbon]
    rough[carbon], lacquer[carbon] = np.where(over, .34, .46)[carbon], 1
    # black edge of the bonded windows: glossy like the glass. The frames of the side windows stay satin
    edge = (name == "Bay121820") & body & (z > 90) & (abs(s.n[..., 2]) > .3)
    colour[edge], rough[edge] = (.006, .006, .007), .16
    # soft cloth and leather
    cloth = np.isin(name, ["Bay414D59", "Bay252D38"]) & np.isin(part, ["Body", "Front-1"]) & (x < 120)
    colour[cloth] *= (1 + .10 * grain)[cloth][:, None]
    seat = (name == "Bay414D59") & body & (x < 60)
    along = np.where(abs(s.n[..., 2]) > .7, x, z)
    line = np.minimum(abs((y + along * .8 + 200) % 6 - 3), abs((y - along * .8 + 200) % 6 - 3))
    height[seat] = (-.35 * np.exp(-(line / .55) ** 2))[seat]
    colour[seat] *= (1 - .55 * np.exp(-(line / .35) ** 2))[seat][:, None]
    # the fins of the cooler in the mouth shared the cloth of the seats
    fins = (name == "Bay414D59") & body & (x > 190)
    rough[fins], metal[fins], colour[fins] = .42, .8, (.075, .085, .10)
    # mesh in the grille, the mouth and the two ducts
    grille = (name == "Bay131920") & body & (x > 198) & (z > 26) & (s.n[..., 0] > .35) & ~((abs(y) < 17.6) & (x > 225))
    d = honeycomb(y, z * 1.2, 2.4)
    rib = 1 - step(.27, d, .18)
    colour[grille] = (np.array([.0022, .0022, .0025]) + rib[..., None] * [.017, .018, .020])[grille]
    rough[grille], height[grille] = (.85 - .45 * rib)[grille], (.4 * rib)[grille]
    # blank plates with a thin raised border
    plate = (name == "BayD8DFE4") & body & (abs(s.n[..., 0]) > .7)
    middle = np.where(x > 0, 45.6, 44.6)
    rand = np.minimum(16.5 - abs(y), 7.9 - abs(z - middle))
    rim = step(.45, rand, .15) * (1 - step(.8, rand, .15))
    height[plate], rough[plate] = (.12 * rim)[plate], .4
    colour[plate] *= (1 - .35 * rim)[plate][:, None]

    # lamps
    lamp = np.char.startswith(name, "Lamp") | (name == "BayD9772B")
    rows = lambda c, pitch, deep: deep * (.5 + .5 * np.cos(2 * np.pi * c / pitch))
    m = name == "LampHouse"
    height[m] = rows(z, 1.1, .05)[m]
    m = np.isin(name, ["LampReverse", "LampAmber", "BayD9772B"]) | (name == "LampTail") & (abs(y) < 38)
    height[m] = rows(np.where(abs(x) < 150, x, y), .8, .05)[m]
    # round lamps: rings inside the red glass and a waffle in the middle
    for cy, cz in ((-66.3, 82.2), (-47.6, 80.3)):
        near = body & (x < -200) & (np.hypot(abs(y) + cy, z - cz) < 9.6)
        r = np.hypot(abs(y) + cy, z - cz)
        m = near & (name == "LampTail")
        height[m] = rows(r, .75, .05)[m]
        m = near & np.isin(name, ["LampBrake", "LampAmber"])
        height[m] = (rows(y + cy, .9, .035) + rows(z - cz, .9, .035))[m]
        # the glass is darker towards its edge
        colour[m] *= (1.12 - .45 * np.clip(r / (5.5 if cy < -60 else 3.75), 0, 1) ** 3)[m][:, None]
    m = name == "LampHead"
    for cy, cz, big in ((-46.4, 63.6, 3.5), (-61., 64.6, 4.2)):
        r = np.hypot(abs(y) + cy, z - cz) / big
        near = m & (r < .75)
        colour[near] *= (.55 + .6 * np.cos(np.clip(r / .56, 0, 1) * 2.6) ** 2)[near][:, None]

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
        v = r - 23.5
        band = 1 - step(.12, abs(v - 1.6), .15) + (1 - step(.12, abs(v - 6.2), .15))
        ribs = ((v > 2.6) & (v < 3.4)) * (.5 + .5 * np.sign(np.sin(turn * 90)))
        height[wall], rough[wall] = (.16 * band + .07 * ribs)[wall], (.74 - .2 * band - .1 * ribs)[wall]
        disc = here & (name == "disc")
        lane, slotted = (r - 9.2) / 2.2, turn * 24 / (2 * np.pi)
        near = np.hypot((lane % 1 - .5) * 2.2, ((slotted + .33 * np.floor(lane)) % 1 - .5) * 2 * np.pi * np.maximum(r, 1) / 24)
        hole = (1 - step(.36, near, .22)) * (r > 9.2) * (r < 15.8)
        colour[disc] *= (1 - .93 * hole)[disc][:, None]
        height[disc], rough[disc] = (-.4 * hole)[disc], (.27 + .08 * np.sin(r * 9) + .5 * hole)[disc]
    return dict(colour=colour, rough=rough, metal=metal, lacquer=lacquer, height=height, paint=paint.astype(float), lamp=lamp)
