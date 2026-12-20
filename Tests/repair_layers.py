"""Compare the repair overlay against a 60 Hz GASP run in the same TestZone fixture."""
import sys
from pathlib import Path

import numpy as np

from screwdriver import repair_frames


def sample(folder):
    rows = np.array([[age, *bone("hand_l"), *bone("hand_r"), *bone("pelvis"),
                      *bone("foot_l"), *bone("foot_r")] for age, _, bone in repair_frames(folder)])
    if len(rows) != 360 or not np.isfinite(rows).all() or not np.allclose(np.diff(rows[:, 0]), 1/60, atol=.001):
        raise ValueError("Expected 360 consecutive repair frames at 60 Hz")
    return rows


def span(rows, start, end, columns):
    points = rows[(rows[:, 0] >= start) & (rows[:, 0] <= end), columns]
    return np.linalg.norm(points[:, None] - points[None, :], axis=2).max()


def compare(before, after):
    if not np.allclose(before[:, 0], after[:, 0], atol=.001):
        raise ValueError("Mismatched phases")
    if np.max(np.abs(before[:, 7:] - after[:, 7:])) > .1:
        raise ValueError("Overlay changed the pelvis or foot supports")
    for name, start, end, cols in [
        ("brace", 1., 4.75, slice(1, 4)),
        ("first fastener", 1., 1.78, slice(4, 7)),
        ("second fastener", 3.92, 5.17, slice(4, 7)),
    ]:
        a, b = [span(run, start, end, cols) for run in (before, after)]
        print(f"{name} wrist travel (max separation): {a:.2f} -> {b:.2f} cm")
        if b >= a:
            raise ValueError(f"No improvement in {name}")
    print("SHADYPORT_TEST PASS repair_layers")


if __name__ == "__main__":
    compare(sample(Path(sys.argv[1])), sample(Path(sys.argv[2])))
