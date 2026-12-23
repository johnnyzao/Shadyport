"""What is drawn on the pickup's own atlas: colour, relief, roughness, metal and lacquer of every piece, in car centimetres."""
import numpy as np

from raster import boxed, honeycomb, step

LINEAR = lambda h: np.array([((int(h[i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)])
NAMED = dict(paint=(.932277, .827726, .666117), ruby=(.425905, .044553, .051122), aluminium=(.35, .37, .40), disc=(.16, .165, .175), rubber=(.013, .013, .014), Pillar=LINEAR("242932"),
             LampHouse=(.013, .015, .019), LampRim=(.50, .51, .54), LampRun=(.66, .68, .72), LampHead=(.50, .53, .60), LampTail=(.46, .010, .010),
             LampDark=(.05, .004, .004), LampBrake=(.52, .016, .010), LampReverse=(.66, .66, .68), LampWhite=(.66, .66, .68), LampAmber=(.62, .19, .025))
# roughness, metal and lacquer of the finishes in Assets/Vehicles/Surface, by number
FINISH = {0: (.5, 0, 0), 1: (.38, 0, 1), 2: (.86, 0, 0), 3: (.48, 0, 0), 4: (.72, 0, 0), 5: (.34, .85, 0), 6: (.24, 0, 1), 7: (.92, 0, 0), 8: (.8, 0, 0), 9: (.3, 0, 1)}
OWN = dict(rubber=(.78, 0, 0), disc=(.34, 1, 0), Bay24262A=(.42, .7, 0), Bay17181B=(.5, .5, 0), LampHouse=(.38, 0, 0), LampRim=(.22, 1, 0), LampRun=(.3, 0, 0),
           LampHead=(.08, 0, 0), LampTail=(.2, 0, 1), LampDark=(.3, 0, 0), LampBrake=(.22, 0, 0), LampReverse=(.25, 0, 0), LampWhite=(.25, 0, 0), LampAmber=(.2, 0, 1), onyx=(.62, 0, 0))


def draw(s, slot, first, finish, part, pivot):
    """s: the sheet. slot, first (its slot before it became part of the steering wheel), finish, part: one value per texel."""
    shape = s.face.shape
    colour, rough, metal, lacquer, height = np.zeros((*shape, 3)), np.zeros(shape), np.zeros(shape), np.zeros(shape), np.zeros(shape)
    name = np.where(slot == "Bay272A30", first, slot)
    wheel = np.char.startswith(part, "Roda_")
    for k in np.unique(name[s.own]):
        k = str(k)
        m = name == k
        colour[m] = NAMED[k] if k in NAMED else LINEAR(k[3:]) if k.startswith("Bay") else (.0065, .0072, .0085)
        for f in np.unique(finish[m]):
            rough[m & (finish == f)], metal[m & (finish == f)], lacquer[m & (finish == f)] = OWN[k] if k in OWN else FINISH[int(f)]
    # nuts and caliper are drawn with the wheels and bring no finish
    m = wheel & np.isin(name, ["Bay3A3E44", "Bay6A6E74"])
    rough[m], metal[m], lacquer[m] = .4, .6, 0
    x, y, z = np.moveaxis(s.p, -1, 0)
    a, b = boxed(s.p, s.n)
    nx, ny, nz = np.moveaxis(s.n, -1, 0)
    paint = slot == "paint"
    rng = np.random.default_rng(7)
    grain = rng.normal(0, 1, shape)
    body = part == "Body"

    # sprayed liner of the bed: small bumps, paler where the load rubs on the ribs
    liner = np.isin(name, ["Bay17191C", "Bay292C31", "Bay3A3E44", "Bay1D1F23"]) & ~wheel & ((x < -80) | (part == "Boot"))
    colour[liner] *= (1 + .09 * grain)[liner][:, None]
    height[liner] = (.035 * grain)[liner]
    rough[liner] = .74
    worn = liner & (nz > .9) & (z < 100) & (x > -285)
    colour[worn] *= (1.12 + .10 * np.sin(y * .31) * np.sin(x * .043 + y))[worn][:, None]
    # side step: a tread of short bars on top
    tread = (name == "Bay1D1F23") & body & (x > -80) & (nz > .7) & (abs(y) > 90)
    bars = (1 - step(.32, abs((x / 3.2) % 1 - .5) * 2, .14)) * (abs((abs(y) - 97.5)) < 5.4)
    height[tread], colour[tread] = (.28 * bars)[tread], (colour * (1 + .8 * bars)[..., None])[tread]
    # mesh behind the bars of the grille and in the scoop
    grille = (name == "Bay0E0F12") & (x > 180) & ((nx > .45) | (nz > .75))
    d = honeycomb(np.where(nz > .75, x, y), np.where(nz > .75, y, z), 2.4)
    rib = 1 - step(.3, d, .2)
    colour[grille] = (np.array([.0022, .0023, .0026]) + rib[..., None] * [.014, .015, .017])[grille]
    rough[grille], height[grille] = (.85 - .4 * rib)[grille], (.4 * rib)[grille]
    # number plate without letters: a dark line round it
    plate = (name == "BayD8DFE4") & (x < -290) & (nx < -.7)
    line = plate & ((abs(y) > 25.1) | (z > 80.5) | (z < 72.3)) & ~((abs(y) > 25.6) | (z > 81.) | (z < 71.8))
    colour[line] = .03
    # leather and cloth of the cabin
    cloth = np.isin(name, ["Bay414D59", "Bay252D38"]) & ~np.char.startswith(part, "Bay.")
    colour[cloth] *= (1 + .10 * grain)[cloth][:, None]
    seat = (name == "Bay414D59") & body
    along = np.where(abs(nz) > .7, x, z)
    stitch = abs((y + 300) % 7 - 3.5)
    height[seat] = (-.3 * np.exp(-(stitch / .5) ** 2))[seat]
    colour[seat] *= (1 - .45 * np.exp(-(stitch / .3) ** 2) * (np.sin(along * 5) > -.5))[seat][:, None]

    # lamps
    lamp = np.char.startswith(name, "Lamp")
    rows = lambda c, pitch, deep: deep * (.5 + .5 * np.cos(2 * np.pi * c / pitch))
    round_ = np.where(abs(nx) > abs(ny), y, x)  # along the lamp, also past the corner
    m = name == "LampHouse"
    height[m] = rows(z, 1.1, .08)[m]
    m = np.isin(name, ["LampRun", "LampReverse", "LampWhite"])
    height[m] = rows(round_, .8, .05)[m]
    m = np.isin(name, ["LampBrake", "LampAmber"])
    height[m] = (rows(round_, 1., .05) + rows(z, 1., .05))[m]
    m = name == "LampTail"  # fine prisms, with a brighter line that follows the outline
    height[m] = rows(z, .9, .05)[m]
    colour[m] *= (.72 + .4 * (rows(z, 5.2, 1.) > .5))[m][:, None]
    m = name == "LampHead"
    colour[m] *= (.6 + .5 * np.cos(np.pi * (round_ % 1.6) / 1.6) ** 2)[m][:, None]
    height[m] = rows(round_, 1.6, .06)[m]

    # wheels, in the coordinates of their own axle
    for w, centre in (("Roda_DE", np.radians(155)), ("Roda_TE", np.radians(25))):
        here = part == w
        if not here.any():
            continue
        q = s.p - pivot[w]
        r, turn, wide = np.hypot(q[..., 0], q[..., 2]), np.arctan2(q[..., 2], q[..., 0]), q[..., 1]
        side = s.n[..., 1]
        rubber = here & (name == "rubber")
        road = rubber & (r > 40.4)
        t = (wide + 13.75) / 27.5
        # all-terrain tread: three wavy grooves, blocks between them and lugs that run over the shoulder
        wave = .5 * np.sign(np.sin(turn * 36)) * .7
        groove = np.zeros(shape)
        for c in (-5.2, 0, 5.2):
            groove = np.maximum(groove, 1 - step(.55, abs(wide - c - wave), .35))
        lane = np.floor((wide - wave + 5.2) / 5.2)
        blocks = (turn * 36 / (2 * np.pi) + lane * .5 + .05 * wide) % 1
        cut = 1 - step(.07, abs(blocks - .5), .05)
        dark = np.maximum(groove, cut)
        height[road], colour[road] = (-.7 * dark)[road], (np.array([.017, .017, .018]) * (1 - .8 * dark)[..., None])[road]
        wall = rubber & ~road & (side < 0)
        band = 1 - step(.14, abs(r - 27.4), .15) + (1 - step(.14, abs(r - 34.6), .15))
        lugs = (r > 36.2) * (1 - step(.1, abs((turn * 36 / (2 * np.pi)) % 1 - .5), .05))
        ribs = ((r > 28.4) & (r < 29.4)) * (.5 + .5 * np.sign(np.sin(turn * 110)))
        height[wall], rough[wall] = (.16 * band + .06 * ribs - .4 * lugs)[wall], (.76 - .18 * band - .1 * ribs)[wall]
        colour[wall] *= (1 - .55 * lugs)[wall][:, None]
        disc = here & (name == "disc") & (side < -.5)
        rough[disc] = (.34 + .10 * np.sin(r * 9))[disc]
        colour[disc] *= (.85 + .2 * np.sin(r * 5.3))[disc][:, None]
        cal = here & (name == "Bay3A3E44") & (side < -.6)
        far = np.minimum.reduce([np.hypot(((turn - centre - c + np.pi) % (2 * np.pi) - np.pi) * r, r - 15.2) for c in (-.24, .24)])
        bolt = 1 - step(1., far, .2)
        height[cal], colour[cal] = (.3 * bolt)[cal], (colour * (1 - .5 * bolt)[..., None])[cal]
    return dict(colour=colour, rough=rough, metal=metal, lacquer=lacquer, height=height, paint=paint.astype(float), lamp=lamp)
