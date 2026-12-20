"""Bake the GASP source layer. Use BakeSeringaGASPALS.cjs to export the approved v6 motion."""
import argparse
import json
import math
import struct
from pathlib import Path

from BakeSaltoGASP import Retarget, arc, qangle, qinv, qmul, qnorm, qrot, qslerp

ROOT = Path(__file__).resolve().parents[2]
CLIPS = ROOT / "Content/Shadyport/Motion/Caido"
CONTACTS = ("hand_l", "hand_r", "calf_l", "calf_r", "ball_l", "ball_r")
BODY = ("pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05",
        "neck_01", "neck_02", "head", "clavicle_l", "clavicle_r",
        "thigh_l", "calf_l", "foot_l", "ball_l", "thigh_r", "calf_r", "foot_r", "ball_r")


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def scale(a, k):
    return tuple(x * k for x in a)


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return (a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0])


def norm(v):
    return math.sqrt(dot(v, v))


def unit(v):
    return scale(v, 1 / max(norm(v), 1e-8))


def smooth(a, b, t):
    x = min(1.0, max(0.0, (t-a)/(b-a)))
    return x*x*(3-2*x)


def axis_angle(axis, a):
    return (*scale(axis, math.sin(a/2)), math.cos(a/2))


def read(path):
    raw = path.read_bytes()
    magic, version, bone_count, frame_count, hz, duration = struct.unpack_from("<4sIIIff", raw)
    if magic != b"ERGB" or version != 2 or hz != 60 or bone_count != 88:
        raise ValueError(f"{path} has incompatible tracks")
    offset = 24
    names = []
    for _ in range(bone_count):
        size = struct.unpack_from("<H", raw, offset)[0]
        names.append(raw[offset+2:offset+2+size].decode("ascii"))
        offset += size + 2
    fmt = struct.Struct(f"<{4+4*bone_count+6}f")
    frames = list(fmt.iter_unpack(raw[offset:]))
    if len(frames) != frame_count:
        raise ValueError(f"{path} has an inconsistent frame count")
    return names, frames, raw[:offset], fmt


class Pose:
    def __init__(self, names, ref, row):
        self.ref = ref
        self.local = {b: (tuple(ref[b]["offset"]), qnorm(ref[b]["local"])) for b in ref}
        for i, b in enumerate(names):
            self.local[b] = (self.local[b][0], row[4+i*4:8+i*4])
        self.local["pelvis"] = (row[1:4], self.local["pelvis"][1])
        self.update()

    def update(self):
        self.world = {}
        for b, (t, q) in self.local.items():
            parent = self.ref[b]["parent"]
            if parent in self.world:
                pt, pq = self.world[parent]
                t, q = add(pt, qrot(pq, t)), qmul(pq, q)
            self.world[b] = (t, q)

    def turn(self, bone, rotation):
        parent = self.ref[bone]["parent"]
        self.local[bone] = (self.local[bone][0], qnorm(qmul(qinv(self.world[parent][1]), rotation)))
        self.update()

    def point(self, bone):
        return self.world[bone][0]

    def rotation(self, bone):
        return self.world[bone][1]


def align_wrist(pose, side, limit):
    hand = f"hand_{side}"
    t, q = pose.local[hand]
    ref = qnorm(pose.ref[hand]["local"])
    direction = unit(pose.ref[f"middle_01_{side}"]["offset"])
    desired = qrot(q, direction)
    neutral = qrot(ref, direction)
    swing = arc(neutral, desired)
    angle = qangle(swing)
    if angle > limit:
        swing = qslerp((0, 0, 0, 1), swing, limit / angle)
        correction = arc(desired, qrot(swing, neutral))
        q = qnorm(qmul(correction, q))
    # Factor roll around the forearm axis out of the remaining wrist rotation.
    # The upper limit leaves room for interpolation against the approved Caido seam.
    forearm = unit(t)
    delta = qmul(q, qinv(ref))
    twist = qnorm((*scale(forearm, dot(delta[:3], forearm)), delta[3]))
    roll = qangle(twist)
    if roll > 90:
        swing = qmul(delta, qinv(twist))
        limited = qslerp((0, 0, 0, 1), twist, 90/roll)
        q = qnorm(qmul(qmul(swing, limited), ref))
        desired = qrot(q, direction)
        swing = arc(neutral, desired)
        angle = qangle(swing)
        if angle > limit:
            swing = qslerp((0, 0, 0, 1), swing, limit / angle)
            q = qnorm(qmul(arc(desired, qrot(swing, neutral)), q))
    pose.local[hand] = (t, q)
    pose.update()


