"""What light.py, atlas.py and game_car.py need to know about the Lambo: loader fits, budgets and texture density."""
import numpy as np

import drawing
import lamps
import wheels

HINGED = [("Door-1", "Door1"), ("Hood",), ("Bay.Boot",), ("Roda_DE", "Roda_DD", "Roda_TE", "Roda_TD")]
COPIES = {"Door1": "Door-1", "Roda_DD": "Roda_DE", "Roda_TD": "Roda_TE"}  # drawn as the mirror image of
CABIN = ("Bay414D59", "Bay252D38", "BayB7252C", "Bay9EAAB6", "Bay95E6F5", "Bay242932", "Bay272A30")
LINING = ("Bay22262C", "Bay15181C", "Bay1C2026")
BEHIND = (*LINING, "Bay242932")  # sheets that lie against the back of the outside
OUTSIDE = ("paint", "Bay182037", "Bay121820", "onyx")
SINK = .6  # cm they stand back from it
BELT = 88  # cm: above it all of the inside stays, or the sky shows through the roof from below
STEERING = "Bay272A30"
# steering wheel in the full file: slot, first and last face
WHEEL = {"onyx": (1851, 2199), "Bay252D38": (644, 680), "BayB7252C": (272, 284), "Bay9EAAB6": (12, 48), "Bay95E6F5": (180, 204)}
INSERT = {"Bay414D59": (0, 144), "Bay252D38": (0, 528), "BayB7252C": (0, 224), "onyx": (1683, 1755)}


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def seat(p, whole):
    """The bucket seat made room for the driver when the file was loaded. Now the file holds the final place."""
    x, y, z = p[..., 0].copy(), p[..., 1].copy(), p[..., 2].copy()
    w = np.ones(x.shape)
    if not whole:
        w = smooth(14, 22, z) * (1 - smooth(103, 107, z)) * smooth(12, 20, abs(y)) * (1 - smooth(51, 59, abs(y))) * smooth(-60, -41, x) * (1 - smooth(24, 39, x))
        w = np.where(x > 12, w * (1 - smooth(38, 50, z)), w)
        w = np.where((abs(y) <= 12) | (abs(y) >= 59) | (x <= -60) | (x >= 39), 0, w)
    cushion, front = 1 - smooth(31, 82, z), smooth(2, 31, x)
    q = p.copy()
    q[..., 0] -= w * (4 + 10 * cushion) * (1 - .7 * front)
    q[..., 1] -= np.sign(y) * 3 * w
    q[..., 2] -= w * cushion * (11.2 + (8 - 11.2) * front)
    return q


def fit(part, slot, p, pivot):
    """Corners in part space as the loader used to place them, and which faces belong to the steering wheel."""
    k = np.arange(len(p))
    turns = np.zeros(len(p), bool)
    if part == "Body":
        if slot in WHEEL:
            turns = (k >= WHEEL[slot][0]) & (k < WHEEL[slot][1])
        a, b = INSERT.get(slot, (0, 0))
        insert = (k >= a) & (k < b) & ~turns
        p = np.where(insert[:, None, None], seat(p, True), p)
        if slot == "Bay242932":
            p = seat(p, False)
    if part in ("Door-1", "Door1"):  # the padded insert made room for the sleeve: both doors are one drawing
        side = 1 if part == "Door-1" else -1
        p = p.copy()
        p[..., 1] -= side * 6 * smooth(19, 34, side * p[..., 1]) * (1 - smooth(5, 12, p[..., 2]))
    return p, turns


def steady(m, slots, parts):
    """The ledge of the sill is a fan of long faces with twisted normals. Under lacquer one of them flashed like a white patch: it gets one normal."""
    p = m["p"]
    # the shelf behind the lip over the plate touched the skin, and its edge drew a dark line there
    shelf = (m["slot"] == slots.index("Bay22262C"))[:, None] & (p[..., 0] > 212) & (abs(p[..., 1]) < 48) & (p[..., 2] > 36.4) & (p[..., 2] < 39.8)
    p[..., 0] -= .6 * shelf
    f = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    f /= np.maximum(np.linalg.norm(f, axis=1, keepdims=True), 1e-9)
    ledge = (m["slot"] == slots.index("Bay121820")) & (m["part"] == parts.index("Body")) & (abs(p[..., 1]).min(1) > 78) & (abs(p[..., 0]).max(1) < 90) & (p[..., 2].max(1) < 20) & (f[:, 2] > .55)
    for side in (-1, 1):
        k = ledge & (np.sign(p[..., 1].mean(1)) == side)
        area = np.linalg.norm(np.cross(p[k, 2] - p[k, 0], p[k, 1] - p[k, 0]), axis=1)
        n = (f[k] * area[:, None]).sum(0)
        m["n"][k] = n / np.linalg.norm(n)
    return int(ledge.sum())


def budget(part, slot):
    """Group, share of the faces kept in LOD0, error in cm, whether its border may not move, and the angle of its creases (None keeps the drawn normals)."""
    if part.startswith("Roda_"):
        return "tyre" if slot == "rubber" else "rim", 1, 0, True, None
    if slot.startswith("Lamp"):
        return "lamp", 1, 0, True, None
    if slot in ("window", "glass"):
        return "pane", .5, .1, True, None
    if slot == STEERING:
        return "steering", 1, 0, True, None
    if slot == "Bay192138":
        return "mirror", .4, .15, True, 40
    if slot == "Bay141920":
        return "wing", .45, .12, False, 40
    if slot in LINING:
        return "lining", .16, .4, False, 40  # its border shows through the windows
    if part.startswith("Bay.") and part != "Bay.Boot":
        return "engine", .7, .2, False, 30
    if slot in CABIN or slot == "onyx" and part == "Body":
        return "cabin", .25, .6, False, 40
    if slot not in ("paint", "Bay182037"):
        return "trim", .3, .35, True, None
    return "skin", .45, .12, True, None


SIZE = 2048  # pixels of the drawn atlas
# texels per centimetre against the average of the car
DENSITY = dict(lamp=2.2, rim=1.7, tyre=1.1, steering=1.5, skin=1., trim=1.1, mirror=1., wing=1., pane=.3, cabin=.8, engine=.6, lining=.22)
DOORS = ("Door-1", "Door1")
# level, share of the faces, error in cm, weight of the normals, visibility grid in cm (0 keeps the inside) and cells a face must win
LEVELS = [("LOD1", .42, .8, .3, 0, 0), ("LOD2", .16, 2.5, .8, 2, 4), ("LOD3", .06, 4., 1.2, 4, 3)]
STRETCH = 40  # weight of the texture, in cm for the whole atlas
