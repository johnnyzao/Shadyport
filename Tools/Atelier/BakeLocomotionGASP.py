"""Writes Assets/Characters/Motion/LocomotionGASP.bin, the alternative ground loops for the Locomoção A/B.

The game reads it with Shadyport.Locomotion 1 (or -LocomotionGASP) in FShadyportMotionPlayer, on top of
Gesture 11 and next to the approved Salto GASP. Each loop is one full stride of the Game Animation Sample
mocap, retargeted onto the study rig on the exact Gesture 11 tracks with the same retarget and anatomy checks
as BakeJumpGASP.py. Every gait starts on the left foot's plant, so the normalized stride the game
carries from one gait to the next lands on the same foot. Each clip also stores the speed of its
source, in cm/s, so the game can match the cadence to the capsule instead of sliding the feet.

  python Tools/Atelier/BakeLocomotionGASP.py --gasp gasp.json --thief Tools/Atelier/StudyRig.json --report report.json

gasp.json comes from LocomotionGASPExport.py run on the GASP project, ladrao.json from Gesture11Ref.py.
"""
import argparse
import json
import math
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from BakeJumpGASP import (Retarget, Take, read_gesture, qslerp, lerp, LIMITS, SKIN, lowest, qangle, qmul, qinv)  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
TARGET = ROOT / "Assets/Characters/Motion/LocomotionGASP.bin"
# Gesture 11 slot -> GASP take. Single strafe and diagonal slots take the run versions: the default pace is 560.
SLOTS = {0: "M_Neutral_Stand_Idle_Loop", 1: "M_Neutral_Walk_Loop_F", 2: "M_Neutral_Run_Loop_F",
         3: "M_Neutral_Sprint_Loop_F", 4: "M_Neutral_Walk_Loop_B", 5: "M_Neutral_Run_Loop_LL",
         6: "M_Neutral_Run_Loop_RR", 7: "M_Neutral_Crouch_Idle_Loop", 8: "M_Neutral_Crouch_Loop_F",
         9: "M_Neutral_Crouch_Loop_LL", 10: "M_Neutral_Crouch_Loop_RR", 18: "M_Neutral_Idle_turn_left",
         19: "M_Neutral_Idle_turn_right", 20: "M_Neutral_Run_Loop_FL", 21: "M_Neutral_Run_Loop_FR",
         24: "M_Neutral_Run_Loop_B"}
STILL = (0, 7, 18, 19)
SEAM = 8  # frames cross-faded into the loop's start, so the last frame meets the first


def world(row, rig, names):
    local = {"root": ((0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0))}
    for i, b in enumerate(names):
        t = (row[1], row[2], row[3] - row[4]) if b == "pelvis" else rig.dst[b][0]
        local[b] = (t, tuple(row[5 + 4 * i:9 + 4 * i]))
    return Retarget.fk(local, rig.dst)


def plants(take, rig, names, width, direction):
    """Times at which the left foot is farthest ahead of the right along the travel: its heel strike."""
    times, lead = [], []
    t = 0.0
    while t <= take.length + 1e-9:
        w = world(take.sample(t, width), rig, names)
        d = [a - b for a, b in zip(w["foot_l"][0], w["foot_r"][0])]
        times.append(t)
        lead.append(d[0] * direction[0] + d[1] * direction[1])
        t += 1 / 60
    peaks = [times[i] for i in range(2, len(lead) - 2)
             if lead[i] == max(lead[i - 2:i + 3]) and lead[i] > .5 * max(lead)]
    merged = []
    for p in peaks:
        if not merged or p - merged[-1] > .2:
            merged.append(p)
    return merged


def loop(take, t0, t1, width, seam=SEAM):
    """One cycle t0..t1 at 60 Hz whose last frames ease into the first, so it repeats without a pop."""
    total = t1 - t0
    count = int(math.floor(total * 60 + 1e-6)) + 1
    times = [min(j / 60, total) for j in range(count)]
    if times[-1] < total - 1e-6:
        times.append(total)
    rows = []
    for t in times:
        row = take.sample(t0 + t, width)
        back = total - t
        if back < seam / 60:
            u = 1 - back / (seam / 60)  # 0 at the seam's start, 1 on the last frame
            u = u * u * (3 - 2 * u)
            start = take.sample(t0 + max(0.0, t - total), width) if t > total else take.sample(t0, width)
            row = row[:1] + lerp(row[1:5], start[1:5], u) + \
                [v for k in range(5, width, 4) for v in qslerp(tuple(row[k:k + 4]), tuple(start[k:k + 4]), u)]
        row[0] = t
        rows.append(row)
    for i in range(1, len(rows)):
        for k in range(5, width, 4):
            if sum(a * b for a, b in zip(rows[i][k:k + 4], rows[i - 1][k:k + 4])) < 0:
                rows[i][k:k + 4] = [-v for v in rows[i][k:k + 4]]
    return total, rows


