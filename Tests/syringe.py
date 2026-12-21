"""Measure both wrists in a 4 s ERGB v2 syringe clip using the study rig bind pose.

Obtain the bind pose with Tools/Atelier/Gesture11Ref.py or use the equivalent
reference exported by the GASP baker. World rotations use Unreal's XYZW order.
"""
import argparse
import json
import math
from pathlib import Path
import struct
import sys

import numpy as np


HEADER = struct.Struct("<4sIIIff")
CONTACTS = 6
ROOT = Path(__file__).resolve().parents[1]
CLIPS = ROOT / "Assets/Characters/Motion/Downed"


def read_clip(path):
    data = path.read_bytes()
    magic, version, bones, frames, hz, duration = HEADER.unpack_from(data)
    if (magic, version, bones, frames, hz, duration) != (b"ERGB", 2, 88, 241, 60., 4.):
        raise ValueError(f"{path.name}: expected ERGB v2, 88 bones, 241 frames at 60 Hz")
    names = []
    pos = HEADER.size
    for _ in range(bones):
        length, = struct.unpack_from("<H", data, pos)
        pos += 2
        if not 0 < length < 128 or pos + length > len(data):
            raise ValueError(f"{path.name}: invalid bone name")
        names.append(data[pos:pos + length].decode("ascii"))
        pos += length

    width = 4 + bones * 4 + CONTACTS
    if len(set(names)) != bones or (len(data) - pos) != width * frames * 4:
        raise ValueError(f"{path.name}: duplicated bone name or invalid frame length")
    values = np.frombuffer(data, dtype="<f4", offset=pos).reshape(frames, width).astype(float)
    if not np.all(np.isfinite(values)):
        raise ValueError(f"{path.name}: non-finite frame value")
    times = np.arange(frames) / hz
    if not np.allclose(values[:, 0], times, atol=1e-5, rtol=0):
        raise ValueError(f"{path.name}: invalid frame times")
    pose = values[:, 4:-CONTACTS].reshape(frames, bones, 4)
    if not np.allclose(np.linalg.norm(pose, axis=2), 1., atol=1e-3, rtol=0):
        raise ValueError(f"{path.name}: invalid quaternion length")
    return names, times, pose


def mul(a, b):
    av, aw = a[:3], a[3]
    bv, bw = b[:3], b[3]
    return np.r_[aw * bv + bw * av + np.cross(av, bv), aw * bw - av @ bv]


def inverse(q):
    return q * [-1, -1, -1, 1]


def rotate(q, v):
    cross = 2 * np.cross(q[:3], v)
    return v + q[3] * cross + np.cross(q[:3], cross)


def unit(v):
    norm = np.linalg.norm(v)
    if not np.isfinite(norm) or norm < 1e-8:
        raise ValueError("Degenerate direction in the bind pose")
    return v / norm


def wrap(degrees):
    return (degrees + 180.) % 360. - 180.


def angles(side, pose, names, bind):
    forearm, hand, middle, thumb = (
        f"{bone}_{side}" for bone in ("lowerarm", "hand", "middle_01", "thumb_01")
    )
    if bind[hand]["parent"] != forearm:
        raise ValueError(f"Unexpected parent of {hand}: {bind[hand]['parent']}")
    forearm_ref, hand_ref, middle_ref, thumb_ref = (
        np.array(bind[n]["position"], float) for n in (forearm, hand, middle, thumb)
    )
    axis = unit(hand_ref - forearm_ref)
    h0 = unit(middle_ref - hand_ref)
    palm = unit(np.cross(axis, thumb_ref - hand_ref))
    across = unit(np.cross(palm, axis))
    qforearm, qhand = (unit(np.array(bind[b]["world"], float)) for b in (forearm, hand))

    for track in pose[:, names.index(hand)]:
        # Bind-space delta of the hand with the motion of the forearm factored out.
        delta = mul(mul(qforearm, unit(track)), inverse(qhand))
        h = rotate(delta, h0)
        flex = math.atan2(h @ across, h @ axis) - math.atan2(h0 @ across, h0 @ axis)
        deviation = math.asin(np.clip(h @ palm, -1., 1.)) - math.asin(np.clip(h0 @ palm, -1., 1.))
        twist = 2 * math.atan2(delta[:3] @ axis, delta[3])
        bend = math.acos(np.clip(axis @ h, -1., 1.))
        yield [wrap(math.degrees(v)) for v in (flex, deviation, twist, bend)]


