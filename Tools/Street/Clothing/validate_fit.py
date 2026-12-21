"""Geometric checks on the two Rua clothing meshes and actual Unreal pose samples."""

import csv
import json
from pathlib import Path
import numpy as np
from scipy.spatial.transform import Rotation
from limits import limits
import igl
from igl.copyleft.cgal import intersect_other


def skin(m, r, k):
    p, f, names, j, w = m

    def matrix(pose):
        a = np.zeros((len(names), 4, 4))
        a[:, :3, 3] = [pose[n][0] for n in names]
        a[:, :3, :3] = (
            Rotation.from_quat([pose[n][1] for n in names]).as_matrix()
            * np.array([pose[n][2] for n in names])[:, None, :]
        )
        a[:, 3, 3] = 1
        return a

    A = matrix(k) @ np.linalg.inv(matrix(r))
    q = np.zeros_like(p)
    for h in range(j.shape[1]):
        B = A[j[:, h]]
        q += w[:, h, None] * (np.einsum("ijk,ik->ij", B[:, :3, :3], p) + B[:, :3, 3])
    return q


def fbx(s, label):
    d = np.load(s + label + ".npz")
    return d["p"][:, [0, 2, 1]], d["f"], d["n"].tolist(), d["j"], d["w"]


def depth(v, f, q):
    idx = np.where(abs(igl.fast_winding_number(v, f, q)) > 0.5)[0]
    d = np.zeros(len(q))
    if len(idx):
        d[idx] = np.sqrt(igl.point_mesh_squared_distance(q[idx], v, f)[0]) * 10
    return d


def hits(m, v):
    p, f, n, j, w = m

    def subset(pred):
        return f[
            np.array([pred(k) for k in n])[j[np.arange(len(j)), np.argmax(w, 1)]][
                f
            ].all(1)
        ]

    t = subset(lambda k: "spine" in k or "pelvis" in k)

    def count(side):
        u = subset(
            lambda k: (
                k.endswith("_" + side)
                and any(
                    t in k
                    for t in [
                        "arm",
                        "hand",
                        "thumb",
                        "index",
                        "middle",
                        "ring",
                        "pinky",
                    ]
                )
            )
        )
        return len(intersect_other(v, u, v, t, detect_only=True)[0])

    return count("r"), count("l")


def check(sex, writer):
    def read(key):
        return json.loads(Path(sex + key + ".json").read_text())

    poses, blends, raw = read("poses"), read("blends"), read("rawaim")
    if not all("aim" + str(i) in poses for i in range(14)):
        raise ValueError("Missing aim frames")
    if len(poses) != 79 or set(poses) != set(blends) or len(raw) != 14:
        raise ValueError(f"Incomplete capture for {sex}")
    body, mask = fbx(sex, "Street"), fbx(sex, "Mask")
    obj = np.load(sex + "Reduced.npz")
    p, f, n, j, w = [obj[k] for k in ("p", "f", "n", "j", "w")]
    x, y = np.unique(
        np.sort(np.stack((f.ravel(), np.roll(f, 1, 1).ravel()), 1), 1), axis=0
    ).T
    length = np.linalg.norm(p[x] - p[y], axis=1)
    keep = length > 0.25
    errors = []
    for key, pose in poses.items():
        delta = sum(
            (obj[k] * z for k, z in blends[key].items()), start=np.zeros_like(p)
        )
        v, c, m = [
            skin(mesh, poses["rest"], pose)
            for mesh in (body, (p + delta, f, n, j, w), mask)
        ]
        a = c[f]
        samples = np.vstack([c, a.mean(1), (c[x] + c[y]) * 0.5])
        penetration = depth(v, body[1], samples).max()
        stretch = (np.linalg.norm(c[x] - c[y], axis=1)[keep] / length[keep]).max()

        def contacts(points, faces):
            top = faces[points[faces, 2].max(1) > m[:, 2].min() - 0.01]
            return (
                len(intersect_other(m, mask[1], points, top, detect_only=True)[0])
                if len(top)
                else 0
            )

        count = contacts(c, f) + contacts(v, body[1])
        arm = mm = deg = 0
        if key.startswith("aim"):
            before = raw[key[3:]]
            arm = sum(hits(body, v))
            for bone in pose:
                if bone.startswith(
                    ("hand_", "index_", "middle_", "thumb_", "ring_", "pinky_")
                ):
                    mm = max(
                        mm,
                        10 * np.linalg.norm(np.array(pose[bone][0]) - before[bone][0]),
                    )
                    rotation = Rotation.from_quat(
                        before[bone][1]
                    ).inv() * Rotation.from_quat(pose[bone][1])
                    deg = max(deg, np.degrees(rotation.magnitude()))
        metrics = [penetration, stretch, count, arm, mm, deg]
        writer.writerow([sex, key, *metrics])
        if (
            not np.isfinite(metrics).all()
            or penetration > 12
            or stretch > 2
            or count
            or arm
            or mm > 1
            or deg > 1
        ):
            errors.append((sex, key, metrics))
    return errors


if __name__ == "__main__":
    limits(Path.cwd())
    failures = []
    with open("fit.csv", "w", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(
            [
                "body",
                "pose",
                "penetration_mm",
                "max_stretch",
                "mask_contacts",
                "arm_contacts",
                "hand_mm",
                "hand_deg",
            ]
        )
        for sex in "M":
            failures.extend(check(sex, writer))
    if failures:
        raise SystemExit(f"Rua clothing failed {failures}")
    print("Rua clothing fit passed for both bodies")
