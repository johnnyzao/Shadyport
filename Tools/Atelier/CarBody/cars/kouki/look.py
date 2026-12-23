"""What light.py and game_car.py need to know about the Kouki: parts, budgets and texture density."""
import numpy as np

import drawing
import lamps
import wheels

DOORS = ("Front-1", "Front1")
HINGED = [DOORS, ("Hood",), ("Boot",), ("Roda_DE", "Roda_DD", "Roda_TE", "Roda_TD")]
# drawn as the mirror image of. The struts are named by their hinge, and stand on the other side
COPIES = {"Front1": "Front-1", "Roda_DD": "Roda_DE", "Roda_TD": "Roda_TE", "Bay.base-1": "Bay.base1", "Bay.rod-1": "Bay.rod1"}
CABIN = ("Bay414D59", "Bay252D38", "BayB7252C", "Bay9EAAB6", "Bay95E6F5", "Bay272A30")
BEHIND = ("Bay242932", "Bay1C2026")  # sheets that lie against the back of the outside
LINING = (*BEHIND, "Bay15181C", "Pillar")  # Pillar: the lining round the windows, see steady
OUTSIDE = ("paint", "Bay121820", "onyx")
SINK = .6  # cm they stand back from it
BELT = 84  # cm: above it all of the inside stays
PILLAR = 76  # cm: a face of the lining that reaches above this is never moved back. Lower than the glass, so that the seam to the moved part stays out of sight
STEERING = "Bay272A30"


def fit(part, slot, p, pivot):
    """The loader corrects nothing on this car: the corners stay."""
    return p, np.zeros(len(p), bool)


def steady(m, slots, parts):
    """The lining round the windows is seen from inside against the sky: moved back like the rest, it left a slit beside every pillar. It gets a slot of its own and stays."""
    slots.append("Pillar")
    high, x = m["p"][..., 2].max(1), m["p"][..., 0].mean(1)
    # beside the back seat the sheets meet in steps, all in sight through the window: there it stays down to the floor
    k = (m["slot"] == slots.index("Bay242932")) & (m["part"] == parts.index("Body")) & ((high > PILLAR) | (high > 40) & (x < -45) & (x > -180))
    m["slot"][k] = slots.index("Pillar")
    # the third brake lamp opens with the lid and lights with the others
    slots.append("LampBrake")
    m["slot"][(m["slot"] == slots.index("ruby")) & (m["part"] == parts.index("Boot"))] = slots.index("LampBrake")
    return int(k.sum())


def budget(part, slot):
    """Group, share of the faces kept in LOD0, error in cm, whether its border may not move, and the angle of its creases (None keeps the drawn normals)."""
    if part.startswith("Roda_"):
        return "tyre" if slot == "rubber" else "rim", 1, 0, True, None
    if slot.startswith("Lamp"):
        return "lamp", 1, 0, True, None
    if slot in ("window", "glass"):
        return "pane", .35, .08, True, 40  # two sided: only the crease tells the sides apart
    if slot == STEERING:
        return "steering", 1, 0, True, None
    if slot == "Bay9EAAB6" and part in DOORS:
        return "mirror", .4, .15, True, 40
    if slot == "Pillar":
        return "pillar", .8, .04, True, 40  # a coarser one lets hairs of paint through beside the glass
    if slot in LINING:
        return "lining", .3, .3, slot == "Bay242932" and not part.startswith("Bay."), 40
    if part.startswith("Bay."):
        return "engine", .7, .2, False, 30
    if slot in CABIN and part in ("Body", *DOORS):
        return "cabin", 1 if slot in ("Bay95E6F5", "Bay9EAAB6") else .5, .12, False, 40  # thin strips of the dash turn crooked at once
    if slot == "onyx":  # the folds behind the shut lines
        return "fold", .35, .2, True, 40
    if slot != "paint":
        return "trim", .4, .25, True, None
    return "skin", .5, .12, True, None


SIZE = 2048  # pixels of the drawn atlas
# texels per centimetre against the average of the car
DENSITY = dict(lamp=2.2, rim=1.7, tyre=1.1, steering=1.5, skin=1., trim=1.1, mirror=1., pane=.3, cabin=.8, engine=.6, lining=.22, pillar=.3, fold=.6)
# level, share of the faces, error in cm, weight of the normals, visibility grid in cm (0 keeps the inside) and cells a face must win
LEVELS = [("LOD1", .45, .8, .3, 0, 0), ("LOD2", .16, 2.5, .8, 2, 4), ("LOD3", .05, 3.5, .8, 2, 12)]
STRETCH = 40  # weight of the texture, in cm for the whole atlas
