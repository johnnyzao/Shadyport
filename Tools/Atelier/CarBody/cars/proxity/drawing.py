"""What is drawn on the van's own atlas: colour, relief, roughness, metal and lacquer of every piece, in car centimetres."""
import numpy as np

from raster import boxed, honeycomb, step

LINEAR = lambda h: np.array([((int(h[i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)])
NAMED = dict(paint=(.932277, .827726, .666117), ruby=(.425905, .044553, .051122), aluminium=(.35, .37, .40), rubber=(.013, .013, .014),
             LampHouse=(.010, .011, .013), LampRim=(.05, .052, .058), LampRun=(.62, .64, .68), LampHead=(.45, .48, .55), LampTail=(.42, .008, .008),
             LampDark=(.05, .003, .003), LampBrake=(.48, .012, .008), LampReverse=(.62, .62, .64))
# roughness, metal and lacquer of the finishes in Assets/Vehicles/Surface, by number
FINISH = {0: (.5, 0, 0), 1: (.38, 0, 1), 2: (.86, 0, 0), 3: (.48, 0, 0), 4: (.72, 0, 0), 5: (.34, .85, 0), 6: (.24, 0, 1), 7: (.92, 0, 0), 8: (.8, 0, 0), 9: (.3, 0, 1)}
OWN = dict(rubber=(.78, 0, 0), LampHouse=(.4, 0, 0), LampRim=(.42, 1, 0), LampRun=(.3, 0, 0), LampHead=(.08, 0, 0), LampTail=(.2, 0, 1), LampDark=(.3, 0, 0),
           LampBrake=(.2, 0, 1), LampReverse=(.22, 0, 1), onyx=(.62, 0, 0), Bay1A1C1F=(.58, 0, 0), Bay131920=(.7, 0, 0), Bay0E0F12=(.6, 0, 0), Bay15181C=(.75, 0, 0),
           Bay8C9196=(.55, 0, 0), Bay5C5148=(.7, 0, 0))
HOLES = 14


def draw(s, slot, first, finish, part, pivot):
    """s: the sheet. slot, first (unused here: the steering wheel is a slot of its own), finish, part: one value per texel."""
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
    noise = np.random.default_rng(7)
    grain = noise.normal(0, 1, shape)
    wheel, leaf = np.char.startswith(part, "Roda_"), np.char.startswith(part, "Porta_")
    bay = np.char.startswith(part, "Bay.")

    # bare black plastic of a work van: a fine grain, a little worn where hands and feet go
    bare = np.isin(name, ["Bay1A1C1F", "Bay131920"]) & ~wheel
    height[bare] = (.006 * grain)[bare]
    rough[bare] += (.025 * grain)[bare]
    # cloth and leather
    cloth = np.isin(name, ["Bay414D59", "Bay252D38"]) & ~wheel & ~bay
    colour[cloth] *= (1 + .10 * grain)[cloth][:, None]
    seat = (name == "Bay414D59") & (part == "Body") & (x < 45)
    line = abs((y + 200) % 5 - 2.5)
    height[seat] = (-.3 * np.exp(-(line / .5) ** 2))[seat]
    colour[seat] *= (1 - .5 * np.exp(-(line / .3) ** 2))[seat][:, None]
    # load space: painted panels, and a floor of coated board with small raised hexagons
    panel = name == "Bay8C9196"
    colour[panel] *= (1 + .025 * grain)[panel][:, None]
    floor = (name == "Bay5C5148") & (s.n[..., 2] > .7)
    d = honeycomb(x, y, 2.4)
    rib = 1 - step(.3, d, .25)
    colour[floor] *= (1 - .28 * rib + .04 * grain)[floor][:, None]
    height[floor], rough[floor] = (-.08 * rib)[floor], (.66 + .12 * rib)[floor]
    # slats of the two intakes
    grille = (name == "Bay0E0F12") & (part == "Body") & (x > 200)
    d = honeycomb(y, z * 1.5, 3.2)
    rib = 1 - step(.34, d, .2)
    colour[grille] = (np.array([.0020, .0020, .0023]) + rib[..., None] * [.013, .014, .016])[grille]
    rough[grille], height[grille] = (.85 - .35 * rib)[grille], (.5 * rib)[grille]
    # mirror glass
    glass = (name == "Bay9EAAB6") & np.char.startswith(part, "Front")
    rough[glass] = .07

    # lamps
    lamp = np.char.startswith(name, "Lamp")
    rows = lambda c, pitch, deep: deep * (.5 + .5 * np.cos(2 * np.pi * c / pitch))
    m = name == "LampHouse"
    height[m] = rows(z, 1.1, .07)[m]
    m = np.isin(name, ["LampTail", "LampBrake", "LampReverse"])
    height[m] = (rows(z, 1.0, .05) + rows(np.where(abs(s.n[..., 1]) > .7, x, y), 1.0, .03))[m]
    m = name == "LampRun"
    height[m] = rows(y, .8, .04)[m]

    # wheels, in the coordinates of their own axle
    for w in ("Roda_DE", "Roda_TE"):
        here = part == w
        if not here.any():
            continue
        q = s.p - pivot[w]
        r, turn, wide = np.hypot(q[..., 0], q[..., 2]), np.arctan2(q[..., 2], q[..., 0]), q[..., 1]
        R, side = pivot[w][2], s.n[..., 1]
        rubber = here & (name == "rubber")
        road = rubber & (r > R - 1.4)
        t = (wide + 9.6) / 19.2
        groove = np.zeros(shape)
        for c in (.24, .41, .59, .76):
            groove = np.maximum(groove, 1 - step(.38, abs(wide + 9.6 - c * 19.2), .3))
        blocks = turn * 52 / (2 * np.pi) + 1.6 * abs(t - .5)
        cut = (1 - step(.06, abs(blocks % 1 - .5), .05)) * ((t < .22) | (t > .78) | (abs(t - .5) < .07))
        dark = np.maximum(groove, cut)
        height[road], colour[road] = (-.5 * dark)[road], (np.array([.017, .017, .018]) * (1 - .8 * dark)[..., None])[road]
        wall = rubber & ~road & (side < 0)
        v = r - 20.4
        band = 1 - step(.12, abs(v - 1.4), .15) + (1 - step(.12, abs(v - 9.6), .15))
        ribs = ((v > 9.9) & (v < 11.4)) * (.5 + .5 * np.sign(np.sin(turn * 110)))
        height[wall], rough[wall] = (.16 * band + .07 * ribs)[wall], (.76 - .18 * band - .08 * ribs)[wall]
        # rolled steel: faint rings of the press, dust round the holes
        steel = here & (name == "aluminium")
        near = abs((turn + np.pi / 2) * HOLES / (2 * np.pi) % 1 - .5) * 2 * np.pi * np.maximum(r, 1) / HOLES
        far = np.hypot(np.pi * np.maximum(r, 1) / HOLES - near, r - 14.5)
        dust = np.exp(-(np.maximum(far - 1.55, 0) / .7) ** 2) * (r > 12) * (r < 17)
        colour[steel] *= (1 + .035 * np.sin(r * 5) - .35 * dust)[steel][:, None]
        rough[steel] = (.36 + .04 * np.sin(r * 5) + .15 * dust)[steel]
    return dict(colour=colour, rough=rough, metal=metal, lacquer=lacquer, height=height, paint=paint.astype(float), lamp=lamp)
