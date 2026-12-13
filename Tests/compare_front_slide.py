"""Compare a 60 Hz LocomotionTest capture (log or CSV) with the approved slide."""
import csv
import math
from pathlib import Path
import sys

REFERENCE = Path(__file__).resolve().parents[1] / "Docs/Identidade/DeslizeFrontal/Trajetoria.csv"


def samples(path):
    rows = []
    for line in path.read_text(encoding="utf-8-sig").splitlines():
        if "frontal=" in line:
            line = line.split("frontal=", 1)[1]
        elif not line.startswith("0."):
            continue
        row = tuple(map(float, next(csv.reader([line]))))
        if len(row) != 18 or not all(map(math.isfinite, row)):
            raise ValueError(f"Invalid frame in {path}")
        rows.append(row)
    return rows


def compare(path, before=None):
    expected, actual = samples(REFERENCE), samples(path)
    if len(actual) != len(expected) or len(expected) != 36:
        raise ValueError(f"Expected 36 frames at 60 Hz, got {len(actual)}")
    travel = max(abs(a[1]-b[1]) for a, b in zip(actual, expected))
    speed = max(abs(a[2]-b[2]) for a, b in zip(actual, expected))
    timing = max(abs(a[0]-b[0]) for a, b in zip(actual, expected))
    # Bone evaluation can lag the movement tick. Match all five joints to a single
    # neighbouring frame, never individual joints to different times.
    def pose_error(a, b):
        return max(math.dist(a[i:i+3], b[i:i+3]) for i in range(3, 18, 3))
    exact = [pose_error(a, b) for a, b in zip(actual, expected)]
    nearest = [min(pose_error(row, ref) for ref in expected[max(0,i-1):i+2])
               for i, row in enumerate(actual)]
    if before:
        # Keep the original as the authority for root motion. Only accept alternate
        # joint samples actually seen in the unmodified run at this same time.
        original = samples(before)
        if len(original) != len(expected) or any(row[:3] != ref[:3] for row,ref in zip(original,expected)):
            raise ValueError("The baseline must use the same path and fixed step")
        nearest = [min(error, pose_error(row, old)) for error,row,old in zip(nearest,actual,original)]
    print(f"36 frames, travel {travel:.2f} cm, speed {speed:.2f} cm/s, "
          f"pose max {max(exact):.2f} cm, unmatched deviation {max(nearest):.2f} cm")
    if timing > .0002 or travel > .1 or speed > .1 or max(nearest) > 2.:
        raise SystemExit("Slide differs from the reference. Review the capture.")


if __name__ == "__main__":
    compare(Path(sys.argv[1]), Path(sys.argv[2]) if len(sys.argv)>2 else Path(__file__).parent / "Fixtures/Locomotion/FrontBefore8065.csv")
