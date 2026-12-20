"""Run the project's joint limits on component transforms captured by the Rua fitting test."""

from pathlib import Path
import json
import struct
import subprocess
import sys
import numpy as np
from scipy.spatial.transform import Rotation


def matrix(t):
    m = np.eye(4)
    m[:3, :3] = Rotation.from_quat(t[1]).as_matrix() * t[2]
    m[:3, 3] = t[0]
    return m


def limits(folder):
    for sex in "FM":
        data = json.loads((folder / (sex + "poses.json")).read_text())
        ref = data["rest"]
        out = folder / ("limits" + sex)
        out.mkdir(exist_ok=True)
        with (out / "skin_topology.txt").open("w") as stream:
            for name, t in ref.items():
                print(name, -1, *t[0], file=stream)
        with (out / "skin.bin").open("wb") as stream:
            for frame in range(14):
                pose = data["aim" + str(frame)]
                stream.write(
                    struct.pack("<16s6f", b"RuaAim", 0, frame / 30, 0, 0, 0, len(ref))
                )
                for bone, t in ref.items():
                    delta = matrix(pose[bone]) @ np.linalg.inv(matrix(t))
                    stream.write(delta[:3, :].T.astype("<f4").tobytes())
        with (out / "angles.txt").open("w") as log:
            subprocess.run(
                [
                    sys.executable,
                    str(folder.parents[1] / "Tests/amplitudes.py"),
                    str(out),
                ],
                stdout=log,
                check=True,
            )


if __name__ == "__main__":
    limits(Path.cwd())
