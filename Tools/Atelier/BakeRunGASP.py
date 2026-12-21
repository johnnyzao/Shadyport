"""Writes Assets/Characters/Motion/RunGASP.bin, the Run and Sprint loops of the game (approved 2026-12-21).

Neutral run and sprint of the Game Animation Sample, the same family as the approved JumpGASP takes, on the
Gesture 11 tracks. Compared with LocomotionGASP.bin the planted foot travels exactly at the source speed, the
hip and ankle stay inside the anatomy table and the stride keeps the Gesture 11 phase, so walk and run share feet.

  python -B Tools/Atelier/BakeRunGASP.py --gasp gasp.json --report report.json

gasp.json comes from LocomotionGASPExport.py run on the GASP project. Convert the result with RetargetDriver.py.
"""
import argparse, inspect, json, math, struct, sys
from pathlib import Path
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import BakeLocomotionGASP as loops  # noqa: E402
from BakeJumpGASP import Retarget, Take, read_gesture, lowest, qmul, qinv, qrot, qnorm, arc  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
RUN, SPRINT = 2, 3
TAKES = {RUN: ("M_Neutral_Run_Loop_F", 5.0), SPRINT: ("M_Neutral_Sprint_Loop_F", 0.0)}  # take, extra pelvis tilt
# The game adds up to 6 degrees with its foot and floor layers. The table allows -20 in both joints.
HIP_FROM, HIP_STOP, ANKLE_BACK, ANKLE_FRONT = -6.0, -14.5, 13.0, 47.0
CONTACT, EASE = 1.6, 6  # cm above the lowest point, frames

names, width, gesture = read_gesture()
at = {n: 5 + 4 * i for i, n in enumerate(names)}


def turn(degrees):
    h = math.radians(degrees) / 2
    return math.sin(h), 0.0, 0.0, math.cos(h)


def get(row, bone): return tuple(row[at[bone]:at[bone] + 4])
def put(row, bone, q): row[at[bone]:at[bone] + 4] = list(qnorm(q))
def point(world, bone): return np.array(world[bone][0])


def lead(rows, rig):
    """Phase at which the left foot is farthest ahead of the right."""
    gap = [w["foot_l"][0][1] - w["foot_r"][0][1] for w in (loops.world(r, rig, names) for r in rows[:-1])]
    return int(np.argmax(gap)) / (len(rows) - 1)


def cycle(gasp, name, rig, root, phase):
    source = gasp["clips"][name]
    raw = source["frames"]
    a, b = raw[0][1 + root]["t"], raw[-1][1 + root]["t"]
    dx, dy = b[0] - a[0], b[1] - a[1]
    travel = math.hypot(dx, dy)
    take = Take([rig.frame(r, False) for r in raw], [0.0] * len(raw))
    strikes = loops.plants(take, rig, names, width, (dx / travel, dy / travel))
    t0, t1 = min(zip(strikes, strikes[1:]), key=lambda p: abs(sum(p) / 2 - take.length / 2))
    duration, rows = loops.loop(take, t0, t1, width)
    shift, closed, out = lead(rows, rig) - phase, Take([list(r) for r in rows], [0.0] * len(rows)), []
    for r in rows:
        at_time = r[0] / duration % 1.0
        row = closed.sample((at_time + shift) % 1.0 * duration, width)
        row[0] = r[0]
        out.append(row)
    for i in range(1, len(out)):
        for k in range(5, width, 4):
            if sum(x * y for x, y in zip(out[i][k:k + 4], out[i - 1][k:k + 4])) < 0:
                out[i][k:k + 4] = [-v for v in out[i][k:k + 4]]
    return duration, out, travel / source["length"]