def constrain_ankles(clips, rig, names):
    """Measure foot-to-ball in the reference calf frame, as in Tests/amplitudes.py."""
    from BakeJumpGASP import qrot, arc

    def angles(v):
        x, y, z = v
        return math.atan2(-z, y), math.atan2(x, math.hypot(y, z))

    for side in ("l", "r"):
        foot = "foot_" + side
        k = 5 + 4 * names.index(foot)
        calf = rig.dst_world["calf_" + side][1]
        toe = rig.dst["ball_" + side][0]
        f0, s0 = angles(qrot(rig.dst_world[foot][1], toe))
        for _, rows in clips.values():
            for row in rows:
                q = tuple(row[k:k+4])
                direction = qrot(qmul(calf, q), toe)
                flex, tilt = angles(direction)
                # Leave room for floor IK and for interpolation between neighbouring frames.
                f = min(f0 + math.radians(47), max(f0 - math.radians(12), flex))
                s = min(s0 + math.radians(17), max(s0 - math.radians(17), tilt))
                if (f, s) != (flex, tilt):
                    target = (math.sin(s), math.cos(s)*math.cos(f), -math.cos(s)*math.sin(f))
                    correction = qmul(qmul(qinv(calf), arc(direction, target)), calf)
                    row[k:k+4] = qmul(correction, q)


def floor_fix(clips, rig, names, reach=8, clearance=0.0):
    """Raise the pelvis wherever a foot would sink past the skin tolerance, eased, wrapping round the loop."""
    lifted = {}
    for slot, (duration, rows) in clips.items():
        n = len(rows)
        margin = clearance
        need = [max(0.0, margin - (SKIN - .2) - lowest(r, rig, names)[0]) for r in rows]
        wide = [max(need[(i + k) % n] for k in range(-reach, reach + 1)) for i in range(n)]
        half = reach // 2
        smooth = [sum(wide[(i + k) % n] for k in range(-half, half + 1)) / (2 * half + 1) for i in range(n)]
        for r, a, m in zip(rows, smooth, need):
            r[3] += max(a, m)
            if clearance and slot == 8:
                # The boot rolls onto the toe at each terminal stance. Calibrated against
                # the retired men's body in the 55-frame neutral forward stride (left support first).
                phase = r[0] / duration
                def support(center, radius):
                    distance = abs((phase - center + .5) % 1. - .5)
                    return .5 + .5 * math.cos(math.pi * min(1., distance / radius))
                r[3] += -0.65 + 2.45 * support(24/55, .136) + .8 * support(50/55, .11)
        lifted[slot] = round(max(need), 2)
    return lifted


