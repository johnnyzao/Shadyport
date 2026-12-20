"""Measure cash pickup and deposit from a cash_cycle.py --skin capture.

The bundle is an oriented box (7 x 15 cm and the recorded stack height).
Palm and fingertip gaps are reported separately. Contact can occur at either.
The bundle remains visible as it settles into the bag after the fingers release.
Arm-to-trunk depth uses the same inset reference ellipses as pele.py.
Both are approximations for review alongside the rendered frames.
"""

import argparse
from collections import defaultdict
import csv
import math
import mmap
from pathlib import Path
import struct
import sys

import numpy as np

from shadyport_output import capture_directory


HEADER = struct.Struct("<16s4f")
COUNT = struct.Struct("<f")
TOL = 1.2
SPINE = ("pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01")
SIDES = ("l", "r")


def topology(folder):
    names, positions, vertex_bones, vertices = [], [], [], []
    with (folder / "skin_topology.txt").open(encoding="utf-8-sig") as source:
        header, count = source.readline().split()
        if header != "bones":
            raise ValueError("Invalid skin topology header")
        for line in source:
            name, number, *xyz = line.split()
            if name == "v":
                vertex_bones.append(int(number))
                vertices.append(list(map(float, xyz)))
            else:
                names.append(name)
                positions.append(list(map(float, xyz)))
    bind, points = np.array(positions), np.array(vertices)
    if len(names) != int(count) or bind.shape != (len(names), 3) or points.shape != (len(vertices), 3):
        raise ValueError("Invalid skin topology dimensions")
    if not vertex_bones or min(vertex_bones) < 0 or max(vertex_bones) >= len(names):
        raise ValueError("Invalid skin vertex bone")
    return {name: index for index, name in enumerate(names)}, bind, np.array(names)[vertex_bones], points


def frames(folder, vertex_count, bone_count, selected):
    with (folder / "skin.bin").open("rb") as source:
        if not source.seek(0, 2):
            raise ValueError("Empty skin capture")
        with mmap.mmap(source.fileno(), 0, access=mmap.ACCESS_READ) as data:
            offset = 0
            while offset < len(data):
                name, step, age, _, items = HEADER.unpack_from(data, offset)
                if not items.is_integer() or items < 0 or not step.is_integer():
                    raise ValueError(f"Invalid frame header at byte {offset}")
                offset += HEADER.size + int(items) * 72
                if COUNT.unpack_from(data, offset)[0] != vertex_count:
                    raise ValueError(f"Skin topology mismatch at {age:.5f}s")
                offset += COUNT.size
                points = np.frombuffer(data, "<f4", vertex_count * 3, offset).reshape(-1, 3)[selected]
                offset += vertex_count * 12
                if COUNT.unpack_from(data, offset)[0] != bone_count:
                    raise ValueError(f"Skin bone count mismatch at {age:.5f}s")
                offset += COUNT.size
                matrices = np.frombuffer(data, "<f4", bone_count * 12, offset).reshape(-1, 4, 3).copy()
                offset += bone_count * 48
                yield name.rstrip(b"\0").decode(), int(step), age, points, matrices


def rotation(quat):
    x, y, z, w = quat / np.linalg.norm(quat)
    return np.array([[1 - 2 * (y*y + z*z), 2 * (x*y - z*w), 2 * (x*z + y*w)],
                     [2 * (x*y + z*w), 1 - 2 * (x*x + z*z), 2 * (y*z - x*w)],
                     [2 * (x*z - y*w), 2 * (y*z + x*w), 1 - 2 * (x*x + y*y)]])


def palm_contact(points, centre, quat, height):
    face = np.abs((points - centre) @ rotation(quat)) - [3.5, 7.5, height / 2]
    return np.linalg.norm(np.maximum(face, 0), axis=1).min(), max(0., -face.max(axis=1).min())


def trunk_bands(points, names, bind, index):
    z = bind[[index[name] for name in SPINE], 2]
    trunk = np.isin(names, ("root", *SPINE[:-1])) | np.char.startswith(names, "clavicle")
    limits = np.linspace(z[0] - 12, z[-1], 15)
    bands = []
    for low, high in zip(limits, limits[1:]):
        samples = points[trunk & (points[:, 2] >= low) & (points[:, 2] < high), :2]
        if len(samples) < 20:
            continue
        bottom, top = np.quantile(samples, [.03, .97], axis=0)
        height = (low + high) / 2
        radii = (top - bottom) * .425
        if min(radii) > 0:
            bands.append((index[SPINE[np.argmin(abs(z[:-1] - height))]], low, high, (top + bottom) / 2, radii))
    if not bands:
        raise ValueError("Missing skin samples for trunk")
    return bands


