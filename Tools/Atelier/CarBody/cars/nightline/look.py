"""What light.py and game_car.py need to know about the Nightline: parts, budgets and texture density."""
import numpy as np

import drawing
import lamps
import wheels

HINGED = [("Front-1", "Front1"), ("Hood",), ("Boot",), ("Roda_DE", "Roda_DD", "Roda_TE", "Roda_TD")]
# drawn as the mirror image of. The struts of the bonnet move one by one, so each keeps its own faces
COPIES = {"Front1": "Front-1", "Roda_DD": "Roda_DE", "Roda_TD": "Roda_TE", "Bay.base1": "Bay.base-1", "Bay.rod1": "Bay.rod-1"}
DOORS = ("Front-1", "Front1")
KEEP_LAMPS = True  # the grooves of the round lamps are under a centimetre wide
FRAME = "Bay242934"  # lining round the glass, seen from inside through the other windows: it keeps its border
ARCH = "Bay131921"  # inner walls of the wheel wells: apart from the grille, which shares their colour
FURNITURE = "Bay242933"  # dash, posts and consoles: one colour with the lining in the full car, one step apart here
WHOLE = {"Bay414D59": "Bay414D5A", "BayB7252C": "BayB7252D", "Bay252D38": "Bay252D39"}  # vents, needles and headrests: small boxes that stay whole, a hair apart in colour
STAYS = (("Body", FRAME),)
FAR_STAYS = (("Body", "Bay131920"), ("Body", ARCH))  # the mesh behind the slats, and the wheel wells
FAR_SINK = 2  # the lining came through the flanks in the two far levels
CABIN = (*WHOLE.values(), "Bay414D59", "Bay252D38", "BayB7252C", "Bay9EAAB6", "Bay95E6F5", "Bay272A30", FURNITURE)
LINING = ("Bay242932", FRAME, ARCH, "Bay15181C", "Bay1C2026")
BEHIND = ("Bay242932",)  # sheets that lie against the back of the outside. The frames stay: moved back they showed the sky along the glass
OUTSIDE = ("paint", "Bay121820", "Bay131920", "onyx", "Bay27384C")
SINK = .6  # cm they stand back from it
BELT = 88  # cm: above it all of the inside stays
STEERING = "Bay272A30"


def fit(part, slot, p, pivot):
    """The loader moves nothing in this car, and its steering wheel has a slot of its own."""
    return p, np.zeros(len(p), bool)


