"""What light.py and game_car.py need to know about the Stern: moving parts, budgets and texture density."""
import numpy as np

import drawing
import lamps
import wheels

HINGED = [("Front-1", "Front1"), ("Rear-1", "Rear1"), ("Hood",), ("Boot",), ("Roda_DE", "Roda_DD", "Roda_TE", "Roda_TD")]
COPIES = {"Front1": "Front-1", "Rear1": "Rear-1", "Roda_DD": "Roda_DE", "Roda_TD": "Roda_TE", "Bay.base-1": "Bay.base1", "Bay.rod-1": "Bay.rod1"}  # drawn as the mirror image of
LAMP_PARTS = ("Body", "Boot")  # the tail lamps cross the shut line of the boot lid
CABIN = ("Bay414D59", "Bay252D38", "BayB7252C", "Bay9EAAB6", "Bay95E6F5", "Bay272A30")
EDGE = "Bay242933"  # the lining above the belt, see steady()
LINING = ("Bay242932", "Bay15181C", "Bay1C2026", EDGE)
BEHIND = LINING[:3]  # sheets that lie against the back of the outside
OUTSIDE = ("paint", "Bay121820", "Bay131920", "onyx")
SINK = .6  # cm they stand back from it
FAR_STAYS = (("Body", "Bay131920"),)  # what closes the mouths from behind
BELT = 72  # cm: from the dash up all of the inside stays, or the sky shows through the roof from below
STEERING = "Bay272A30"
DOORS = ("Front-1", "Front1")


def fit(part, slot, p, pivot):
    """The loader corrects nothing in this car, and its steering wheel already has a slot of its own."""
    return p, np.zeros(len(p), bool)


def steady(m, slots, parts):
    """The lining makes room for the lamps. Above the belt it gets a slot of its own: the eye goes past its edges through the windows, so they
    neither move back nor open. Only the middle of its sheets stands back from the skin."""
    from light import sink
    moved = lamps.clear(m, slots, parts)
    slots[slots.index("ruby")] = "LampRuby"  # the two reflectors in the bumper: as lamps, the far levels keep them
    slots.append(EDGE)
    m["slot"][(m["slot"] == slots.index("Bay242932")) & (m["part"] == parts.index("Body")) & (m["p"][..., 2].max(1) > BELT)] = slots.index(EDGE)
    edge = m["slot"] == slots.index(EDGE)
    p = m["p"][edge].copy()
    at = np.unique(p.reshape(-1, 3).round(2), axis=0, return_inverse=True)[1].reshape(-1, 3)
    sides = np.sort(np.stack([at, np.roll(at, -1, 1)], 2).reshape(-1, 2), 1)
    pair, uses = np.unique(sides, axis=0, return_counts=True)
    border = np.isin(at, pair[uses == 1])
    rest = np.unique(m["p"][m["slot"] == slots.index("Bay242932")].reshape(-1, 3).round(2), axis=0)
    both = np.unique(np.vstack([rest, p.reshape(-1, 3).round(2)]), axis=0, return_inverse=True)[1].ravel()
    seam = np.isin(both[len(rest):], both[:len(rest)]).reshape(-1, 3)
    border &= ~seam  # the seam with the lining below goes back together with it
    sink(m, edge, np.isin(m["slot"], [slots.index(k) for k in OUTSIDE]), SINK)
    m["p"][edge] = np.where(border[..., None], p, m["p"][edge])
    m["p"][..., 2][edge] -= 1.2 * (seam & (p[..., 0] < 100))  # and, from the dash back, it hangs over it, or the ground shows through a slit of a millimetre
    return moved


def budget(part, slot):
    """Group, share of the faces kept in LOD0, error in cm, whether its border may not move, and the angle of its creases (None keeps the drawn normals)."""
    if part.startswith("Roda_"):
        return "tyre" if slot == "rubber" else "rim", 1, 0, True, None
    if slot.startswith("Lamp"):
        return "lamp", 1, 0, True, None
    if slot in ("window", "glass"):
        return "pane", .28, .2, True, None
    if slot == STEERING:
        return "steering", 1, 0, True, None
    if part.startswith("Bay."):
        return "engine", .5, .35, False, 30
    if slot == EDGE:
        return "lining", .22, .25, True, 40
    if slot == "Bay15181C":  # wheel wells, dark behind the tyre
        return "lining", .15, .6, False, 40
    if slot in LINING:
        return "lining", .2, .4, False, 40  # its border shows through the windows
    if slot in ("Bay95E6F5", "Bay9EAAB6"):
        return "cabin", 1, 0, True, None  # small bars of the displays and vents
    if slot in ("Bay414D59", "BayB7252C"):  # slats of the vents, frames and red marks of the displays
        return "cabin", .6, .05, False, 40
    if slot in CABIN:
        return "cabin", .35, .5, False, 40
    if slot == "onyx":  # folds along the shut lines, dark on dark: their border may straighten by a millimetre
        return "trim", .3, .12, False, None
    if slot != "paint":
        return "trim", .4, .3, True, None
    return "skin", .42, .18, True, None


SIZE = 2048  # pixels of the drawn atlas
# texels per centimetre against the average of the car
DENSITY = dict(lamp=2.2, rim=1.7, tyre=1.1, steering=1.5, skin=1., trim=1.1, pane=.3, cabin=.8, engine=.6, lining=.22)
# level, share of the faces, error in cm, weight of the normals, visibility grid in cm (0 keeps the inside) and cells a face must win
LEVELS = [("LOD1", .42, .8, .3, 0, 0), ("LOD2", .145, 1.9, .8, 2, 6), ("LOD3", .03, 4.6, 1.2, 2, 9)]  # a coarser grid tore the mouths and the plate
STRETCH = 40  # weight of the texture, in cm for the whole atlas