def trunk_depth(points, bands, matrices):
    depth = np.zeros(len(points))
    for bone, low, high, centre, radii in bands:
        transform = matrices[bone]
        rest = (points - transform[3]) @ np.linalg.inv(transform[:3])
        within = (rest[:, 2] >= low) & (rest[:, 2] <= high)
        radius = np.linalg.norm((rest[within, :2] - centre) / radii, axis=1)
        depth[within] = np.maximum(depth[within], (1 - radius) * min(radii))
    return depth


def arm_indices(names, index):
    palm, arm, upper, joints = {}, {}, {}, {}
    for side in SIDES:
        palm[side] = (names == f"hand_{side}") | (np.char.endswith(names, f"_metacarpal_{side}"))
        bones = np.char.endswith(names, f"_{side}")
        upper[side] = bones & np.char.startswith(names, "upperarm")
        arm[side] = upper[side] | (bones & np.char.startswith(names, "lowerarm"))
        joints[side] = [index[f"{bone}_{side}"] for bone in ("upperarm", "lowerarm", "hand")]
        if not palm[side].any() or not arm[side].any():
            raise ValueError(f"Missing visible arm or palm samples for side {side}")
    return palm, arm, upper, joints


def analyze(folder, weight_min):
    index, bind, names, rest = topology(folder)
    bands = trunk_bands(rest, names, bind, index)
    timing = folder / 'cadence.txt'
    phases = {}
    if timing.exists():
        for line in timing.read_text(encoding="utf-8-sig").splitlines():
            stamp, phase = map(float, line.split())
            phases[stamp] = phase
    digits = np.array([name.startswith(('thumb_', 'index_', 'middle_', 'ring_', 'pinky_')) for name in names])
    keep = (digits | np.char.startswith(names, "upperarm") | np.char.startswith(names, "lowerarm")
            | np.char.startswith(names, "hand_") | (np.char.find(names, "_metacarpal_") >= 0))
    palm, arm, upper, joints = arm_indices(names[keep], index)
    hand = {s: palm[s] | (digits[keep] & np.char.endswith(names[keep], '_'+s)) for s in SIDES}
    rows = []
    previous = None
    with (folder / "cash.txt").open(encoding="utf-8-sig") as cash:
        skin = frames(folder, len(rest), len(bind), keep)
        for frame, (sample, pose) in enumerate(zip(cash, skin, strict=True)):
            values = np.array(list(map(float, sample.split())))
            case, step, time, points, matrices = pose
            if len(values) != 18 or not np.isfinite(values).all() or abs(values[0] - time) > 0.00002:
                raise ValueError(f"Cash and skin timestamps or record widths disagree at frame {frame}")
            if not np.isfinite(points).all() or not np.isfinite(matrices).all():
                raise ValueError(f"Nonfinite pose at frame {frame}")
            _, amount, weight, height = values[:4]
            phase = phases.get(values[0])
            if phases and case == 'withdraw' and amount and phase is None:
                raise ValueError(f"No phase for visible withdrawal at {time}")
            # In the approved take the fingers release between frames 97 and 98.
            released = phase is not None and phase*151 > 97.5
            row = dict(phase=phase, frame=frame, action=case, step=step+1, seconds=time, amount=int(amount), weight=weight,
                       contact=bool(amount and weight >= weight_min and not released))
            if previous is not None and time <= previous["seconds"]:
                raise ValueError(f"Non-increasing time at frame {frame}")
            if case not in ("deposit", "withdraw") or amount < 0 or not 0 <= weight <= 1:
                raise ValueError(f"Invalid cash animation state at frame {frame}")
            if amount and (height <= 0 or not np.linalg.norm(values[7:11])):
                raise ValueError(f"Invalid visible bundle at frame {frame}")
            row["sample_interval_s"] = time - previous["seconds"] if previous is not None else None
            depth = trunk_depth(points, bands, matrices)
            for side in SIDES:
                bones = joints[side]
                shoulder, elbow, wrist = np.einsum("ni,nij->nj", bind[bones], matrices[bones, :3]) + matrices[bones, 3]
                upper_vector = elbow - shoulder
                lower_vector = wrist - elbow
                lengths = np.linalg.norm(upper_vector) * np.linalg.norm(lower_vector)
                if lengths <= 1e-8:
                    raise ValueError(f"Collapsed arm at frame {frame}")
                angle = math.degrees(math.acos(np.clip(upper_vector @ lower_vector / lengths, -1, 1)))
                # Exclude the proximal upper arm, which naturally connects to the trunk.
                projection = (points[upper[side]] - shoulder) @ upper_vector / (upper_vector @ upper_vector)
                arm_mask = arm[side].copy()
                arm_mask[upper[side]] = projection >= .35
                row[f"trunk_{side}_cm"] = depth[arm_mask | palm[side]].max()
                row[f"elbow_{side}_deg"] = angle
                row[f"elbow_{side}_cm"] = elbow
                if previous is not None and row["step"] == previous["step"]:
                    row[f"elbow_step_{side}_cm"] = np.linalg.norm(elbow - previous[f"elbow_{side}_cm"])
                    row[f"elbow_step_{side}_deg"] = abs(angle - previous[f"elbow_{side}_deg"])
                else:
                    row[f"elbow_step_{side}_cm"] = row[f"elbow_step_{side}_deg"] = None
                gap, intrusion = palm_contact(points[palm[side]], values[4:7], values[7:11], height) if amount else (None, None)
                gap_hand, depth_hand = palm_contact(points[hand[side]], values[4:7], values[7:11], height) if amount else (None, None)
                row[f"hand_gap_{side}_cm"], row[f"hand_depth_{side}_cm"] = gap_hand, depth_hand
                row[f"palm_gap_{side}_cm"], row[f"cash_depth_{side}_cm"] = gap, intrusion
            rows.append(row)
            previous = row
    if not rows or not any(row["contact"] for row in rows):
        raise ValueError("No visible loaded grip frames; check the capture and weight threshold")
    return rows


