"""Check the rotation step across the visible repair wrist on the 60 Hz fixture."""
from pathlib import Path
import sys

import numpy as np

from screwdriver import repair_frames


def measure(folder):
    samples = []
    for age, bones in repair_frames(folder, rotations=True):
        if .5 <= age <= 5.5:
            chain = [bones[key] for key in ("lowerarm_r", "lowerarm_twist_02_r", "lowerarm_twist_01_r", "hand_r")]
            samples.append([np.degrees((a.inv() * b).magnitude()) for a, b in zip(chain, chain[1:])])
    if len(samples) < 299:
        raise ValueError("Incomplete working phase")
    peaks = np.max(samples, axis=0)
    print("Peak rotation steps from elbow to hand (degrees)", peaks.round(2))
    if not np.isfinite(peaks).all() or peaks[-1] > 25 or max(peaks[:2]) > 20:
        raise ValueError("Excessive rotation concentrated at a single joint")
    print("SHADYPORT_TEST PASS repair_wrist")


if __name__ == "__main__":
    measure(Path(sys.argv[1]))
