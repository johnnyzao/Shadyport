"""What is drawn on the Kouki's own atlas: colour, relief, roughness, metal and lacquer of every piece, in car centimetres."""
import numpy as np

from raster import honeycomb, step

LINEAR = lambda h: np.array([((int(h[i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)])
NAMED = dict(paint=(.932277, .827726, .666117), ruby=(.425905, .044553, .051122), amber=LINEAR("D9772B"), Pillar=LINEAR("242932"), aluminium=(.35, .37, .40), rim=(.35, .37, .40), disc=(.42, .43, .45), rubber=(.013, .013, .014),
             LampHouse=(.012, .012, .014), LampShell=(.46, .48, .52), LampRim=(.62, .63, .66), LampRun=(.66, .68, .70), LampHead=(.45, .48, .55), LampClear=(.55, .57, .60),
             LampTail=(.42, .008, .008), LampBrake=(.50, .012, .008), LampReverse=(.62, .62, .64), LampAmber=(.66, .16, .012), LampDark=(.02, .004, .004),
             WheelFace=(.52, .54, .57), WheelFlank=(.20, .22, .25), WheelLip=(.46, .48, .52), WheelBarrel=LINEAR("292D35"), WheelBack=(.007, .008, .010), WheelNut=(.011, .012, .016))
# roughness, metal and lacquer of the finishes in Assets/Vehicles/Surface, by number
FINISH = {0: (.5, 0, 0), 1: (.38, 0, 1), 2: (.86, 0, 0), 3: (.48, 0, 0), 4: (.72, 0, 0), 5: (.34, .85, 0), 6: (.24, 0, 1), 7: (.92, 0, 0), 8: (.8, 0, 0), 9: (.3, 0, 1)}
OWN = dict(rubber=(.78, 0, 0), disc=(.26, 1, 0), onyx=(.62, 0, 0), LampHouse=(.4, 0, 0), LampShell=(.24, .8, 0), LampRim=(.18, 1, 0), LampRun=(.2, 0, 0), LampHead=(.08, 0, 0), LampClear=(.12, 0, 1),
           LampTail=(.2, 0, 0), LampBrake=(.2, 0, 0), LampReverse=(.25, 0, 0), LampAmber=(.2, 0, 0), LampDark=(.35, 0, 0),
           WheelFace=(.26, .85, 0), WheelFlank=(.4, .8, 0), WheelLip=(.22, .9, 0), WheelBarrel=(.45, .8, 0), WheelBack=(.8, 0, 0), WheelNut=(.4, .6, 0))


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
    grain = np.random.default_rng(14).normal(0, 1, shape)
    body = part == "Body"

    # cloth and carpet
    cloth = np.isin(name, ["Bay414D59", "Bay1C2026"]) & np.isin(finish, [2, 7])
    colour[cloth] *= (1 + .12 * grain).clip(.6, 1.4)[cloth][:, None]
    seat = (name == "Bay414D59") & body & (x < 40)
    line = abs((z + .3 * x) % 6.5 - 3.25)  # flutes across the centre of the seats
    height[seat] = (-.3 * np.exp(-(line / .5) ** 2))[seat]
    colour[seat] *= (1 - .4 * np.exp(-(line / .4) ** 2))[seat][:, None]
    # mesh behind the two mouths, not on the number plate
    grille = (name == "Bay131920") & body & (x > 196) & (x < 222.4) & (abs(y) < 36) & (z > 26) & (z < 63) & (abs(s.n[..., 0]) > .45)
    rib = 1 - step(.22, honeycomb(y, z * 1.3, 2.2), .16)
    colour[grille] = (np.array([.0022, .0022, .0025]) + rib[..., None] * [.017, .018, .020])[grille]
    rough[grille], height[grille] = (.85 - .4 * rib)[grille], (.3 * rib)[grille]
    # raised rim of the blank number plates
    plate = (name == "BayD8DFE4") & body & (abs(y) < 16.6) & (abs(s.n[..., 0]) > .8) & ((x > 220) | (x < -205) & (z < 55))
    middle = np.where(x > 0, 41, 42.4)
    edge = np.minimum(16.5 - abs(y), 7.9 - abs(z - middle))
    height[plate] = (.12 * (1 - step(.55, abs(edge - .1), .2)))[plate]

    # lamps
    lamp = np.char.startswith(name, "Lamp")
    along = np.where(abs(s.n[..., 0]) > abs(s.n[..., 1]), y, x)
    rows = lambda c, pitch, deep: deep * (.5 + .5 * np.cos(2 * np.pi * c / pitch))
    m = (name == "LampShell") & (abs(y) < 53)
    height[m] = rows(y, 1.6, .14)[m]  # fluted reflector of the inner room
    m = np.isin(name, ["LampTail", "LampBrake", "LampAmber", "LampReverse"])
    height[m] = (rows(along, .9, .05) + rows(z, .9, .05))[m]
    m = (name == "LampRun") | (name == "LampClear")
    height[m] = rows(along, .8, .05)[m]
    m = (name == "BayD8DFE4") & body & (x > 188) & (x < 214) & (z < 40)  # clear lamp in the bumper
    height[m], rough[m] = rows(along, 1.1, .06)[m], .14
    m = (name == "LampBrake") & (part == "Boot")
    height[m], rough[m] = rows(y, .9, .05)[m], .2
    m = name == "LampHead"
    d = np.linalg.norm(s.p - s.p[m].mean(0), axis=2)
    colour[m] *= (.65 + .5 * np.cos(d * 1.9) ** 2)[m][:, None]

    # wheels, in the coordinates of their own axle
    for w in ("Roda_DE", "Roda_TE"):
        here = part == w
        q = s.p - pivot[w]
        r, turn, wide = np.hypot(q[..., 0], q[..., 2]), np.arctan2(q[..., 2], q[..., 0]), q[..., 1]
        side = s.n[..., 1]
        rubber = here & (name == "rubber")
        road = rubber & (r > 30.6)
        t = (wide + 10.25) / 20.5
        groove = np.zeros(shape)
        for c in (.27, .42, .58, .73):
            groove = np.maximum(groove, 1 - step(.32, abs(wide - (c - .5) * 20.5), .3))
        blocks = turn * 40 / (2 * np.pi) + 2.2 * abs(t - .5)
        cut = (1 - step(.055, abs(blocks % 1 - .5), .05)) * ((t < .25) | (t > .75) | (abs(t - .5) < .06))
        dark = np.maximum(groove, cut)
        height[road], colour[road] = (-.5 * dark)[road], (np.array([.017, .017, .018]) * (1 - .8 * dark)[..., None])[road]
        wall = rubber & ~road & (side < 0)
        band = (1 - step(.12, abs(r - 22.6), .15)) + (1 - step(.12, abs(r - 28.4), .15))
        ribs = ((r > 23.4) & (r < 24.2)) * (.5 + .5 * np.sign(np.sin(turn * 90)))
        height[wall], rough[wall] = (.16 * band + .07 * ribs)[wall], (.74 - .2 * band - .1 * ribs)[wall]
        disc = here & (name == "disc")
        rough[disc] = (.27 + .07 * np.sin(r * 9))[disc]
        colour[disc] *= (1 - .55 * (1 - step(7.4, r, .6)))[disc][:, None]
    return dict(colour=colour, rough=rough, metal=metal, lacquer=lacquer, height=height, paint=(slot == "paint").astype(float), lamp=lamp)
