"""What light.py, atlas_blender.py and game_car.py need to know about the van: moving parts, budgets and texture density.

Run in Blender it still opens the doors for a picture, see open_view.py.
"""
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

if __name__ == "__main__":
    exec(compile(Path("open_view.py").read_text(encoding="utf-8"), "open_view.py", "exec"))
else:
    import drawing
    import lamps
    import wheels

# the side doors behind slide out and back along the body, the rest turns: each group is also looked at on its own
HINGED = [("Front-1", "Front1"), ("Rear-1", "Rear1"), ("Hood",), ("Porta_TE", "Porta_TD"), ("Roda_DE", "Roda_DD", "Roda_TE", "Roda_TD")]
COPIES = {"Front1": "Front-1", "Rear1": "Rear-1", "Roda_DD": "Roda_DE", "Roda_TD": "Roda_TE", "Bay.base1": "Bay.base-1", "Bay.rod1": "Bay.rod-1"}  # drawn as the mirror image of
CARGO = ("Bay8C9196", "Bay5C5148", "Bay2A2E34")  # panels, floor and bulkhead of the load space, seen whole with the leaves open
CABIN = ("Bay414D59", "Bay252D38", "BayB7252C", "Bay9EAAB6", "Bay95E6F5", "Bay272A30", *CARGO)
LINING = ("Bay242932", "Bay1C2026")
BEHIND = (*LINING, "Bay8C9196")  # sheets that lie against the back of the outside
OUTSIDE = ("paint", "Bay1A1C1F", "Bay0E0F12", "onyx")
SINK = .6  # cm they stand back from it
FAR_SINK = 4  # the same in the two far levels, whose skin moves by some centimetres
BELT = 108  # cm: above it all of the inside stays, or the sky shows through the roof from below
STEERING = "Bay272A30"
KEEP_LAMPS = True  # the walls of the tail pocket are narrower than the grid of the look for hidden faces
OPEN_FAR = [("Rear-1", "Rear1"), ("Porta_TE", "Porta_TD")]  # missions load the van in view of everybody: its room stays in the far levels
FAR_STAYS = (("Body", "Bay0E0F12"), *((p, "paint") for p in ("Body", "Hood", "Front-1", "Front1", "Rear-1", "Rear1", "Porta_TE", "Porta_TD")))  # the mesh behind the slats of the grille, and small faces of the skin whose loss left dark thorns along the bonnet
LEAVES = ("Porta_TE", "Porta_TD")


def fit(part, slot, p, pivot):
    """The loader corrects nothing on the van: its file already holds the final place, with the steering wheel in its own slot."""
    return p, np.zeros(len(p), bool)


def steady(m, slots, parts):
    """The high lamp on the left leaf is a brake lamp: it lights with the others."""
    if "LampBrake" not in slots:
        slots.append("LampBrake")
    high = (m["slot"] == slots.index("ruby")) & (m["part"] == parts.index("Porta_TE"))
    m["slot"][high] = slots.index("LampBrake")
    # the wall of the load space runs .6 cm behind the old lens round the corner: it makes room for the pocket
    centre = m["p"].mean(1)
    lens = np.flatnonzero((m["slot"] == slots.index("ruby")) & (m["part"] == parts.index("Body")) & (centre[:, 0] < -205))
    share = np.random.default_rng(0).dirichlet((1, 1, 1), 40)
    points = (share @ m["p"][lens]).reshape(-1, 3)
    inward = -np.repeat(m["n"][lens].mean(1), 40, 0)
    wall = np.flatnonzero((m["slot"] == slots.index("Bay8C9196")) & (m["part"] == parts.index("Body")) & (np.abs(centre[:, 1]) > 80) & (centre[:, 0] < -200))
    p = m["p"][wall]
    far, near = cKDTree(points).query(p.reshape(-1, 3))
    way = inward[near] / np.linalg.norm(inward[near], axis=1, keepdims=True)
    m["p"][wall] = p + (way * np.clip(2 - far, 0, None)[:, None]).reshape(p.shape)
    return int((far < 2).sum())


def alone(m, slots, parts):
    """The number plate and the handle stand on the left leaf only, the fuel flap on one side of the body."""
    x, y, z = m["p"].mean(1).T
    flap = (m["part"] == parts.index("Body")) & (x > -172) & (x < -118) & (np.abs(y) > 80) & (z > 80) & (z < 118)
    return (flap | np.isin(m["part"], [parts.index(k) for k in LEAVES])) & (m["slot"] == slots.index("paint"))


def budget(part, slot):
    """Group, share of the faces kept in LOD0, error in cm, whether its border may not move, and the angle of its creases (None keeps the drawn normals)."""
    if part.startswith("Roda_"):
        return "tyre" if slot == "rubber" else "rim", 1, 0, True, None
    if slot.startswith("Lamp"):
        return ("lamp", .4, .1, True, None) if part in LEAVES else ("lamp", 1, 0, True, None)
    if slot in ("window", "glass"):
        return "pane", .5, .1, True, None
    if slot == STEERING:
        return "steering", 1, 0, True, None
    if slot == "Bay9EAAB6" and part.startswith("Front"):
        return "mirror", .4, .15, True, 40
    if part.startswith("Bay."):
        return "engine", .7, .2, False, 30
    if slot in CARGO:
        return "cargo", .35, .3, True, 40
    if slot in LINING:
        return "lining", .3, .3, False, 40
    if slot in CABIN:
        return "cabin", .5, .4, False, 40
    if slot == "Bay15181C" and part == "Body":
        return "arch", .4, .3, True, 40
    if slot == "Bay131920" and part == "Body":
        return "trim", 1, 0, True, None  # its edge crosses the round arch without sharing points: any reduction opens a slit
    if slot != "paint":
        return "trim", .4, .25, True, None
    return "skin", .5, .12, True, None


SIZE = 2048  # pixels of the drawn atlas
# texels per centimetre against the average of the car
DENSITY = dict(lamp=2.2, rim=1.7, tyre=1.1, steering=1.4, skin=1., trim=1.1, arch=.5, mirror=1., pane=.3, cabin=.8, cargo=.5, engine=.6, lining=.2)
DOORS = ("Front-1", "Front1")
# level, share of the faces, error in cm, weight of the normals, visibility grid in cm (0 keeps the inside) and cells a face must win
LEVELS = [("LOD1", .5, .8, .3, 0, 0), ("LOD2", .15, 2.5, .5, 2, 2), ("LOD3", .045, 4.8, 1., 3, 3)]
STRETCH = 40  # weight of the texture, in cm for the whole atlas