def pose(rows, rig, tilt, move):
    """Tilts the pelvis under a still chest, moves each foot by move and keeps the hip off its stop."""
    out = []
    for j, source in enumerate(rows):
        r = list(source)
        w = loops.world(r, rig, names)
        soles = {s: w["foot_" + s] for s in "lr"}
        if tilt:
            chest = w["spine_01"][1]
            put(r, "pelvis", qmul(qinv(w["root"][1]), qmul(turn(-tilt), w["pelvis"][1])))
            put(r, "spine_01", qmul(qinv(loops.world(r, rig, names)["pelvis"][1]), chest))
        for s in "lr":
            w = loops.world(r, rig, names)
            thigh, calf, foot = "thigh_" + s, "calf_" + s, "foot_" + s
            A, B, C = point(w, thigh), point(w, calf), point(w, foot)
            goal = np.array(soles[s][0]) + (0, move[s][j], 0)
            a, b, d = np.linalg.norm(B - A), np.linalg.norm(C - B), np.linalg.norm(goal - A)
            far, near = (a + b) * .996, (a + b) * .965
            if d > near:
                e = near + (far - near) * (1 - math.exp(-(d - near) / (far - near)))
                goal, d = A + (goal - A) * e / d, e
            axis = (goal - A) / d
            bend = (B - A) - axis * ((B - A) @ axis)
            bend /= np.linalg.norm(bend)
            c = np.clip((a * a + d * d - b * b) / (2 * a * d), -1, 1)
            knee = A + axis * a * c + bend * a * math.sqrt(1 - c * c)
            q = arc(B - A, knee - A)
            upper = qmul(q, w[thigh][1])
            lower = qmul(arc(qrot(q, tuple(C - B)), goal - knee), qmul(q, w[calf][1]))
            hips = qmul(w["pelvis"][1], qinv(rig.dst_world["pelvis"][1]))
            now, rest = qrot(qinv(hips), tuple(knee - A)), point(rig.dst_world, calf) - point(rig.dst_world, thigh)
            flexion = math.degrees(math.atan2(now[1], -now[2]) - math.atan2(rest[1], -rest[2]))
            if flexion < HIP_FROM:  # The foot keeps its height and the knee takes the rest.
                span = HIP_FROM - HIP_STOP
                q = turn(HIP_STOP + span * math.exp((flexion - HIP_FROM) / span) - flexion)
                moved = A + np.array(qrot(q, tuple(knee - A)))
                dx, dz = goal[0] - moved[0], goal[2] - moved[2]
                end = np.array([goal[0], moved[1] - math.sqrt(max(1.0, b * b - dx * dx - dz * dz)), goal[2]])
                upper, lower = qmul(q, upper), qmul(arc(goal - knee, end - moved), lower)
            put(r, thigh, qmul(qinv(w["pelvis"][1]), upper))
            put(r, calf, qmul(qinv(upper), lower))
            put(r, foot, qmul(qinv(lower), soles[s][1]))
        out.append(r)
    return out


def ankles():
    """constrain_ankles of the crouch with the standing ranges."""
    text = inspect.getsource(loops.constrain_ankles)
    assert text.count("radians(47)") == text.count("radians(12)") == 1
    space = dict(vars(loops))
    exec(text.replace("radians(47)", f"radians({ANKLE_FRONT})").replace("radians(12)", f"radians({ANKLE_BACK})"), space)
    return space["constrain_ankles"]


def balls(rows, rig):
    worlds = [loops.world(r, rig, names) for r in rows[:-1]]
    return {s: np.array([w["ball_" + s][0] for w in worlds]) for s in "lr"}


def contact(z):
    """Frames of the longest contact, in order and across the seam."""
    n, on = len(z), z < z.min() + CONTACT
    runs = [[(i + k) % n for k in range(next(k for k in range(n) if not on[(i + k) % n]))] for i in range(n) if on[i] and not on[i - 1]]
    return max(runs, key=len)


def slip(rows, rig, speed):
    """Travel over the floor during each contact, in cm."""
    out = {}
    for s, P in balls(rows, rig).items():
        span = contact(P[:, 2])
        path = [P[i, 1] + speed * k / 60 for k, i in enumerate(span)]
        out[s] = round(max(path) - min(path), 2)
    return out


