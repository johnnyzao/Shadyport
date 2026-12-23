"""What light.py and game_car.py need to know about the Auroch: moving parts, budgets and texture density."""
import numpy as np

import drawing
import lamps
import wheels

HINGED = [("Front-1", "Front1"), ("Rear-1", "Rear1"), ("Hood",), ("Boot",), ("Roda_DE", "Roda_DD", "Roda_TE", "Roda_TD")]
COPIES = {"Front1": "Front-1", "Rear1": "Rear-1", "Roda_DD": "Roda_DE", "Roda_TD": "Roda_TE", "Bay.base1": "Bay.base-1", "Bay.rod1": "Bay.rod-1"}  # drawn as the mirror image of
LAMP_PARTS = ("Body", "Boot")  # the tail lamps cross the shut line of the tailgate
CABIN = ("Bay414D59", "Bay252D38", "BayB7252C", "Bay9EAAB6", "Bay95E6F5", "Bay272A30")
RAIL = "Bay242933"  # the rails under the roof, see steady()
HEADER = "Bay242934"  # the lining over the windscreen: its lower edge is seen against the sky, so it does not move back
LINING = ("Bay242932", "Bay15181C", RAIL, HEADER)
BEHIND = LINING[:2]  # sheets that lie against the back of the outside
OUTSIDE = ("paint", "Bay121820", "Bay131920", "onyx")
SINK = .6  # cm they stand back from it
BELT = 108  # cm: above it all of the inside stays, or the sky shows through the roof from below
STEERING = "Bay272A30"
DOORS = ("Front-1", "Front1")


def fit(part, slot, p, pivot):
    """The loader corrects nothing in this car, and its steering wheel already has a slot of its own."""
    return p, np.zeros(len(p), bool)


def steady(m, slots, parts):
    """The rails under the roof were drawn with one side looking up and the other down: both look down now, as the eye sees them.
    They get a slot of their own, which is not reduced. What stands behind the lamps makes room for them."""
    part, slot = m["part"] == parts.index("Bay.Body"), m["slot"] == slots.index("Bay242932")
    p = m["p"]
    f = np.cross(p[:, 2] - p[:, 0], p[:, 1] - p[:, 0])
    rail = part & slot & (p[..., 2].min(1) > 105) & (abs(p[..., 1]).min(1) > 57)
    turn = rail & (f[:, 2] > 0)
    for k in ("p", "n", "uv"):
        m[k][turn] = m[k][turn][:, [0, 2, 1]]
    m["n"][turn] *= -1
    header = slot & (m["part"] == parts.index("Body")) & (p[..., 2].max(1) > 114) & (p[..., 0].mean(1) > 85) & (p[..., 0].mean(1) < 115) & (abs(p[..., 1]).mean(1) < 64)
    # so is the wall of the footwell, through the windscreen
    header |= slot & (m["part"] == parts.index("Body")) & (p[..., 0].min(1) > 84) & (p[..., 0].max(1) < 128) & (p[..., 2].min(1) > 50) & (p[..., 2].max(1) < 100) & (abs(p[..., 1]).min(1) > 85)
    for name, mask in ((RAIL, rail), (HEADER, header)):
        slots.append(name)
        m["slot"][mask] = slots.index(name)
    return int(turn.sum()), lamps.clear(m, slots, parts)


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
    if slot == RAIL:
        return "lining", 1, 0, True, None
    if slot == HEADER:
        return "lining", .3, .15, True, 40
    if part.startswith("Bay."):
        return "engine", .4, .3, False, 40
    if slot in LINING:
        return "lining", .12, .7 if slot == "Bay15181C" else .3, not part == "Body", 40  # the rail of a door is a narrow strip: with a loose border it vanished
    if slot in CABIN:
        return "cabin", .34, .45, False, 40
    if slot == "onyx":  # folds along the shut lines, dark on dark: their border may straighten by a millimetre
        return "trim", .3, .2, False, 40
    if slot == "Bay121820" and part == "Body":  # half of it is drawn on both sides, and only a crease takes the sides apart
        return "trim", .32, .2, True, 40
    if slot != "paint":
        return "trim", .32, .35, True, None
    return "skin", .42, .18, True, None


SIZE = 2048  # pixels of the drawn atlas
# texels per centimetre against the average of the car
DENSITY = dict(lamp=2.2, rim=1.7, tyre=1.1, steering=1.5, skin=1., trim=1.1, pane=.3, cabin=.8, engine=.6, lining=.22)
# level, share of the faces, error in cm, weight of the normals, visibility grid in cm (0 keeps the inside) and cells a face must win
LEVELS = [("LOD1", .41, .9, .3, 0, 0), ("LOD2", .15, 2.8, .8, 2, 3), ("LOD3", .042, 6., .8, 2, 6)]
# small faces of the skin thrown away left black ticks under the tail lamps, and the arches lost their back
FAR_STAYS = (("Body", "paint"), ("Boot", "paint"), ("Hood", "paint"), ("Body", "Bay121820"), ("Body", "Bay15181C"))
FAR_SINK = 2  # grey patches of the lining on the rear wing
STRETCH = 40  # weight of the texture, in cm for the whole atlas
