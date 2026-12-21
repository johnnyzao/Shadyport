"""Check the screwdriver centreline, in addition to Tests/skin.py's skin contact.
Run on the -PoseRepair -PoseSkin=<folder> export. Unreal units are cm.
"""
import struct
import sys
from pathlib import Path

import numpy as np
from scipy.spatial.transform import Rotation


def unit(v):
    return v / np.linalg.norm(v)


def repair_frames(folder, *, rotations=False):
    lines = (folder / "skin_topology.txt").read_text().splitlines()
    bones = [row.split() for row in lines[1:1 + int(lines[0].split()[1])]]
    indices = {b[0]: i for i, b in enumerate(bones)}
    bind = np.array([b[2:5] for b in bones], dtype=float)
    data = (folder / "skin.bin").read_bytes()
    offset = 0
    while offset < len(data):
        case = data[offset:offset+16].split(b"\0")[0]
        _, age, _, count = struct.unpack_from("<4f", data, offset + 16)
        offset += 32
        driver = None
        for _ in range(int(count)):
            if data[offset:offset+32].split(b"\0")[0] == b"SM_RepairKit":
                driver = np.array(struct.unpack_from("<10f", data, offset+32))
            offset += 72
        offset += 4 + 12 * int(struct.unpack_from("<f", data, offset)[0])
        n = int(struct.unpack_from("<f", data, offset)[0])
        matrices = np.frombuffer(data, "<f4", n*12, offset+4).reshape(n, 4, 3)
        offset += 4 + 48*n
        if case != b"repair":
            continue
        def bone(name, indices=indices, bind=bind, matrices=matrices):
            i = indices[name]
            return bind[i] @ matrices[i, :3] + matrices[i, 3]

        if rotations:
            yield age, {name: Rotation.from_matrix(matrices[indices[name], :3].T)
                        for name in ("lowerarm_r", "lowerarm_twist_02_r", "lowerarm_twist_01_r", "hand_r")}
        else:
            yield age, driver, bone


def measure(folder):
    for age, driver, position in repair_frames(folder):
        if driver is None:
            if .3 < age < 5.7:
                raise ValueError(f"Missing screwdriver at {age:.3f}s")
            continue

        def bone(name):
            return position(name + "_r")

        wrist = bone("hand")
        middle = bone("middle_01")
        normal = unit(np.cross(middle-wrist, bone("index_01")-bone("pinky_01")))
        axis = Rotation.from_quat(driver[3:7]).as_matrix()[:, 2]
        handle = driver[:3] - 6.5 * axis
        # Both ends of the 11 cm handle must stay on the finger side of the palm.
        clearance = (handle-middle) @ normal - 5.5 * abs(axis @ normal)
        yield age, clearance, (bone("middle_03")-handle) @ normal, axis[2]


def main(folder):
    frames = np.asarray(list(measure(folder)))
    if not len(frames):
        raise ValueError("No visible screwdriver")
    active = frames[(frames[:, 0] > .4) & (frames[:, 0] < 5.6)]
    if not len(active):
        raise ValueError("Missing working phase")
    print(f"{len(frames)} visible frames, minimum handle offset {frames[:,1].min():.2f} cm")
    # Reject the old palm-centred grip even if its mesh passed the 1.2 cm skin tolerance.
    for samples, bad, reason in [
        (frames, frames[:, 1] < 1.5, "handle crosses palm"),
        (active, active[:, 2] < 0, "middle finger not wrapped"),
        (active, active[:, 3] >= 0, "blade points up"),
    ]:
        if bad.any():
            raise ValueError(f"{reason} at {samples[bad,0][0]:.3f}s")
    print("SHADYPORT_TEST PASS screwdriver")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
