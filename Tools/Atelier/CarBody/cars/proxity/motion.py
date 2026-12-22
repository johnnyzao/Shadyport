"""How the doors of the van move. The notes for the loader, the pictures and the clearance test all read these numbers.
Game centimetres and degrees, travel goes from 0 to 1. Yaw as in the game: positive turns the nose towards +y."""
import numpy as np

HINGED = {"Front-1": 60.0, "Front1": -60.0, "Porta_TE": 112.0, "Porta_TD": -112.0}
OUT, BACK, FIRST = 9.0, 84.0, 0.22  # sideways, along the car, part of the travel spent going out


def smooth(t):
    t = np.clip(t, 0, 1)
    return t * t * (3 - 2 * t)


def at(part, travel):
    """(offset, yaw) of a moving part."""
    if part in ("Rear-1", "Rear1"):
        side = -1 if part.endswith("-1") else 1
        return np.array([-BACK * smooth((travel - FIRST * .6) / (1 - FIRST * .6)), side * OUT * smooth(travel / FIRST), 0.]), 0.
    return np.zeros(3), HINGED.get(part, 0.) * travel
