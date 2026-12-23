"""What is drawn on the Auroch's own atlas: colour, relief, roughness, metal and lacquer of every piece, in car centimetres."""
import numpy as np

from raster import boxed, honeycomb, step

LINEAR = lambda h: np.array([((int(h[i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)])
NAMED = dict(paint=(.932277, .827726, .666117), ruby=(.425905, .044553, .051122), aluminium=(.35, .37, .40), rim=(.35, .37, .40), disc=(.17, .175, .185), rubber=(.013, .013, .014),
             LampHouse=(.012, .012, .014), LampRim=(.30, .31, .33), LampRun=(.62, .64, .68), LampHead=(.45, .48, .55), LampTail=(.42, .008, .008),
             LampDark=(.012, .003, .003), LampBrake=(.40, .010, .008), LampReverse=(.50, .50, .52))
# roughness, metal and lacquer of the finishes in Assets/Vehicles/Surface, by number
FINISH = {0: (.5, 0, 0), 1: (.38, 0, 1), 2: (.86, 0, 0), 3: (.48, 0, 0), 4: (.72, 0, 0), 5: (.34, .85, 0), 6: (.24, 0, 1), 7: (.92, 0, 0), 8: (.8, 0, 0), 9: (.3, 0, 1)}
OWN = dict(rubber=(.78, 0, 0), disc=(.30, 1, 0), rim=(.32, .85, 0), onyx=(.62, 0, 0), LampHouse=(.4, 0, 0), LampRim=(.24, 1, 0), LampRun=(.3, 0, 0),
           LampHead=(.08, 0, 0), LampTail=(.22, 0, 0), LampDark=(.42, 0, 0), LampBrake=(.22, 0, 1), LampReverse=(.25, 0, 0))
WHEEL = dict(Bay292D35=(.42, .8, 0), Bay30333A=(.55, .6, 0), Bay414D59=(.3, .85, 0))
HEADS = ((217.5, -67.5, 93.2), (222.8, -59., 92.))


def draw(s, slot, first, finish, part, pivot):
    """s: the sheet. slot, first (unused: no slot changes its name here), finish, part: one value per texel."""
    shape = s.face.shape
    colour, rough, metal, lacquer, height = np.zeros((*shape, 3)), np.zeros(shape), np.zeros(shape), np.zeros(shape), np.zeros(shape)
    name, wheel = slot, np.char.startswith(part, "Roda_")
    for k in np.unique(name[s.own]):
        k = str(k)
        m = name == k
        colour[m] = NAMED[k] if k in NAMED else LINEAR(k[3:]) if k.startswith("Bay") else (.0065, .0072, .0085)
        for f in np.unique(finish[m]):
            rough[m & (finish == f)], metal[m & (finish == f)], lacquer[m & (finish == f)] = OWN[k] if k in OWN else FINISH[int(f)]
        if k in WHEEL:
            rough[m & wheel], metal[m & wheel], lacquer[m & wheel] = WHEEL[k]
    x, y, z = np.moveaxis(s.p, -1, 0)
    a, b = boxed(s.p, s.n)
    paint = slot == "paint"
    grain = np.random.default_rng(7).normal(0, 1, shape)

    # black plastic of the arches, sills and bumpers: a fine grain, no weave
    m = (name == "Bay121820") & ~wheel
    height[m], rough[m] = (.006 * grain)[m], (.54 + .03 * grain)[m]
    # soft cloth, leather and the lining
    m = np.isin(name, ["Bay414D59", "Bay252D38", "Bay242932"]) & ~wheel
    colour[m] *= (1 + .08 * grain)[m][:, None]
    # the seats are quilted across, with a stitch beside each fold
    seat = (name == "Bay414D59") & (part == "Body") & (x < 62) & (abs(y) < 72)
    along = np.where(abs(s.n[..., 2]) > .7, x, z)
    line = np.minimum(abs((y + along * .8 + 200) % 6 - 3), abs((y - along * .8 + 200) % 6 - 3))
    height[seat] = (-.35 * np.exp(-(line / .55) ** 2))[seat]
    colour[seat] *= (1 - .55 * np.exp(-(line / .35) ** 2))[seat][:, None]
    # mesh behind the mouth and over the diffuser, fine lines inside the side intakes
    grille = (name == "Bay131920") & (part == "Body") & (abs(s.n[..., 0]) > .4)
    d = honeycomb(y, z * 1.25, 2.8)
    rib = 1 - step(.32, d, .2)
    colour[grille] = (np.array([.0022, .0022, .0025]) + rib[..., None] * [.014, .015, .017])[grille]
    rough[grille], height[grille] = (.85 - .4 * rib)[grille], (.5 * rib)[grille]

    # lamps
    lamp = np.char.startswith(name, "Lamp")
    rows = lambda c, pitch, deep: deep * (.5 + .5 * np.cos(2 * np.pi * c / pitch))
    across = np.where(x > 0, y * .74 + x * .62, y)
    m = name == "LampHouse"
    height[m] = rows(across, 1.2, .08)[m]
    m = np.isin(name, ["LampRun", "LampTail", "LampBrake", "LampReverse"])
    height[m] = rows(across, .8, .05)[m]
    m = name == "LampHead"
    near = np.min([np.linalg.norm(s.p - h, axis=2) for h in HEADS], 0)
    colour[m] *= (.55 + .6 * np.cos(near * 2.) ** 2)[m][:, None]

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
        for c in (.24, .41, .59, .76):
            groove = np.maximum(groove, 1 - step(.38, abs(wide - (lo + c * (hi - lo))), .3))
        blocks = turn * 46 / (2 * np.pi) + 2. * abs(t - .5)
        cut = (1 - step(.055, abs(blocks % 1 - .5), .05)) * ((t < .22) | (t > .78) | (abs(t - .5) < .07))
        dark = np.maximum(groove, cut)
        height[road], colour[road] = (-.5 * dark)[road], (np.array([.017, .017, .018]) * (1 - .8 * dark)[..., None])[road]
        wall = rubber & ~road & (side < 0)
        v = r - r[wall].min()
        band = 1 - step(.12, abs(v - 1.4), .15) + (1 - step(.12, abs(v - 6.6), .15))
        ribs = ((v > 2.4) & (v < 3.4)) * (.5 + .5 * np.sign(np.sin(turn * 90)))
        height[wall], rough[wall] = (.16 * band + .07 * ribs)[wall], (.74 - .2 * band - .1 * ribs)[wall]
        disc = here & (name == "disc")
        lane, slotted = (r - 12.4) / 2.7, turn * 22 / (2 * np.pi)
        hole = np.hypot((lane % 1 - .5) * 2.7, ((slotted + .33 * np.floor(lane)) % 1 - .5) * 2 * np.pi * np.maximum(r, 1) / 22)
        face = disc & (r > 10.3)
        hole = (1 - step(.42, hole, .25)) * (r > 12.4) * (r < 20.5)
        colour[face] *= (1 - .9 * hole)[face][:, None]
        height[face], rough[face] = (-.4 * hole)[face], (.32 + .08 * np.sin(r * 9) + .5 * hole)[face]
        # five bolts in the hub plate, between the spokes
        hub = here & (name == "rim") & (r < 6.4) & (side < -.6)
        five = (turn - np.pi / 2) % (2 * np.pi / 5) - np.pi / 5
        far = np.hypot(five * r, r - 4.75)
        bolt = 1 - step(.72, far, .15)
        colour[hub] *= (1 - .75 * bolt)[hub][:, None]
        height[hub] = (-.25 * bolt + .2 * (1 - step(.42, far, .15)))[hub]
        cal = here & (name == "Bay292D35") & (side < -.6) & (r > 14) & (r < 25)
        centre = np.pi if w == "Roda_DE" else 0
        far = np.minimum.reduce([np.hypot(((turn - centre - c + np.pi) % (2 * np.pi) - np.pi) * r, r - 19.6) for c in (-.38, .38)])
        bolt = 1 - step(1.15, far, .2)
        colour[cal] = (colour * (1 - bolt)[..., None] + bolt[..., None] * [.10, .10, .11])[cal]
        height[cal] = (.35 * bolt * (.6 + .4 * step(.55, far, .2)))[cal]
    return dict(colour=colour, rough=rough, metal=metal, lacquer=lacquer, height=height, paint=paint.astype(float), lamp=lamp)