def solve_grip(pose, target, inward, previous):
    """Seat the needle while choosing a two-bone IK pole that approaches a neutral wrist."""
    wrist = pose.point("hand_r")
    elbow = pose.point("lowerarm_r")
    shoulder = pose.point("upperarm_r")
    middle = pose.point("middle_01_r")
    along = unit(sub(middle, wrist))
    across = unit(sub(pose.point("pinky_01_r"), pose.point("index_01_r")))
    palm = unit(cross(along, across))
    tip_offset = add(sub(middle, wrist), add(scale(along, 1.5), add(scale(palm, 3.5), scale(across, 9.0))))
    upper, lower = norm(sub(elbow, shoulder)), norm(sub(wrist, elbow))
    axis_match = arc(across, inward)
    best = None
    for step in range(72):
        turn = qmul(axis_angle(inward, step*math.tau/72), axis_match)
        dest = sub(target, qrot(turn, tip_offset))
        reach = sub(dest, shoulder)
        span = norm(reach)
        if not abs(upper-lower)+.1 < span < upper+lower-.1:
            continue
        axis = unit(reach)
        arm_cos = (upper*upper + span*span - lower*lower) / (2*upper*span)
        ring_center = add(shoulder, scale(axis, upper*arm_cos))
        elbow_aim = sub(dest, scale(qrot(turn, along), lower))
        bend = sub(elbow_aim, ring_center)
        tangent = unit(sub(bend, scale(axis, dot(bend, axis))))
        if norm(tangent) < .1:
            continue
        elbow_target = add(ring_center, scale(tangent, upper*math.sqrt(1-arm_cos*arm_cos)))
        lower_direction = unit(sub(dest, elbow_target))
        bend_error = math.degrees(math.acos(max(-1, min(1, dot(lower_direction, qrot(turn, along))))))
        elbow_angle = math.degrees(math.acos(max(-1, min(1, dot(lower_direction, unit(sub(elbow_target, shoulder)))))))
        if elbow_angle > 144:
            continue
        score = 1.8*bend_error + .32*norm(sub(elbow, elbow_target)) + .07*qangle(turn)
        if previous is not None:
            next_hand = qmul(turn, pose.rotation("hand_r"))
            score += .50*qangle(qmul(next_hand, qinv(previous)))
        if best is None or score < best[0]:
            best = (score, turn, elbow_target, dest)
    if best is None:
        return False
    _, turn, elbow_target, dest = best
    hand_turn = qmul(turn, pose.rotation("hand_r"))
    pose.turn("upperarm_r", qmul(arc(sub(elbow, shoulder), sub(elbow_target, shoulder)), pose.rotation("upperarm_r")))
    redirected = sub(pose.point("hand_r"), pose.point("lowerarm_r"))
    pose.turn("lowerarm_r", qmul(arc(redirected, sub(dest, elbow_target)), pose.rotation("lowerarm_r")))
    # Twist around the forearm direction brings the bend into the anatomical flexion plane.
    direction = unit(sub(dest, elbow_target))
    # Align the lower-arm roll to the hand, preserving its position on the two-bone chain.
    current = qmul(pose.rotation("lowerarm_r"), qnorm(pose.ref["hand_r"]["local"]))
    residual = qmul(hand_turn, qinv(current))
    along_axis = dot(residual[:3], direction)
    twist = qnorm((*scale(direction, along_axis), residual[3]))
    pose.turn("lowerarm_r", qmul(twist, pose.rotation("lowerarm_r")))
    for bone, fraction in (("lowerarm_twist_01_r", .33), ("lowerarm_twist_02_r", .67)):
        if bone in pose.local and pose.ref[bone]["parent"] == "lowerarm_r":
            counter = qslerp((0, 0, 0, 1), qinv(twist), 1-fraction)
            pose.turn(bone, qmul(counter, pose.rotation(bone)))
    pose.turn("hand_r", hand_turn)
    return True


def soften_arm_tracks(pose, names, original, index):
    """Spread legacy one-frame IK pole changes over the adjacent poses."""
    weight = (1, 2, 3, 4, 5, 4, 3, 2, 1)
    for bone in ("upperarm_r", "lowerarm_r", "hand_r", "upperarm_l", "lowerarm_l", "hand_l"):
        start = 4+4*names.index(bone)
        mixed = pose.local[bone][1]
        total = 0
        for offset, strength in zip(range(-4, 5), weight):
            source = original[min(240, max(0, index+offset))]
            total += strength
            mixed = qslerp(mixed, source[start:start+4], strength/total)
        pose.local[bone] = (pose.local[bone][0], mixed)
    pose.update()


