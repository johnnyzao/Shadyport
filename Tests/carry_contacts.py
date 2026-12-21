"""Reproduce the worst contact per profile and object with the original skin and prop.

python -B Tests/carry_contacts.py <capture> <skin --frames csv> <new output folder>
The subset is diagnostic only. It cannot certify coverage or a collision-free run.
"""
import argparse
import csv
import math
from pathlib import Path
import shutil
import struct
import subprocess
import sys

from shadyport_output import capture_directory


def select(report):
    worst = {}
    with report.open(encoding="utf-8-sig", newline="") as stream:
        for row in csv.DictReader(stream):
            depth = float(row["depth_cm"])
            if not math.isfinite(depth):
                raise ValueError(row)
            if depth <= 1.2:
                continue
            key = int(row["design"]), row["contact"].split("->")[-1]
            if key not in worst or depth > float(worst[key]["depth_cm"]):
                worst[key] = row
    if not worst:
        raise ValueError("No contacts above 1.2 cm to reproduce")
    return sorted(worst.values(), key=lambda row: int(row["frame"]))


def extract(folder, rows, out):
    out.mkdir(parents=True, exist_ok=False)
    shutil.copyfile(folder / "skin_topology.txt", out / "skin_topology.txt")
    frames = {int(row["frame"]) for row in rows}
    size = (folder / "skin.bin").stat().st_size
    with (folder / "skin.bin").open("rb") as source, (out / "skin.bin").open("wb") as target:
        for frame in range(max(frames) + 1):
            start = source.tell()
            case, design, age, _, count = struct.unpack("<16s4f", source.read(32))
            props = [source.read(72) for _ in range(int(count))]
            for width in (12, 48):
                n, = struct.unpack("<f", source.read(4))
                if not n.is_integer() or n <= 0:
                    raise ValueError((frame, n))
                source.seek(int(n) * width, 1)
            end = source.tell()
            if end > size:
                raise EOFError(frame)
            if frame not in frames:
                continue
            for row in rows:
                if int(row["frame"]) == frame and (
                    case.rstrip(b"\0").decode() != row["case"] or design != int(row["design"])
                    or abs(age - float(row["seconds"])) > 1e-5
                ):
                    raise ValueError(f"CSV and capture disagree at frame {frame}")
            for prop in props:
                name = prop[:32].rstrip(b"\0").decode()
                if not name.replace("_", "").isalnum():
                    raise ValueError(name)
                path = f"prop_{name}.txt"
                if not (out / path).exists():
                    shutil.copyfile(folder / path, out / path)
            source.seek(start)
            target.write(source.read(end - start))
    with (out / "selected.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0].keys())
        writer.writeheader()
        writer.writerows(rows)
    for row in rows:
        print(row["design"], row["case"], row["contact"], f'{float(row["depth_cm"]):.4f} cm', flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("report", type=Path)
    parser.add_argument("output", type=capture_directory)
    parser.add_argument("--extract-only", action="store_true")
    args = parser.parse_args()
    extract(args.folder, select(args.report), args.output)
    if not args.extract_only:
        sys.exit(subprocess.call([sys.executable, "-B", str(Path(__file__).with_name("skin.py")), str(args.output)]))
