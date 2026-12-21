"""Pose correction and corrective morph evaluation for the Rua clothing fitting stage."""

import math

BONES = (
    "upperarm_l",
    "upperarm_r",
    "lowerarm_l",
    "lowerarm_r",
    "hand_l",
    "hand_r",
    "pelvis",
    "thigh_l",
    "thigh_r",
    "spine_05",
)


def product(a, b):
    x, y, z, w = a
    i, j, k, l = b
    return (
        w * i + x * l + y * k - z * j,
        w * j - x * k + y * l + z * i,
        w * k + x * j - y * i + z * l,
        w * l - x * i - y * j - z * k,
    )


def inverse(q):
    # Input rotations come from normalized component-space transforms.
    return (-q[0], -q[1], -q[2], q[3])


def aim_local_rotations(transforms, degrees=24.0):
    """Swivel the right elbow around the shoulder-wrist axis, holding the hand fixed."""
    t = transforms
    axis = [b - a for a, b in zip(t["upperarm_r"][0], t["hand_r"][0])]
    length = math.sqrt(sum(v * v for v in axis))
    if length < 1.0e-6:
        raise ValueError("Shoulder and wrist coincide")
    half = math.radians(degrees) * 0.5
    delta = [v * math.sin(half) / length for v in axis] + [math.cos(half)]
    arm = product(delta, t["upperarm_r"][1])
    forearm = product(delta, t["lowerarm_r"][1])
    return {
        "upperarm_r": product(inverse(t["clavicle_r"][1]), arm),
        "hand_r": product(inverse(forearm), t["hand_r"][1]),
    }


def weights(transforms, references):
    """Return pose-space corrective weights in the mesh component frame (cm)."""
    row = [v for bone in BONES for v in transforms[bone][0]]
    if "rest" not in references or any(
        len(ref) != len(row) for ref in references.values()
    ):
        raise ValueError("Invalid pose references")
    nearest = sorted(
        (sum((x - y) ** 2 for x, y in zip(row, ref)), key)
        for key, ref in references.items()
    )[:3]
    influence = {key: 1 / (1.0e-6 + d) for d, key in nearest}
    total = sum(influence.values())
    return {
        key: v / total
        for key, v in influence.items()
        if key != "rest" and v / total > 1.0e-4
    }