def steady(m, slots, parts):
    """Part the furniture and the window frames from the lining, and lift the shut line of the bonnet out of the headlamps."""
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    from scipy.spatial import cKDTree
    from light import sink, spread
    from car import TF
    slots += [FURNITURE, FRAME, ARCH, *WHOLE.values()]
    ids = np.flatnonzero((m["slot"] == slots.index("Bay242932")) & (m["part"] == parts.index("Body")))
    v = np.unique(m["p"][ids].reshape(-1, 3).round(2), axis=0, return_inverse=True)[1].reshape(-1, 3)
    piece = connected_components(coo_matrix((np.ones(2 * len(v)), (v[:, [0, 1]].T.ravel(), v[:, [1, 2]].T.ravel())), shape=(v.max() + 1,) * 2), directed=False)[1][v[:, 0]]
    skin = np.isin(m["slot"], [slots.index(s) for s in OUTSIDE])
    far = cKDTree(spread(m["p"][skin])[0]).query(m["p"][ids].mean(1))[0]
    moved = 0
    for k in np.unique(piece):
        mine = piece == k
        if np.median(far[mine]) > 1.6:
            m["slot"][ids[mine]] = slots.index(FURNITURE)
            moved += int(mine.sum())
    p = m["p"]
    # the lining steps back from the skin here, except along the glass, where a step showed the sky
    lining = m["slot"] == slots.index("Bay242932")
    before = p[lining].copy()
    sink(m, lining, skin, SINK)
    far = cKDTree(spread(p[np.isin(m["slot"], [slots.index("window")])])[0]).query(before.reshape(-1, 3))[0].reshape(-1, 3)
    k = np.clip((far - 1.5) / 2.5, 0, 1)
    p[lining] = before + (p[lining] - before) * k[..., None]
    frame = np.flatnonzero(lining)[(k < 1).any(1)]
    m["slot"][frame] = slots.index(FRAME)
    cowl = np.flatnonzero((m["slot"] == slots.index("Bay242932")) & (m["part"] == parts.index("Bay.Body")) & (p[..., 0].min(1) < 112) & (p[..., 2].max(1) > 80))
    m["slot"][cowl] = slots.index(FRAME)
    # seen over the dash through a slit too narrow for the grid
    slit = (m["slot"] == slots.index("Bay242932")) & (m["part"] == parts.index("Body")) & (p[..., 0].min(1) > 112) & (p[..., 0].max(1) < 150) & (p[..., 2].min(1) > 70)
    m["slot"][slit] = slots.index(FRAME)
    middle = p.mean(1)
    wells = (m["slot"] == slots.index("Bay131920")) & (m["part"] == parts.index("Body")) & (abs(middle[:, 1]) < 62) & ((middle[:, 0] < -85) & (middle[:, 0] > -175) | (middle[:, 0] > 88) & (middle[:, 0] < 186))
    m["slot"][wells] = slots.index(ARCH)
    small = (m["part"] == parts.index("Body")) & (middle[:, 0] > 45) & (middle[:, 0] < 112) & (middle[:, 2] > 55) & (abs(middle[:, 1]) < 72)
    head = (m["part"] == parts.index("Body")) & (middle[:, 0] < 45) & (middle[:, 2] > 96)
    for old, new in WHOLE.items():
        m["slot"][(head if old == "Bay252D38" else small) & (m["slot"] == slots.index(old))] = slots.index(new)
    # its walls hung a centimetre into the lamp, which was a flat lens in front of them
    walls = np.isin(m["slot"], [slots.index("onyx"), slots.index("Bay242932")]) & np.isin(m["part"], [parts.index("Body"), parts.index("Hood")])
    walls |= (m["slot"] == slots.index("paint")) & (m["part"] == parts.index("Hood"))
    y = abs(p[..., 1])
    line = np.interp(y, TF[::-1, 0], TF[::-1, 1])
    hang = walls[:, None] & (y > 38.5) & (y < 73.5) & (p[..., 0] > 188) & (p[..., 2] > line - 4) & (p[..., 2] < line - .15)
    p[..., 2] = np.where(hang, line - .15, p[..., 2])
    return moved, len(frame), len(cowl), int(slit.sum()), int(hang.any(1).sum())


def budget(part, slot):
    """Group, share of the faces kept in LOD0, error in cm, whether its border may not move, and the angle of its creases (None keeps the drawn normals)."""
    if part.startswith("Roda_"):
        return "tyre" if slot == "rubber" else "rim", 1, 0, True, None
    if slot in ("Bay95E6F5", "Bay9EAAB6", *WHOLE.values()):
        return "cabin", 1, 0, True, None  # the figures of the dials are boxes of a few faces
    if slot.startswith("Lamp"):
        return "lamp", 1, 0, True, None
    if slot in ("window", "glass"):
        return "pane", .5, .1, True, None
    if slot == STEERING:
        return "steering", 1, 0, True, None
    if slot == FRAME and part == "Bay.Body":
        return "lining", 1, 0, True, None  # plates that close the base of the windscreen
    if slot == ARCH:
        return "lining", .25, .2, False, 40
    if slot in ("Bay242932", FRAME) and part != "Bay.Body":  # one budget for both, so their common border moves as one
        return "lining", .2, .4, True, 40
    if slot in LINING:
        return "lining", .16, .4, False, 40
    if part.startswith("Bay."):
        return "engine", .7, .2, False, 30
    if slot in CABIN and part == "Body":
        return "cabin", .4, .5, False, 40
    if slot != "paint":
        return "trim", .37, .3, True, None
    return "skin", .5, .14, True, None


SIZE = 2048  # pixels of the drawn atlas
# texels per centimetre against the average of the car
DENSITY = dict(lamp=2.2, rim=1.7, tyre=1.1, steering=1.5, skin=1., trim=1.1, pane=.3, cabin=.8, engine=.6, lining=.22)
# level, share of the faces, error in cm, weight of the normals, visibility grid in cm (0 keeps the inside) and cells a face must win
LEVELS = [("LOD1", .42, .8, .3, 0, 0), ("LOD2", .165, 1.8, .8, 2, 5), ("LOD3", .072, 3., .8, 2, 9)]
STRETCH = 40  # weight of the texture, in cm for the whole atlas