def report(rows):
    groups = defaultdict(list)
    failures = []
    missing = []
    for row in rows:
        groups[(row["step"], row["action"])].append(row)
    for (step, action), series in groups.items():
        loaded = [row for row in series if row["contact"]]
        if not loaded:
            missing.append(step)
        print(f"Step {step:2} {action} | {len(series)} frames, {len(loaded)} loaded with cash visible")
        grip_side = "l" if action == "withdraw" else "r"
        metrics = (
            ("hand_gap", "cm", loaded, "hand gap including fingers"),
            ("hand_depth", "cm", loaded, "hand inside cash box"),
            ("palm_gap", "cm", loaded, "palm gap"),
            ("cash_depth", "cm", loaded, "palm inside cash box"),
            ("trunk", "cm", series, "arm/palm inside trunk"),
            ("elbow", "deg", series, "elbow flexion"),
            ("elbow_step", "cm", series, "elbow travel per sample"),
            ("elbow_step", "deg", series, "elbow flexion change per sample"),
        )
        for kind, unit, samples, label in metrics:
            for side in SIDES:
                key = f"{kind}_{side}_{unit}"
                valid = [row for row in samples if row[key] is not None]
                if valid:
                    worst = max(valid, key=lambda row: row[key])
                    print(f"  {side.upper()} {label}: {worst[key]:.2f} {unit} at {worst['seconds']:.5f}s")
                    limit = {"hand_gap": TOL if side == grip_side else math.inf, "hand_depth": TOL, "trunk": TOL, "elbow": 146}.get(kind, math.inf)
                    if worst[key] > limit:
                        failures.append((step, key, worst[key]))
    return failures, missing


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--csv", type=capture_directory, help="Write sampled measurements to a CSV within output/")
    parser.add_argument("--action", choices=("withdraw", "deposit"), help="Report and check only the selected action")
    parser.add_argument("--weight-min", type=float, default=.95, help="Minimum IK weight for the loaded contact window")
    parser.add_argument("--check", action="store_true",
                        help="Check loaded left grip in withdrawal, right grip in deposit, arm/trunk depth and elbow flexion")
    args = parser.parse_args()
    if not 0 < args.weight_min <= 1:
        parser.error("--weight-min must be in (0, 1]")
    try:
        rows = analyze(args.folder, args.weight_min)
        if args.action:
            rows = [row for row in rows if row["action"] == args.action]
        if not rows:
            raise ValueError("No matching action frames")
        failures, missing = report(rows)
        if args.csv:
            args.csv.parent.mkdir(parents=True, exist_ok=True)
            fields = [key for key in rows[0] if key not in ("elbow_l_cm", "elbow_r_cm")]
            with args.csv.open("x", encoding="utf-8", newline="") as output:
                writer = csv.DictWriter(output, fields, extrasaction="ignore")
                writer.writeheader()
                writer.writerows(rows)
    except (OSError, ValueError, KeyError, struct.error, np.linalg.LinAlgError) as error:
        print(f"SHADYPORT_TEST ERROR cadence_skin: {error}", file=sys.stderr)
        return 2
    print(f"{len(rows)} matched cash and skin frames")
    if args.check:
        if failures:
            for step, metric, value in failures:
                print(f"  Over limit at step {step}: {metric} = {value:.2f}")
            print(f"SHADYPORT_TEST FAIL cadence_skin: {len(failures)} step/metric limits exceeded")
            return 1
        if missing:
            print(f"SHADYPORT_TEST INCOMPLETE cadence_skin: no loaded contact samples in steps {missing}")
            return 3
        print("SHADYPORT_TEST PASS cadence_skin")
    return 0


if __name__ == "__main__":
    sys.exit(main())
