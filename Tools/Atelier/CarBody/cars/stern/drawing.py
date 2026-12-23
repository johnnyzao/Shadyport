"""What is drawn on the Stern's own atlas: colour, relief, roughness, metal and lacquer of every piece, in car centimetres."""
import numpy as np

from raster import step

LINEAR = lambda h: np.array([((int(h[i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)])
NAMED = dict(paint=(.932277, .827726, .666117), LampRuby=(.425905, .044553, .051122), aluminium=(.35, .37, .40), rim=(.35, .37, .40), disc=(.42, .43, .45), rubber=(.013, .013, .014),
             LampHouse=(.012, .012, .014), LampRim=(.62, .63, .66), LampRun=(.62, .64, .68), LampHead=(.45, .48, .55), LampTail=(.42, .008, .008),
             LampDark=(.13, .007, .008), LampBrake=(.48, .012, .008), LampReverse=(.62, .62, .64))
# roughness, metal and lacquer of the finishes in Assets/Vehicles/Surface, by number
FINISH = {0: (.5, 0, 0), 1: (.38, 0, 1), 2: (.86, 0, 0), 3: (.48, 0, 0), 4: (.72, 0, 0), 5: (.34, .85, 0), 6: (.24, 0, 1), 7: (.92, 0, 0), 8: (.8, 0, 0), 9: (.3, 0, 1)}
OWN = dict(rubber=(.78, 0, 0), disc=(.26, 1, 0), rim=(.24, .9, 0), aluminium=(.2, 1, 0), LampHouse=(.4, 0, 0), LampRim=(.2, 1, 0), LampRun=(.3, 0, 0),
           LampHead=(.08, 0, 0), LampTail=(.22, 0, 0), LampDark=(.42, 0, 0), LampBrake=(.22, 0, 0), LampReverse=(.25, 0, 0), LampRuby=(.24, 0, 0), onyx=(.62, 0, 0))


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
    paint = slot == "paint"
    grain = np.random.default_rng(7).normal(0, 1, shape)
    wheel = np.char.startswith(part, "Roda_")

    # leather with a soft grain, suede with diamond seams on the seats
    cloth = np.isin(name, ["Bay414D59", "Bay252D38"]) & ~wheel & ~np.char.startswith(part, "Bay.")
    colour[cloth] *= (1 + .08 * grain)[cloth][:, None]
    seat = (name == "Bay414D59") & (part == "Body") & (z > 34)
    along = np.where(abs(s.n[..., 2]) > .7, x, z)
    line = np.minimum(abs((y + along * .8 + 200) % 6 - 3), abs((y - along * .8 + 200) % 6 - 3))
    height[seat] = (-.35 * np.exp(-(line / .55) ** 2))[seat]
    colour[seat] *= (1 - .55 * np.exp(-(line / .35) ** 2))[seat][:, None]
    # small bright studs in rows behind the bars of the grille, a mesh of slats in the lower mouth and the side inlets
    plate = (abs(y) < 24.2) & (x > 255)
    back = (name == "Bay131920") & (part == "Body") & (abs(s.n[..., 0]) > .45) & (x > 226) & ~plate
    grille = back & (z > 40.5)
    v = (z - .0004 * y * y - 43.75) / 2.95
    u = y / 2.4 + .5 * (np.floor(v) % 2)
    stud = 1 - step(.52, np.hypot((u % 1 - .5) * 2.4, (v % 1 - .5) * 2.95), .16)
    colour[grille] = (np.array([.0030, .0032, .0036]) + stud[..., None] * [.24, .25, .27])[grille]
    rough[grille], metal[grille], height[grille] = (.6 - .35 * stud)[grille], stud[grille], (.25 * stud)[grille]
    mouth = back & ~grille | (name == "Bay131920") & (part == "Body") & (x > 226) & (abs(y) > 60) & (z > 26) & (z < 47)
    slat = .5 + .5 * np.cos(2 * np.pi * z / 1.7)
    colour[mouth] = (np.array([.0026, .0026, .003]) + slat[..., None] * [.012, .013, .015])[mouth]
    height[mouth] = (.3 * slat)[mouth]
    # cooling ribs on the engine cover
    cover = np.char.startswith(part, "Bay.") & (name == "Bay252D38") & (s.n[..., 2] > .7)
    height[cover] = (.3 * step(.5, abs(y / 2.2 % 1 - .5) * 2, .3))[cover]

    # lamps
    lamp = np.char.startswith(name, "Lamp")
    rows = lambda c, pitch, deep: deep * (.5 + .5 * np.cos(2 * np.pi * c / pitch))
    m = name == "LampHouse"
    height[m] = rows(x * .55 + y, 1.15, .09)[m]
    m = np.isin(name, ["LampRun", "LampTail", "LampBrake", "LampReverse"])
    height[m] = rows(np.where(x > 0, x, y), .8, .05)[m]
    m = name == "LampHead"  # rings of each lens, round its own middle
    for low, high in ((0, 226), (226, 400)):
        k = m & (x > low) & (x <= high)
        if k.any():
            colour[k] *= (.65 + .5 * np.cos(np.linalg.norm(s.p - s.p[k].mean(0), axis=2) * 2.2) ** 2)[k][:, None]
    m = name == "LampDark"  # the fine prisms of a red lens
    height[m] = rows(np.where(abs(s.n[..., 1]) > .7, x, y), 1.1, .05)[m]
    m = name == "LampRuby"
    height[m] = rows(y, .7, .06)[m]

    # under the raised digits of the plates, the same drawn flat: the far levels lose pieces this thin
    m = name == "BayD8DFE4"
    ahead = np.where(x > 0, -1, 1)
    u, v = y * ahead, z - np.where(x > 0, 30.3, 75.3)  # u to the right of who reads the plate
    ink = (abs(u) < 2.2) & (abs(v - 3.9) < .6) | (abs(u + 16) < 2.8) & (v > 0) & (v < 7.8) & ~((abs(u + 16) < 1.4) & (v > 1.2) & (v < 6.6))
    for c in (-8, 8, 16):
        lean = c - 2.3 + 3.5 * v / 6.6  # left side of the leg
        ink |= (abs(u - c) < 2.8) & (v > 6.6) & (v < 7.8) | (u > lean) & (u < lean + 1.6) & (v > 0) & (v <= 6.6)
    ink &= m
    colour[ink] = LINEAR("131920")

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
        face_ = disc & (r > .36 * R * .72)
        turns = turn * 18 / (2 * np.pi) + r * .16  # curved wear grooves, no drilled holes
        groove = 1 - step(.10, abs(turns % 1 - .5), .06)
        colour[face_] *= (1 - .55 * groove)[face_][:, None]
        height[face_], rough[face_] = (-.18 * groove)[face_], (.27 + .06 * np.sin(r * 9) + .3 * groove)[face_]
        cal = here & (name == "Bay292D35") & (r > 11) & (r < 22) & (side < -.6)
        centre = np.pi if w == "Roda_DE" else 0
        far = np.minimum.reduce([np.hypot(((turn - centre - c + np.pi) % (2 * np.pi) - np.pi) * r, r - .49 * R) for c in (-.38, .38)])
        bolt = 1 - step(.9, far, .2)
        colour[cal] = (colour * (1 - bolt)[..., None] + bolt[..., None] * [.10, .10, .11])[cal]
        height[cal] = (.3 * bolt * (.6 + .4 * step(.45, far, .2)))[cal]
        nuts = np.hypot((turn * 5 / (2 * np.pi) % 1 - .5) * 2 * np.pi * np.maximum(r, 1) / 5, r - 4.9)
        hub = here & (name == "rim") & (r < 5.6) & (side < -.8)  # five wheel bolts round the cap
        sunk = 1 - step(.62, nuts, .15)
        colour[hub] *= (1 - .85 * sunk)[hub][:, None]
        height[hub] = (-.35 * sunk)[hub]
    return dict(colour=colour, rough=rough, metal=metal, lacquer=lacquer, height=height, paint=paint.astype(float), lamp=lamp)