def check_elbow(pose, names, bind):
    """A bent arm can satisfy the flexion limit while the forearm spins around its axis."""
    upper, lower, hand = "upperarm_r", "lowerarm_r", "hand_r"
    # Rua_M visible bind plane, cross(elbow - shoulder, wrist - elbow) converted
    # to UE axes. The study rig drives it but has a different rest-plane normal.
    hinge = unit(np.array([.79454812, .05739366, -.60448264]))
    axis = {n: rotate(inverse(np.array(bind[n]["world"])), hinge) for n in (upper, lower)}
    chain = []
    bone = lower
    while bone in names:
        chain.append(names.index(bone))
        bone = bind[bone]["parent"]
    errors, steps, bends = [], [], []
    previous = None
    for frame in pose:
        local = unit(frame[names.index(lower)])
        errors.append(math.degrees(math.acos(np.clip(axis[upper] @ rotate(local, axis[lower]), -1., 1.))))
        arm = unit(np.array(bind[lower]["offset"]))
        fore = rotate(local, unit(np.array(bind[hand]["offset"])))
        bends.append(math.degrees(math.acos(np.clip(arm @ fore, -1., 1.))))
        world = np.array([0., 0., 0., 1.])
        for k in reversed(chain):
            world = mul(world, frame[k])
        world = unit(world)
        if previous is not None:
            steps.append(math.degrees(2 * math.acos(min(1., abs(previous @ world)))))
        previous = world
    print(f"  elbow: flexion {max(bends):.3f}, hinge mismatch {max(errors):.3f}, "
          f"forearm step {max(steps):.3f} degrees")
    # Regression thresholds for the approved 60 Hz take, including the downed seams.
    return max(bends) > 145 or max(errors) > 1 or max(steps) > 15


def check(path, bind, expected_names):
    names, times, pose = read_clip(path)
    if names != expected_names:
        raise ValueError(f"{path.name}: bone list differs from syringe.bin")
    contact = (times >= 1.35) & (times <= 3.0)
    failed = False
    print(f"{path.name}: {len(times)} poses a 60 Hz")
    if path.name == "syringe_gasp.bin":
        failed |= check_elbow(pose, names, bind)
        grip = np.fromfile(path.with_name("syringe_gasp_grip.bin"), "<f4").reshape(241, 7)
        if not np.isfinite(grip).all() or not np.allclose(np.linalg.norm(grip[:, 3:], axis=1), 1., atol=1e-4):
            raise ValueError("Invalid hand-relative grip track")
    for side in "rl":
        values = np.array(list(angles(side, pose, names, bind)))
        for window, mask, limits in (
            ("contacto", contact, (25., 15., 95.)),
            ("resto", ~contact, (45., 25., 95.)),
        ):
            results = []
            for axis, name in enumerate(("flexão", "desvio", "pronação", "ângulo antebraço-mão")):
                samples = np.abs(values[mask, axis])
                worst = int(samples.argmax())
                limit = limits[axis] if axis < len(limits) else math.inf
                bad = int(np.count_nonzero(samples > limit + 1e-4))
                failed |= bad > 0
                suffix = f" ({bad} fora de ±{limit:g}°)" if bad else ""
                results.append(f"{name} {samples[worst]:.2f}° aos {times[mask][worst]:.3f}s{suffix}")
            print(f"  punho {side} / {window}: " + ", ".join(results))
    print(f"SHADYPORT_TEST {'FAIL' if failed else 'PASS'} syringe_wrists {path.name}")
    return failed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ref", default=ROOT / "Tools/Atelier/StudyRig.json",
                        type=Path, help="Skeleton reference of the studies, as JSON")
    parser.add_argument("clips", nargs="*", type=Path, default=[CLIPS / "syringe_gasp.bin"])
    args = parser.parse_args()
    try:
        bind = json.loads(args.ref.read_text(encoding="utf-8-sig"))
        old_names, _, _ = read_clip(CLIPS / "syringe.bin")
        results = [check(path, bind, old_names) for path in args.clips]
        return int(any(results))
    except (OSError, ValueError, KeyError, struct.error) as error:
        print(f"SHADYPORT_TEST FAIL syringe_wrists: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
