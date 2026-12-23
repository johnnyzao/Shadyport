"""What light.py and game_car.py need to know about the Rennard: moving parts, budgets and texture density."""
import numpy as np

import drawing
import lamps
import light as L
import wheels

HINGED = [("Front-1", "Front1"), ("Hood",), ("Boot",), ("Roda_DE", "Roda_DD", "Roda_TE", "Roda_TD")]
# drawn as the mirror image of. The struts too, or both of them would hang from one hinge
COPIES = {"Front1": "Front-1", "Roda_DD": "Roda_DE", "Roda_TD": "Roda_TE", "Bay.base1": "Bay.base-1", "Bay.rod1": "Bay.rod-1"}
DASH = "Bay242933"  # the furniture that shares the colour of the lining: it is no sheet behind the skin
EDGE = "Bay242934"  # the lining round the windows, the bonnet and the engine cover, where the eye goes past it: it keeps its border
NOSE = "Bay242935"  # the lining under the round shoulders of the front bumper: coarser, a straight edge of it cut through the paint
CABIN = ("Bay414D59", "Bay252D38", "BayB7252C", "Bay9EAAB6", "Bay95E6F5", "Bay272A30", DASH)
LINING = ("Bay242932", EDGE, NOSE, "Bay15181C", "Bay1C2026")
BEHIND = ("Bay242932", "Bay15181C", "Bay1C2026")  # sheets that lie against the back of the outside. EDGE stays where it is: lowered, it let a pale line of paint show under the windows
OUTSIDE = ("paint", "Bay151A22", "Bay1A1D22", "Bay121820", "onyx")
SINK = .6  # cm they stand back from it
BELT = 74  # cm: above it all of the inside stays, or the sky shows through the roof from below
STEERING = "Bay272A30"
STAYS = (("Boot", "paint"),)  # the deck under the painted base of the wing is shut away, but the outline of the lid is measured with it
PANES_APART = True  # or the small side window loses its front corners in LOD1
DOORS = ("Front-1", "Front1")


def fit(part, slot, p, pivot):
    """The loader moves nothing on this car, and the steering wheel already has its own slot."""
    return p, np.zeros(len(p), bool)


def steady(m, slots, parts):
    """The seats' shells, the dash and the other boxes of the cabin leave the slot of the lining, which is drawn flat and without shade."""
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    ids = np.flatnonzero((m["slot"] == slots.index("Bay242932")) & (m["part"] == parts.index("Body")))
    p = m["p"][ids]
    at = np.unique(p.reshape(-1, 3).round(2), axis=0, return_inverse=True)[1].reshape(-1, 3)
    n = at.max() + 1
    which = connected_components(coo_matrix((np.ones(len(at) * 2), (at[:, [0, 1]].ravel(), at[:, [1, 2]].ravel())), shape=(n, n)), directed=False)[1][at[:, 0]]
    small = np.bincount(which)[which] <= 60
    c = p.mean(1)
    low, high = np.full(which.max() + 1, 1e9), np.full(which.max() + 1, -1e9)
    np.minimum.at(low, which, c[:, 0])
    np.maximum.at(high, which, c[:, 0])
    boxes = small & (low[which] > -125) & (high[which] < 82)
    slots += [DASH, EDGE, NOSE]
    m["slot"][ids[boxes]] = slots.index(DASH)
    m["slot"][(m["slot"] == slots.index("Bay242932")) & (m["p"][..., 2].max(1) > BELT)] = slots.index(EDGE)
    c = m["p"].mean(1)
    m["slot"][(m["slot"] == slots.index("Bay242932")) & (m["part"] == parts.index("Body")) & (c[:, 0] > 160) & (abs(c[:, 1]) > 40) & (c[:, 2] > 42)] = slots.index(NOSE)
    # the seal round the engine cover came through it as a dark dash above the tail lamps
    q = m["p"]
    over = (np.isin(m["slot"], [slots.index(EDGE), slots.index("onyx")]) & (m["part"] == parts.index("Body")))[:, None] & (q[..., 0] > -207) & (q[..., 0] < -186) & (abs(q[..., 1]) > 43) & (abs(q[..., 1]) < 68) & (q[..., 2] > 82) & (q[..., 2] < 84.5)
    q[..., 2] -= .6 * over
    # EDGE and NOSE keep their border, but the middle of their sheets stands back: touching the skin, they cast stains of shadow through it
    edge = np.isin(m["slot"], [slots.index(EDGE), slots.index(NOSE)])
    p = m["p"][edge].copy()
    at = np.unique(p.reshape(-1, 3).round(2), axis=0, return_inverse=True)[1].reshape(-1, 3)
    sides = np.sort(np.stack([at, np.roll(at, -1, 1)], 2).reshape(-1, 2), 1)
    pair, uses = np.unique(sides, axis=0, return_counts=True)
    border = np.isin(at, pair[uses == 1])
    L.sink(m, edge, np.isin(m["slot"], [slots.index(k) for k in OUTSIDE if k in slots]), .5)
    m["p"][edge] = np.where(border[..., None], p, m["p"][edge])
    # the third brake lamp opens with the lid and lights with the others
    slots.append("LampBrake")
    m["slot"][(m["slot"] == slots.index("ruby")) & (m["part"] == parts.index("Boot"))] = slots.index("LampBrake")
    return int(boxes.sum())


