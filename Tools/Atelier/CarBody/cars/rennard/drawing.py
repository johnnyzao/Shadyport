"""What is drawn on the Rennard's own atlas: colour, relief, roughness, metal and lacquer of every piece, in car centimetres."""
import numpy as np

from raster import boxed, honeycomb, step, twill

LINEAR = lambda h: np.array([((int(h[i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)])
NAMED = dict(paint=(.932277, .827726, .666117), ruby=(.425905, .044553, .051122), aluminium=(.35, .37, .40), disc=(.40, .41, .43), rubber=(.013, .013, .014),
             LampHouse=(.012, .012, .014), LampRim=(.50, .52, .55), LampRun=(.70, .72, .76), LampHead=(.30, .33, .39), LampTail=(.42, .012, .012),
             LampDark=(.018, .007, .009), LampBrake=(.46, .014, .010), LampReverse=(.60, .60, .62))
# roughness, metal and lacquer of the finishes in Assets/Vehicles/Surface, by number
FINISH = {0: (.5, 0, 0), 1: (.38, 0, 1), 2: (.86, 0, 0), 3: (.48, 0, 0), 4: (.72, 0, 0), 5: (.34, .85, 0), 6: (.24, 0, 1), 7: (.92, 0, 0), 8: (.8, 0, 0), 9: (.3, 0, 1)}
OWN = dict(rubber=(.78, 0, 0), disc=(.26, 1, 0), Bay3A3E44=(.32, .85, 0), Bay1F2226=(.38, .85, 0), Bay292D35=(.4, .85, 0), LampHouse=(.4, 0, 0), LampRim=(.22, 1, 0),
           LampRun=(.25, 0, 0), LampHead=(.08, 0, 0), LampTail=(.22, 0, 0), LampDark=(.25, 0, 0), LampBrake=(.22, 0, 0), LampReverse=(.25, 0, 0))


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
            rough[m & (finish == f)], metal[m & (finish == f)], lacquer[m & (finish == f)] = OWN[k] if k in OWN else FINISH[int(f)]
    x, y, z = np.moveaxis(s.p, -1, 0)
    a, b = boxed(s.p, s.n)
    paint = slot == "paint"
    grain = np.random.default_rng(16).normal(0, 1, shape)
    wheel = np.char.startswith(part, "Roda_")

    # carbon of the wing, the sills, the splitter and the diffuser: a weave that shows in the light more than in the colour
    carbon = name == "Bay1A1D22"
    h, over = twill((a + b) * .7071, (a - b) * .7071, 1.9)
    colour[carbon] = (np.array([.011, .0125, .0155]) * (.55 + .6 * h * np.where(over, 1.25, .8))[..., None])[carbon]
    rough[carbon], lacquer[carbon] = np.where(over, .34, .46)[carbon], 1
    # cloth, and pleats across the middle of the seats
    cloth = np.isin(name, ["Bay414D59", "Bay252D38", "Bay1C2026"]) & (finish != 5) & ~wheel
    colour[cloth] *= (1 + .08 * grain)[cloth][:, None]
    seat = (name == "Bay414D59") & (part == "Body") & (x < 12) & (z < 90)
    along = np.where(abs(s.n[..., 2]) > .7, x, z)
    line = abs(along % 5.2 - 2.6)
    height[seat] = (-.35 * np.exp(-(line / .5) ** 2))[seat]
    colour[seat] *= (1 - .5 * np.exp(-(line / .35) ** 2))[seat][:, None]
    # mesh behind the front mouth, the side intakes, the ducts and the diffuser
    ahead = abs(s.n[..., 0]) > .4
    grille = (name == "Bay131920") & (part == "Body") & (ahead & (x > 176) & (z > 20) | ahead & (x < -166) & (z > 24) & (z < 44) | (abs(s.n[..., 1]) > .4) & (abs(y) > 78) & (x < -70) & (x > -96) & (z > 54))
    d = honeycomb(np.where(abs(x) < 100, x, y), z * 1.2, 2.6)
    rib = 1 - step(.3, d, .2)
    colour[grille] = (np.array([.0022, .0022, .0025]) + rib[..., None] * [.016, .017, .019])[grille]
    rough[grille], height[grille] = (.85 - .45 * rib)[grille], (.45 * rib)[grille]
    # the indicator beside the wheel never lights: its amber core is drawn under the smoked lens
    lens = (name == "Bay343B43") & (part == "Body") & (x > 140) & (abs(y) > 84)
    core = (1 - step(.24, abs(z - 58.9 + (x - 160.6) * .02), .18)) * (1 - step(3.4, abs(x - 160.3), .4))
    colour[lens] = (colour * (1 - core)[..., None] + core[..., None] * [.42, .13, .018])[lens]
    # red glass over cells
    m = name == "ruby"
    height[m] = (.04 * np.cos(2 * np.pi * y / .9) * np.cos(2 * np.pi * z / .9))[m]

    # lamps
    lamp = np.char.startswith(name, "Lamp") & ~wheel
    rows = lambda c, pitch, deep: deep * (.5 + .5 * np.cos(2 * np.pi * c / pitch))
    m = name == "LampHouse"
    height[m] = rows(y, 1.2, .08)[m]
    m = np.isin(name, ["LampTail", "LampBrake", "LampReverse"])
    height[m] = rows(y, .9, .05)[m]
    m = name == "LampRun"
    colour[m] *= (.88 + .12 * np.cos(2 * np.pi * y / .8))[m][:, None]
    m = name == "LampHead"
    if m.any():
        colour[m] *= (.55 + .6 * np.cos(np.linalg.norm(s.p - s.p[m].mean(0), axis=2) * 1.7) ** 2)[m][:, None]

    # wheels, in the coordinates of their own axle
    for w in ("Roda_DE", "Roda_TE"):
        here = part == w
        if not here.any():
            continue
        q = s.p - pivot[w]
        r, turn, wide = np.hypot(q[..., 0], q[..., 2]), np.arctan2(q[..., 2], q[..., 0]), q[..., 1]
        R, side = pivot[w][2], s.n[..., 1]
        rubber = here & (name == "rubber")
        road = rubber & (r > R - 1.3)
        lo, hi = wide[rubber].min(), wide[rubber].max()
        t = (wide - lo) / (hi - lo)
        groove = np.zeros(shape)
        for c in (.24, .41, .59, .76):
            groove = np.maximum(groove, 1 - step(.38, abs(wide - (lo + c * (hi - lo))), .3))
        blocks = turn * 46 / (2 * np.pi) + 1.6 * abs(t - .5)
        cut = (1 - step(.05, abs(blocks % 1 - .5), .05)) * ((t < .22) | (t > .78))
        dark = np.maximum(groove, cut)
        height[road], colour[road] = (-.5 * dark)[road], (np.array([.017, .017, .018]) * (1 - .8 * dark)[..., None])[road]
        wall = rubber & ~road & (side < 0)
        v = r - r[wall].min()
        band = 1 - step(.12, abs(v - 1.2), .15) + (1 - step(.12, abs(v - 5.2), .15))
        ribs = ((v > 2.) & (v < 2.8)) * (.5 + .5 * np.sign(np.sin(turn * 90)))
        height[wall], rough[wall] = (.16 * band + .07 * ribs)[wall], (.74 - .2 * band - .1 * ribs)[wall]
        disc = here & (name == "disc")
        lane, slotted = (r - .30 * R) / 2.4, turn * 26 / (2 * np.pi)
        near = np.hypot((lane % 1 - .5) * 2.4, ((slotted + .33 * np.floor(lane)) % 1 - .5) * 2 * np.pi * np.maximum(r, 1) / 26)
        face_ = disc & (r > .30 * R) & (abs(side) > .7)
        hole = 1 - step(.4, near, .25)
        colour[face_] *= (1 - .93 * hole)[face_][:, None]
        height[face_], rough[face_] = (-.4 * hole)[face_], (.27 + .08 * np.sin(r * 9) + .5 * hole)[face_]
    return dict(colour=colour, rough=rough, metal=metal, lacquer=lacquer, height=height, paint=paint.astype(float), lamp=lamp)