def build(rows, rig, slot, tilt, speed, constrain):
    n = len(rows) - 1
    move = {s: np.zeros(n + 1) for s in "lr"}
    for step in range(9):
        clip = {slot: (rows[-1][0], pose(rows, rig, tilt, move))}
        constrain(clip, rig, names)
        lift = loops.floor_fix(clip, rig, names)[slot]
        done = clip[slot][1]
        if step == 8:
            return done, lift
        for s, P in balls(done, rig).items():
            span = contact(P[:, 2])
            path = np.array([P[i, 1] + speed * k / 60 for k, i in enumerate(span)])
            fix = path.mean() - path
            add = np.zeros(n)
            for k, i in enumerate(span):
                add[i] = fix[k]
            for k in range(1, EASE + 1):  # In and out of the contact.
                u = 1 - k / (EASE + 1)
                u = u * u * (3 - 2 * u)
                for i, v in (((span[0] - k) % n, fix[0]), ((span[-1] + k) % n, fix[-1])):
                    if i not in span:
                        add[i] += u * v
            move[s][:n] += .8 * add
            move[s][n] = move[s][0]


def kick(rows):
    """Largest change of joint speed between two frames, seam included, in degrees per frame."""
    worst, n = (0.0, "", 0), len(rows) - 1
    for bone in ("thigh_l", "calf_l", "foot_l", "thigh_r", "calf_r", "foot_r"):
        v = []
        for i in range(n):
            q = qmul(qinv(get(rows[i], bone)), get(rows[(i + 1) % n], bone))
            v.append(np.array(q[:3]) * (1 if q[3] >= 0 else -1) * 114.6)
        worst = max([worst] + [(round(float(np.linalg.norm(v[(i + 1) % n] - v[i])), 1), bone, i) for i in range(n)])
    return worst


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--gasp", type=Path, required=True)
    parser.add_argument("--rig", type=Path, default=ROOT / "Tools/Atelier/StudyRig.json")
    parser.add_argument("--out", type=Path, default=ROOT / "Assets/Characters/Motion/RunGASP.bin")
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    gasp = json.loads(args.gasp.read_text(encoding="utf-8"))
    rig = Retarget(gasp, json.loads(args.rig.read_text(encoding="utf-8")), names)
    clips, speeds, report, constrain = {}, {}, {}, ankles()
    for slot, (name, tilt) in TAKES.items():
        duration, rows, speed = cycle(gasp, name, rig, gasp["tracks"].index("root"), lead(gesture[slot][1], rig))
        rows, lift = build(rows, rig, slot, tilt, speed, constrain)
        clips[slot], speeds[slot] = (duration, rows), speed
        report[name] = dict(slot=slot, duration=duration, speed=speed, pelvis_lift_cm=float(lift), slip_cm=slip(rows, rig, speed), kick=kick(rows))
    worst, over, floor = loops.check(clips, rig, names, width)
    report.update(joints=worst, over_limit=over, floor_cm={k: float(v) for k, v in floor.items()})
    out = bytearray(struct.pack("<IIIIf", 0x4C534147, 1, len(names), len(clips), 60.0))
    for name in names:
        out += struct.pack("<H", len(name)) + name.encode("ascii")
    for slot, (duration, rows) in sorted(clips.items()):
        out += struct.pack("<iffi", slot, speeds[slot], duration, len(rows))
        for row in rows:
            out += struct.pack(f"<{width}f", *row)
    args.out.write_bytes(bytes(out))
    if args.report:
        args.report.write_text(json.dumps(report, indent=1, default=float), encoding="utf-8")
    for name in (t[0] for t in TAKES.values()):
        print(name, report[name])
    print("Over the limits:" if over else "Inside the limits", over or "")
    return 1 if over else 0


if __name__ == "__main__":
    sys.exit(main())