def bake(gasp, ref, take, ground_start, ground_end):
    names, original, header, fmt = read(CLIPS / "seringa.bin")
    still_names, still, _, _ = read(CLIPS / "caido.bin")
    if names != still_names or len(original) != 241:
        raise ValueError("Caido and Seringa must use the same tracks and Seringa must contain 241 frames")
    tracks = gasp["tracks"][1:]
    retarget = Retarget(gasp, ref, tracks)
    mocap = gasp["clips"][take]["frames"]
    ground = [retarget.frame(raw, arc=True) for raw in mocap[round(ground_start*60):round(ground_end*60)+1]]
    if len(ground) != round(ground_end*60)-round(ground_start*60)+1:
        raise ValueError("Requested ground segment is outside the mocap")
    baked = []
    unresolved = []
    previous_grip = None
    for i, row in enumerate(original):
        time = i/60
        if i in (0, 240):
            baked.append((time, *still[0][1:]))
            continue
        pose = Pose(names, ref, row)
        soften_arm_tracks(pose, names, original, i)
        motion = smooth(.12, 1.45, time) * (1-smooth(3.12, 3.88, time))
        phase = smooth(.12, 1.45, time)
        source_at = phase*(len(ground)-1)
        lo = min(int(source_at), len(ground)-2)
        for b in BODY:
            index = 5+4*tracks.index(b)
            qa = ground[0][index:index+4]
            qb = qslerp(ground[lo][index:index+4], ground[lo+1][index:index+4], source_at-lo)
            delta = qmul(qinv(qa), qb)
            offset, current = pose.local[b]
            pose.local[b] = (offset, qnorm(qmul(current, qslerp((0, 0, 0, 1), delta, .65*motion))))
        pose.update()
        grip_weight = smooth(.8, 1.35, time)*(1-smooth(3.0, 3.28, time))
        if grip_weight > 0:
            thigh, knee = pose.point("thigh_r"), pose.point("calf_r")
            thigh_axis = unit(sub(knee, thigh))
            outside = sub(thigh, pose.point("thigh_l"))
            outside = unit(sub(outside, scale(thigh_axis, dot(outside, thigh_axis))))
            insertion = smooth(1.55, 1.7, time)*(1-smooth(2.94, 3.0, time))
            target = add(add(thigh, scale(sub(knee, thigh), .41)), scale(outside, 8.5 + 13*(1-insertion)))
            before = pose.local.copy()
            if solve_grip(pose, target, scale(outside, -1), previous_grip):
                previous_grip = pose.rotation("hand_r")
                for b in ("upperarm_r", "lowerarm_r", "hand_r", "lowerarm_twist_01_r", "lowerarm_twist_02_r"):
                    if b in before:
                        pose.local[b] = (pose.local[b][0], qslerp(before[b][1], pose.local[b][1], grip_weight))
                pose.update()
            else:
                unresolved.append(i)
        critical = 1.35 <= time <= 3.0
        align_wrist(pose, "l", 13 if critical else 19)
        align_wrist(pose, "r", 13 if critical else 19)
        offset, ankle = pose.local["foot_r"]
        pose.local["foot_r"] = (offset, qslerp(ankle, qnorm(ref["foot_r"]["local"]), .025))
        # Blend the seam against the same immutable downed pose at both ends.
        blend = smooth(0, .20, time)*(1-smooth(3.78, 4, time))
        pelvis = [p+(q-p)*blend for p, q in zip(still[0][1:4], pose.local["pelvis"][0])]
        rotations = []
        for j, b in enumerate(names):
            rotations.extend(qslerp(still[0][4+j*4:8+j*4], pose.local[b][1], blend))
        contacts = [p+(q-p)*blend for p, q in zip(still[0][-6:], row[-6:])]
        if grip_weight > 0:
            # The held syringe uses the thigh target, so floor IK must not retarget this hand.
            contacts[1] = max(contacts[1], 20*grip_weight)
        baked.append((time, *pelvis, *rotations, *contacts))
    return header + b"".join(fmt.pack(*row) for row in baked), unresolved


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gasp", type=Path, required=True)
    parser.add_argument("--ladrao", type=Path, required=True)
    parser.add_argument("--take", default="M_ragdoll_getup_crouch_L")
    parser.add_argument("--ground-start", type=float, default=0.0)
    parser.add_argument("--ground-end", type=float, default=.30)
    parser.add_argument("--out", type=Path, default=ROOT / "Assets/Equipamento/Seringa/GASPALS/base.bin")
    args = parser.parse_args()
    if args.out.resolve() in {(CLIPS / f"{stem}.bin").resolve() for stem in ("seringa", "caido", "seringa_gasp", "seringa_gasp_grip")}:
        parser.error("Choose a separate output for the GASP variant")
    data, unresolved = bake(json.loads(args.gasp.read_text(encoding="utf-8-sig")),
                            json.loads(args.ladrao.read_text(encoding="utf-8-sig")),
                            args.take, args.ground_start, args.ground_end)
    args.out.write_bytes(data)
    print(json.dumps({"take": args.take, "source_interval": [args.ground_start, args.ground_end],
                      "frames": 241, "unresolved_ik_frames": unresolved, "bytes": len(data)}))


if __name__ == "__main__":
    main()
