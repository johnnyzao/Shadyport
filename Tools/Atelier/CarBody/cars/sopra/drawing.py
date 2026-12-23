"""What is drawn on the Sopra's own atlas: colour, relief, roughness, metal and lacquer of every piece, in car centimetres."""
import numpy as np

import lamps
from raster import boxed, step

LINEAR = lambda h: np.array([((int(h[i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)])
RED, AMBER = (.40, .010, .010), (.60, .135, .012)
NAMED = dict(paint=(.932277, .827726, .666117), Bay66696D=(.20, .205, .215), ruby=RED, amber=AMBER, aluminium=(.35, .37, .40), disc=(.42, .43, .45), rubber=(.013, .013, .014),
             LampHouse=(.030, .036, .044), LampRim=(.62, .63, .66), LampRing=(.045, .050, .058), LampDark=(.014, .015, .018), LampRun=(.60, .62, .65), LampHead=(.42, .46, .52),
             LampTail=RED, LampBrake=RED, LampReverse=(.56, .57, .59), LampAmber=AMBER, LampRed=RED)
# roughness, metal and lacquer of the finishes in Assets/Vehicles/Surface, by number
FINISH = {0: (.5, 0, 0), 1: (.38, 0, 1), 2: (.86, 0, 0), 3: (.48, 0, 0), 4: (.72, 0, 0), 5: (.34, .85, 0), 6: (.24, 0, 1), 7: (.92, 0, 0), 8: (.8, 0, 0), 9: (.3, 0, 1)}
OWN = dict(rubber=(.78, 0, 0), disc=(.26, 1, 0), Bay66696D=(.32, .7, 0), Bay3C3F43=(.34, .7, 0), Bay292D35=(.42, .5, 0), onyx=(.62, 0, 0), ruby=(.2, 0, 1),
           LampHouse=(.3, 0, 0), LampRim=(.16, 1, 0), LampRing=(.24, .6, 0), LampDark=(.18, 0, 0), LampRun=(.25, 0, 0), LampHead=(.07, 0, 0), LampTail=(.18, 0, 1), LampBrake=(.18, 0, 1),
           LampReverse=(.2, 0, 1), LampAmber=(.2, 0, 1), LampRed=(.2, 0, 1))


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
    grain = np.random.default_rng(7).normal(0, 1, shape)
    wheel = np.char.startswith(part, "Roda_")
    cabin = (part == "Body") | np.char.startswith(part, "Front")

    # suede and leather, pleated across the seat centres
    cloth = np.isin(name, ["Bay414D59", "Bay252D38"]) & cabin
    colour[cloth] *= (1 + .10 * grain)[cloth][:, None]
    seat = (name == "Bay414D59") & (part == "Body")
    along = np.where(abs(s.n[..., 2]) > .7, x, z)
    line = abs((along + 200) % 5.2 - 2.6)
    height[seat] = (-.35 * np.exp(-(line / .5) ** 2))[seat]
    colour[seat] *= (1 - .5 * np.exp(-(line / .32) ** 2))[seat][:, None]
    # mirror glass on the doors
    glass = (name == "Bay9EAAB6") & np.char.startswith(part, "Front") & (z > 84)
    colour[glass], rough[glass], metal[glass] = (.55, .57, .60), .05, 1
    # intercooler: folded fins between the bright tubes
    cooler = (name == "Bay33383F") & (part == "Body")
    fold = abs((y * 1.25 + abs((z * 1.3) % 2 - 1) * .8) % 1 - .5) * 2
    colour[cooler] = (np.array([.10, .105, .115]) * (.18 + .82 * fold)[..., None])[cooler]
    height[cooler], rough[cooler] = (.25 * fold)[cooler], .45
    # the number plate is blank, with a pressed edge
    plate = (name == "BayD8DFE4") & (x < -210)
    edge = np.minimum(17 - abs(y), 5.9 - abs(z - 58))
    ridge = np.exp(-((edge - .9) / .22) ** 2)
    height[plate], colour[plate] = (.12 * ridge)[plate], (colour * (1 - .35 * ridge)[..., None])[plate]

    # lamps
    lamp = np.char.startswith(name, "Lamp")
    rows = lambda c, pitch, deep: deep * (.5 + .5 * np.cos(2 * np.pi * c / pitch))
    front, back = lamp & (x > 180), lamp & (x < -195)
    m = front & (name == "LampHouse")
    colour[m] = (.075, .085, .10)
    height[m] = rows(y + .25 * x, 2.2, .1)[m]
    m = np.isin(name, ["LampRun", "LampAmber"]) & front & (z < 48)  # the lamp over the duct: upright ribs
    height[m] = rows(y, .75, .06)[m]
    colour[m] *= (.72 + .28 * np.cos(2 * np.pi * y / .75))[m][:, None]
    m = lamp & (np.isin(name, ["LampAmber", "LampRed"])) & (abs(y) > 80)  # the markers on the corners
    height[m] = rows(x, .7, .05)[m]
    m = (name == "ruby") | (name == "LampBrake") & (part == "Boot")
    height[m] = rows(y, .9, .05)[m]
    # rings of the round lenses, about their own middles
    for px, py, r, lens, kind in lamps.FRONT:
        m = front & (z > 48) & (name == kind) & (abs(y - py) < r)
        if m.any():
            far = np.linalg.norm(s.p - s.p[m].mean(0), axis=2)
            colour[m] *= (.62 + .5 * np.cos(far * (2.6 if kind == "LampHead" else 5.)) ** 2)[m][:, None]
    for py, r, kind in lamps.REAR:
        m = back & np.isin(name, ["LampTail", "LampBrake"] if kind == "LampTail" else [kind]) & (np.hypot(y - py, z - lamps.HEIGHT) < r + .3)
        far = np.hypot(y - py, z - lamps.HEIGHT)
        height[m] = rows(far, .72, .07)[m]
        colour[m] *= (.80 + .20 * np.cos(2 * np.pi * far / .72))[m][:, None]
        # a dark line between the ring and the middle, as in the real lens
        colour[m] *= (1 - .55 * np.exp(-((far - r * .53) / .16) ** 2))[m][:, None]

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
        blocks = turn * 40 / (2 * np.pi) + 2.2 * abs(t - .5)
        cut = (1 - step(.055, abs(blocks % 1 - .5), .05)) * ((t < .25) | (t > .75) | (abs(t - .5) < .06))
        dark = np.maximum(groove, cut)
        height[road], colour[road] = (-.5 * dark)[road], (np.array([.017, .017, .018]) * (1 - .8 * dark)[..., None])[road]
        wall = rubber & ~road & (side < 0)
        v = r - r[wall].min()
        band = 1 - step(.12, abs(v - 1.2), .15) + (1 - step(.12, abs(v - 5.), .15))
        ribs = ((v > 1.9) & (v < 2.7)) * (.5 + .5 * np.sign(np.sin(turn * 90)))
        height[wall], rough[wall] = (.16 * band + .07 * ribs)[wall], (.74 - .2 * band - .1 * ribs)[wall]
        disc = here & (name == "disc") & (r > 9.6)
        lane, slotted = (r - 10.4) / 2., turn * 24 / (2 * np.pi)
        near = np.hypot((lane % 1 - .5) * 2., ((slotted + .33 * np.floor(lane)) % 1 - .5) * 2 * np.pi * np.maximum(r, 1) / 24)
        hole = 1 - step(.32, near, .2)
        colour[disc] *= (1 - .93 * hole)[disc][:, None]
        height[disc], rough[disc] = (-.4 * hole)[disc], (.27 + .08 * np.sin(r * 9) + .5 * hole)[disc]
        cap = here & (name == "Bay66696D") & (r < 3.5) & (side < -.8)
        height[cap] = (-.12 * np.exp(-((r - 2.6) / .15) ** 2))[cap]
    return dict(colour=colour, rough=rough, metal=metal, lacquer=lacquer, height=height, paint=paint.astype(float), lamp=lamp)
