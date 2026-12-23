"""What light.py and game_car.py need to know about the pickup: parts, budgets and texture density.

Run as a program it makes pictures with the shared view.py: longer cameras, and the tailgate that drops like in the game.
blender -b --factory-startup -P look.py -- carfleet ironhorn r <0 closed | 1 front, rear, above, below | 2 open | 3 bed>"""
import re
import sys


def pictures():
    st = sys.argv[-1]
    s = open("view.py", encoding="utf-8").read()
    s = s.replace('R={"Front-1"', 'OPEN=("Boot",)\nR={"Front-1"').replace('"Boot":(1,-70)', '"Boot":(1,89.4)').replace("(2,-62)", "(2,-60)").replace("(2,62)", "(2,60)")
    s = s.replace('if st=="2" and n in R:', 'if (st=="2" or st=="3" and n in OPEN) and n in R:')
    shots = {
        "0": "[((7.6,-7.2,1.9),(.0,0,.85)),((-7.8,-6.6,2.3),(-.1,0,.85)),((0,-11.6,.9),(0,0,.95))]",
        "1": "[((11.5,0,.95),(0,0,.95)),((-11.5,0,1.1),(0,0,.95)),((6.2,-3.4,6.4),(0,0,.8)),((-5.5,-6.5,-3.6),(0,0,.5))]",
        "2": "[((7.4,-7.4,3.2),(0,0,.9)),((-7.4,-6.8,3.4),(-.3,0,.9)),((4.6,-4.0,2.6),(2.1,0,1.1))]",
        "3": "[((-6.4,-2.6,3.6),(-2.0,0,1.1)),((-6.0,0,1.9),(-1.6,0,1.2)),((-3.4,-4.2,2.6),(-1.8,0,1.2)),((-1.9,-.3,6.5),(-1.85,0,.9))]"}
    s = re.sub(r'W=\{"0".*?\}\[st\]', "W=" + shots[st].replace("\\", ""), s, flags=re.S)
    s = s.replace("(-30,-30,0),(30,-30,0),(30,30,0),(-30,30,0)", "(-30,-30,-9),(30,-30,-9),(30,30,-9),(-30,30,-9)") if st == "1" else s
    s = s.replace('"Bay27384C"', '"Bay20262D"')
    exec(compile(s, "view.py", "exec"), {"__name__": "view"})


if __name__ == "__main__":
    pictures()
    sys.exit()

import numpy as np  # noqa: E402

import drawing  # noqa: E402
import lamps  # noqa: E402
import wheels  # noqa: E402

HINGED = [("Front-1", "Front1"), ("Rear-1", "Rear1"), ("Hood",), ("Boot",), ("Roda_DE", "Roda_DD", "Roda_TE", "Roda_TD")]
COPIES = {"Front1": "Front-1", "Rear1": "Rear-1", "Roda_DD": "Roda_DE", "Roda_TD": "Roda_TE",  # drawn as the mirror image of
          "Bay.base1": "Bay.base-1", "Bay.rod1": "Bay.rod-1"}  # the struts turn on their own, so each side is a part
CABIN = ("Bay414D59", "Bay252D38", "BayB7252C", "Bay95E6F5", "Bay272A30")
BEHIND = ("Bay242932", "Bay1C2026", "Bay15181C", "Bay131920")  # sheets that lie against the back of the outside
LINING = (*BEHIND, "Pillar")  # Pillar: the lining round the windows, see steady
OUTSIDE = ("paint", "Bay1A1C1F", "Bay0E0F12", "onyx")
BED = ("Bay17191C", "Bay1D1F23", "Bay292C31", "Bay3A3E44")  # always seen from above: outside, not lining
SINK = .6  # cm they stand back from it
PILLAR = 122  # cm: a face of the lining that reaches above this is never moved back. Lower than the glass, so the seam to the moved part stays out of sight
BELT = 130  # cm: above it all of the inside stays, or the sky shows through the roof from below
STEERING = "Bay272A30"
DOORS = ("Front-1", "Front1")


def fit(part, slot, p, pivot):
    """The loader corrects nothing on this car, and the steering wheel has a slot of its own already."""
    return p, np.zeros(len(p), bool)


def steady(m, slots, parts):
    """The plate that closes the front bumper from below is the lower edge of the car, not lining: as lining it shrank and the lip lost its line.
    The lining round the windows is seen from inside against the sky: moved back like the rest, it left a slit beside every pillar. It gets a slot of its own and stays."""
    p = m["p"]
    lip = (m["slot"] == slots.index("Bay131920")) & (p[..., 0].min(1) > 246) & (p[..., 2].max(1) < 34)
    m["slot"][lip] = slots.index("Bay0E0F12")
    slots.append("Pillar")
    high = (m["slot"] == slots.index("Bay242932")) & (m["part"] == parts.index("Body")) & (p[..., 2].max(1) > PILLAR) & (p[..., 0].min(1) > -95)
    m["slot"][high] = slots.index("Pillar")
    return int(lip.sum() + high.sum())


def budget(part, slot):
    """Group, share of the faces kept in LOD0, error in cm, whether its border may not move, and the angle of its creases (None keeps the drawn normals)."""
    if part.startswith("Roda_"):
        return "tyre" if slot == "rubber" else "rim", 1, 0, True, None
    if slot.startswith("Lamp"):
        return "lamp", 1, 0, True, None
    if slot == "glass":
        return "pane", .5, .05, True, None  # one sheet, bent round the corner: new normals broke its reflection into triangles
    if slot == "window":
        return "pane", .35, .06, True, 40  # two sided: only the crease tells the sides apart
    if slot == STEERING:
        return "steering", 1, 0, True, None
    if slot == "Bay9EAAB6" and part != "Body":
        return "mirror", .35, .15, False, 40
    if slot == "Pillar":
        return "pillar", .24, .15, True, 40
    if slot in LINING:
        return "lining", .16, .4, slot == "Bay15181C" and part == "Body", 40  # the wells and the bumper lining meet the skin against the sky
    if part.startswith("Bay."):
        return "engine", .5, .35, False, 30
    if slot in CABIN:
        if slot == "Bay95E6F5":
            return "cabin", 1, 0, False, 40  # the lines of the screens become wedges
        return "cabin", .5, .35 if slot == "Bay252D38" else .2, False, 40
    if slot in BED:
        return "bed", .4, .16, True, 40
    if slot == "onyx":
        return "fold", .3, .25, False, 40
    if slot != "paint":
        return "trim", .35, .18, False, 40
    return "skin", .45, .14, True, None


SIZE = 2048  # pixels of the drawn atlas
# texels per centimetre against the average of the car
DENSITY = dict(lamp=2.2, rim=1.7, tyre=1.1, steering=1.5, skin=1., trim=1.1, fold=.5, mirror=1., bed=.9, pane=.3, cabin=.8, engine=.6, lining=.26, pillar=.3)
# level, share of the faces, error in cm, weight of the normals, visibility grid in cm (0 keeps the inside) and cells a face must win
LEVELS = [("LOD1", .42, .8, .3, 0, 0), ("LOD2", .15, 3.5, .8, 2, 5), ("LOD3", .05, 5.5, .8, 2, 5)]
STRETCH = 40  # weight of the texture, in cm for the whole atlas
