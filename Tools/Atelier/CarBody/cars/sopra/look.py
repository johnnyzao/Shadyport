"""What light.py and game_car.py need to know about the Sopra: moving parts, budgets and texture density."""
import numpy as np

import drawing
import lamps
import wheels

HINGED = [("Front-1", "Front1"), ("Hood",), ("Boot",), ("Roda_DE", "Roda_DD", "Roda_TE", "Roda_TD")]
# drawn as the mirror image of. The struts of the full file stand on the other side of their own hinge, so base1 is the one on y<0
COPIES = {"Front1": "Front-1", "Roda_DD": "Roda_DE", "Roda_TD": "Roda_TE", "Bay.base-1": "Bay.base1", "Bay.rod-1": "Bay.rod1"}
CABIN = ("Bay414D59", "Bay252D38", "BayB7252C", "Bay95E6F5", "Bay272A30")
FRAME = "Bay242933"  # the lining round the windows, see steady
LINING = ("Bay242932", "Bay15181C", "Bay1C2026", FRAME)
JOINT = "Bay14161A"  # the joint of the fuel flap, see steady
BEHIND = LINING[:3]  # sheets that lie against the back of the outside
OUTSIDE = ("paint", "Bay121820", "Bay131920", "Bay1A1D22", "onyx", JOINT)
SINK = .6  # cm they stand back from it
BELT = 88  # cm: above it all of the inside stays, or the sky shows through the roof from below
STEERING = "Bay272A30"


def fit(part, slot, p, pivot):
    """The loader moves nothing on this car, and its steering wheel is a slot of its own already."""
    return p, np.zeros(len(p), bool)


def budget(part, slot):
    """Group, share of the faces kept in LOD0, error in cm, whether its border may not move, and the angle of its creases (None keeps the drawn normals)."""
    if part.startswith("Roda_"):
        return "tyre" if slot == "rubber" else "rim", 1, 0, True, None
    if slot.startswith("Lamp"):
        return "lamp", 1, 0, True, None
    if slot in ("window", "glass"):
        return "pane", .3, .2, True, None
    if slot == STEERING:
        return "steering", 1, 0, True, None
    if part.startswith("Bay.") and slot != "Bay242932":
        return "engine", 1, 0, True, None  # plain boxes already
    if slot == JOINT:
        return "trim", 1, 0, True, None
    if slot == FRAME:
        return "trim", .6, .12, True, 40
    if slot in LINING:
        return "lining", .12, .6, False, 40
    if slot in ("Bay9EAAB6", "Bay33383F"):  # mirror glass, lock and intercooler
        return ("mirror", .35, .12, True, 40) if part.startswith("Front") else ("trim", 1, 0, True, None)
    if slot == "Bay95E6F5":  # buttons and dials: small boxes
        return "cabin", 1, 0, True, 40
    if slot in CABIN or slot == "onyx" and part == "Body":
        return "cabin", .36, .4, True, 40
    if slot not in ("paint", "Bay121820"):
        return "trim", .35, .3, True, None
    return "skin", .5, .12, True, None


SIZE = 2048  # pixels of the drawn atlas
# texels per centimetre against the average of the car
DENSITY = dict(lamp=2.2, rim=1.7, tyre=1.1, steering=1.5, skin=1., trim=1.1, mirror=1., pane=.3, cabin=.8, engine=.6, lining=.24)
DOORS = ("Front-1", "Front1")
# level, share of the faces, error in cm, weight of the normals, visibility grid in cm (0 keeps the inside) and cells a face must win
LEVELS = [("LOD1", .42, .8, .3, 0, 0), ("LOD2", .14, 2.35, .7, 2, 2), ("LOD3", .05, 4.5, .3, 2, 3)]  # small faces culled by a coarse look left black gaps at the door handles and the plate
STRETCH = 40  # weight of the texture, in cm for the whole atlas


def steady(m, slots, parts):
    """The lining that frames the windows shows its edge through the glass: moved back, it left a slit of light along the pillars.
    It gets a name of its own, one shade away, and stays where it is."""
    from scipy.spatial import cKDTree
    p = m["p"]
    glass = p[m["slot"] == slots.index("window")].reshape(-1, 3)
    slots.append(FRAME)
    near = cKDTree(glass).query(p.reshape(-1, 3))[0].reshape(-1, 3).min(1) < 9
    x, y, z = p.mean(1).T
    near |= (np.abs(x - 90) < 14) & (np.abs(y) < 75)  # the channel under the windscreen, seen behind the dash
    near |= (np.abs(x + 90) < 25) & (np.abs(y) > 60)  # the side of the boot, seen behind the back seat
    pick = near & (m["slot"] == slots.index("Bay242932")) & (p[..., 2].min(1) > 72)
    # the walls round the number plate are thin: moved back, the lining came out through the bumper
    pick |= (m["slot"] == slots.index("Bay242932")) & (x < -200) & (np.abs(y) < 48) & (z > 44) & (z < 74)
    m["slot"][pick] = slots.index(FRAME)
    # the joint of the fuel flap has the colour of the cabin and is not a part of it
    slots.append(JOINT)
    m["slot"][(m["slot"] == slots.index("onyx")) & (x < -140) & (np.abs(y) > 74) & (z > 62)] = slots.index(JOINT)
    # the third brake lamp opens with the lid and lights with the others
    slots.append("LampBrake")
    m["slot"][(m["slot"] == slots.index("ruby")) & (m["part"] == parts.index("Boot"))] = slots.index("LampBrake")
    return int(pick.sum())