def budget(part, slot):
    """Group, share of the faces kept in LOD0, error in cm, whether its border may not move, and the angle of its creases (None keeps the drawn normals)."""
    if part.startswith("Roda_"):
        return "tyre" if slot == "rubber" else "rim", 1, 0, True, None
    if slot.startswith("Lamp"):
        return "lamp", 1, 0, True, None
    if slot in ("window", "glass"):
        return "pane", .4, .12, True, None
    if slot == STEERING:
        return "steering", 1, 0, True, None
    if slot == EDGE:
        return "lining", .2, .25, True, 40
    if slot == NOSE:
        return "lining", .4, .2, True, 40
    if slot == "Bay15181C":
        return "lining", .25, .25, True, 40
    if slot in LINING:
        return "lining", .16, .5, True, 40  # a loose border came through the skin beside the front intakes and opened slits over the wheels
    if part.startswith("Bay."):
        return "engine", .8, .15, False, 30
    if part in DOORS and slot == "Bay9EAAB6":
        return "mirror", .4, .15, True, 40
    if slot == "Bay1A1D22" and part == "Boot":
        return "wing", .6, .1, False, 40
    if slot == "Bay95E6F5":
        return "cabin", 1, 0, True, 40  # the strokes of the dials are read from the seat
    if slot in CABIN:
        return "cabin", .35, .45, False, 40
    if slot == "Bay7C828A":
        return "joint", .4, .08, True, None
    if slot == "Bay131920":  # the inner walls of the wells: seen through the side glass
        return "trim", .6, .12, True, None
    if slot in ("onyx", "Bay2A2E35", "Bay343B43"):  # seals, blades and louvres: dark solids that stand on their own
        return "seal", .25, .22, False, 40
    if slot not in ("paint", "Bay151A22"):
        return "trim", .35, .3, True, None
    return "skin", .5, .1, True, None


SIZE = 2048  # pixels of the drawn atlas
# texels per centimetre against the average of the car
DENSITY = dict(lamp=2.2, rim=1.7, tyre=1.1, steering=1.5, skin=1., trim=1.1, seal=.8, mirror=1., wing=1., pane=.3, cabin=.8, engine=.6, lining=.22, joint=.6)
# level, share of the faces, error in cm, weight of the normals, visibility grid in cm (0 keeps the inside) and cells a face must win
LEVELS = [("LOD1", .39, .85, .3, 0, 0), ("LOD2", .14, 2.8, .8, 2, 2), ("LOD3", .05, 4.9, 1.2, 4, 2)]
STRETCH = 40  # weight of the texture, in cm for the whole atlas
