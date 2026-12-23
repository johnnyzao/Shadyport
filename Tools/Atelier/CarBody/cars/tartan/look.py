"""What light.py, atlas.py and game_car.py need to know about the Tartan: parts, budgets and texture density."""
import numpy as np

import drawing
import lamps
import wheels

HINGED = [("Front-1", "Front1"), ("Rear-1", "Rear1"), ("Hood",), ("Boot",), ("Roda_DE", "Roda_DD", "Roda_TE", "Roda_TD")]
COPIES = {"Front1": "Front-1", "Rear1": "Rear-1", "Roda_DD": "Roda_DE", "Roda_TD": "Roda_TE", "Bay.base1": "Bay.base-1", "Bay.rod1": "Bay.rod-1"}  # drawn as the mirror image of
LAMP_PARTS = ("Body", "Boot")  # the inner half of the tail lamp goes up with the tailgate
CABIN = ("Bay414D59", "Bay252D38", "BayB7252C", "Bay9EAAB6", "Bay95E6F5", "Bay242932", "Bay272A30")
LINING = ("Bay15181C", "Bay1C2026")
BEHIND = (*LINING, "Bay242932")  # sheets that lie against the back of the outside
OUTSIDE = ("paint", "Bay121820", "onyx")
STAYS = (("Body", "Bay131920"),)  # the mesh of the grille shows in slits of 2 mm between its strips
SINK = .6  # cm they stand back from it
BELT = 88  # cm: above it all of the inside stays, or the sky shows through the roof from below
STEERING = "Bay272A30"
JOINT = "Bay161719"


def fit(part, slot, p, pivot):
    """The file already holds the final place of everything, and the steering wheel has its own slot."""
    return p, np.zeros(len(p), bool)


def steady(m, slots, parts):
    """The drawn joints (bumper to wing, filler flap) are bars .04 cm over the skin with sides nobody sees. They get a slot of their own, keep only the top
    and stand .05 cm higher, so the light skin cannot come through them."""
    slots.append(JOINT)
    p = m["p"]
    c = p.mean(1)
    x, y, z = c[:, 0], c[:, 1], c[:, 2]
    on = (m["slot"] == slots.index("onyx")) & (m["part"] == parts.index("Body")) & (abs(y) > 60)
    on &= (x > -168) & (x < -153.8) & (z > 57) & (z < 77.2) | (x > 147) & (x < 166) & (z > 62) & (z < 65.5) | (y > 0) & (x > -154) & (x < -130) & (z > 80.5) & (z < 94)
    f = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    f /= np.maximum(np.linalg.norm(f, axis=1, keepdims=True), 1e-9)
    top = on & (f[:, 1] * np.sign(y) > .5)
    m["slot"][top] = slots.index(JOINT)
    p[top] += .05 * f[top][:, None]
    p[on & ~top] = p[on & ~top][:, :1]  # without area: dropped below
    return int(top.sum())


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
    if slot in LINING:
        return "lining", .2, .4, False, 40
    if part.startswith("Bay."):
        return "engine", .7, .2, False, 30
    if slot == JOINT:  # laid on the skin: straight runs join, nothing moves off the line
        return "seam", .5, .02, False, None
    if slot == "onyx":  # shut lines and seals, below the skin or beside the glass
        return "seam", .4, .07, False, 40
    if slot in ("Bay131920", "BayB7252C", "aluminium") and part == "Body":  # mesh of the grille and the strips that stand just in front of it
        return "grille", 1 if slot == "Bay131920" else .6, .04 if slot != "Bay131920" else 0, True, None
    if slot == "Bay95E6F5" or slot == "Bay414D59" and part == "Body":  # bars of the screen and slats of the vents: small boxes that reduction turns into wedges
        return "screen", 1, 0, False, 40
    if slot in CABIN:
        return "cabin", .3, .5, False, 40
    if slot != "paint":
        return "trim", .4, .2, True, None
    return "skin", .5, .12, True, None


SIZE = 2048  # pixels of the drawn atlas
# texels per centimetre against the average of the car
DENSITY = dict(lamp=2.2, rim=1.7, tyre=1.1, steering=1.5, skin=1., trim=1.1, seam=.8, grille=1.1, pane=.3, cabin=.8, screen=1.2, engine=.6, lining=.22)
DOORS = ("Front-1", "Front1")
# level, share of the faces, error in cm, weight of the normals, visibility grid in cm (0 keeps the inside) and cells a face must win
LEVELS = [("LOD1", .42, .8, .3, 0, 0), ("LOD2", .178, 1.6, .8, 2, 6), ("LOD3", .05, 4., 1.2, 2, 9)]  # a 4 cm grid tore the mouth of the bumper
STRETCH = 40  # weight of the texture, in cm for the whole atlas