def check(clips, rig, names, width):
    worst, over, floor = {}, {}, {}
    ref = {b: rig.dst[b][1] for b in names}
    for slot, (duration, rows) in clips.items():
        assert 0 < duration <= 5 and 2 <= len(rows) <= 302, f"slot {slot}: {duration:.2f} s, {len(rows)} frames"
        low = 1e9
        for j, row in enumerate(rows):
            assert len(row) == width and abs(row[0] - min(j / 60, duration)) <= 1e-4, f"slot {slot} frame {j}"
            for i, b in enumerate(names):
                q = row[5 + 4 * i:9 + 4 * i]
                n = math.sqrt(sum(v * v for v in q))
                assert abs(n - 1) < 1e-3, f"slot {slot} frame {j} {b} not unit"
                row[5 + 4 * i:9 + 4 * i] = [v / n for v in q]
                key = next((k for k in LIMITS if b.startswith(k)), None)
                if key:
                    a = qangle(qmul(qinv(ref[b]), tuple(row[5 + 4 * i:9 + 4 * i])))
                    if a > worst.get(b, (0,))[0]:
                        worst[b] = (round(a, 1), slot, round(row[0], 3))
                    if a > LIMITS[key]:
                        over[b] = worst[b]
            low = min(low, lowest(row, rig, names)[0])
        floor[slot] = round(low, 2)
        if low < -SKIN:
            over[f"floor_{slot}"] = low
    return worst, over, floor


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--gasp", type=Path, required=True)
    parser.add_argument("--thief", type=Path, required=True)
    parser.add_argument("--out", type=Path, default=TARGET)
    parser.add_argument("--report", type=Path)
    parser.add_argument("--crouch-only", action="store_true", help="Bake idle and eight crouch directions to a separate file")
    args = parser.parse_args()
    slots = SLOTS
    if args.crouch_only:
        if args.out.resolve() == TARGET.resolve():
            parser.error("--crouch-only requires a separate --out")
        slots = {i: SLOTS[i] for i in (7, 8, 9, 10)}
        for i, direction in enumerate(("B", "FL", "FR", "BL", "BR"), start=28):
            slots[i] = "M_Neutral_Crouch_Loop_" + direction
    names, width, _ = read_gesture()
    gasp = json.loads(args.gasp.read_text(encoding="utf-8"))
    thief = json.loads(args.thief.read_text(encoding="utf-8"))
    rig = Retarget(gasp, thief, names)
    root = gasp["tracks"].index("root")
    clips, speeds, log = {}, {}, {}
    for slot, name in slots.items():
        src = gasp["clips"][name]
        raw = src["frames"]
        a, b = raw[0][1 + root]["t"], raw[-1][1 + root]["t"]
        dx, dy = b[0] - a[0], b[1] - a[1]
        speed = math.hypot(dx, dy) / src["length"]
        take = Take([rig.frame(r, False) for r in raw], [0.0] * len(raw))
        if slot in STILL:
            # Breathing or stepping on the spot: up to five seconds, folded back onto its start.
            span = min(take.length, 5.0)
            clips[slot] = loop(take, 0.0, span, width, seam=30)
            log[name] = dict(slot=slot, span=round(span, 3))
        else:
            direction = (dx / math.hypot(dx, dy), dy / math.hypot(dx, dy))
            strikes = plants(take, rig, names, width, direction)
            assert len(strikes) >= 2, f"{name}: no full stride ({strikes})"
            # The stride nearest the middle of the take: clear of any start-up in the capture.
            pairs = list(zip(strikes, strikes[1:]))
            t0, t1 = min(pairs, key=lambda p: abs((p[0] + p[1]) / 2 - take.length / 2))
            clips[slot] = loop(take, t0, t1, width)
            log[name] = dict(slot=slot, strikes=[round(s, 3) for s in strikes], cycle=[round(t0, 3), round(t1, 3)])
        speeds[slot] = speed
        log[name]["speed"] = round(speed, 1)
    if args.crouch_only:
        constrain_ankles(clips, rig, names)
    # Visible boot extends beyond the retarget skeleton in the low stride.
    lifted = floor_fix(clips, rig, names, clearance=1.35 if args.crouch_only else 0.0)
    worst, over, floor = check(clips, rig, names, width)
    report = dict(takes=log, pelvis_lift_cm=lifted, joints=worst, over_limit=over, floor_cm=floor,
                  clamped_deg={b: round(v, 1) for b, v in rig.clamped.items()}, scale=rig.scale)

    out = bytearray(struct.pack("<IIIIf", 0x4C534147, 1, len(names), len(clips), 60.0))
    for name in names:
        raw = name.encode("ascii")
        out += struct.pack("<H", len(raw)) + raw
    for slot in sorted(clips):
        duration, rows = clips[slot]
        out += struct.pack("<if", slot, speeds[slot])
        out += struct.pack("<fi", duration, len(rows))
        for row in rows:
            out += struct.pack(f"<{len(row)}f", *row)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes(bytes(out))
    if args.report:
        args.report.write_text(json.dumps(report, indent=1), encoding="utf-8")
    print(f"{args.out}: {len(clips)} loops, {sum(len(r) for _, r in clips.values())} samples")
    if over:
        print("Over the limits:", over)
    return 1 if over else 0


if __name__ == "__main__":
    sys.exit(main())
