"""Writes Assets/Characters/Motion/JumpGASP.bin, the alternative air clips for the Salto A/B.

The game reads it with Shadyport.Jump 1 (or -JumpGASP) in FShadyportMotionPlayer. It holds
Jump (14), Fall (15), Land (25) and RunningJump (27) on the exact Gesture 11 tracks, plus the cut
points the state machine follows:

  JumpTakeoff JumpSpan FallSpan RunTakeoff RunSpan RunLand RunEnd RunCommit LandEnd LandCommit FallLoops

Jump and RunningJump reach the apex at half their span after takeoff and touch down at its end.
RunEnd and RunCommit end and lock the running jump's recovery, LandEnd and LandCommit the landing's.

Sources:
  --gasp gasp.json --thief Tools/Atelier/StudyRig.json   Game Animation Sample mocap retargeted onto the study rig.
      gasp.json comes from JumpGASPExport.py run on the GASP project, ladrao.json from
      Gesture11Ref.py run on Shadyport (SHADYPORT_GESTURE11_REF names the output).
  --from-gesto11   copies the approved air clips and cut points: an A/B with that file must look
      identical to Gesture 11, which checks the loader and the toggle without any new animation.

--report writes the anatomy and floor check of every baked frame next to the output.
"""
import argparse
import bisect
import json
import math
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
GESTURE = ROOT / "Assets/Characters/Motion/Gesture11.bin"
TARGET = ROOT / "Assets/Characters/Motion/JumpGASP.bin"
JUMP, FALL, LAND, RUNNING = 14, 15, 25, 27
SLOTS = (JUMP, FALL, LAND, RUNNING)
CUTS = ("JumpTakeoff", "JumpSpan", "FallSpan", "RunTakeoff", "RunSpan", "RunLand", "RunEnd",
        "RunCommit", "LandEnd", "LandCommit")
APPROVED = dict(JumpTakeoff=.355, JumpSpan=.59, FallSpan=.76, RunTakeoff=.71, RunSpan=.14 + 6 / 13,
                RunLand=.85 + 6 / 13, RunEnd=1.8 + 6 / 13, RunCommit=1.48, LandEnd=.68, LandCommit=.13,
                FallLoops=0)
# Source takes. Left-foot variants throughout, so the running takeoff and landing share a stride.
TAKES = dict(stand="M_Neutral_Jump_F_Start_Stand_Lfoot", run="M_Neutral_Jump_F_Start_Run_Lfoot",
             fall="M_Neutral_Jump_Loop_Fall", land="M_Neutral_Jump_F_Land_Stand_Light_Lfoot",
             runland="M_Neutral_Jump_F_Land_Run_Light_Lfoot")
# A bone's rest direction is the one to this child. Leaves keep their parent's alignment.
AIM = dict(pelvis="spine_01", spine_01="spine_02", spine_02="spine_03", spine_03="spine_04", spine_04="spine_05",
           spine_05="neck_01", neck_01="neck_02", neck_02="head", clavicle_l="upperarm_l", upperarm_l="lowerarm_l",
           lowerarm_l="hand_l", thigh_l="calf_l", calf_l="foot_l", foot_l="ball_l", clavicle_r="upperarm_r",
           upperarm_r="lowerarm_r", lowerarm_r="hand_r", thigh_r="calf_r", calf_r="foot_r", foot_r="ball_r")
# Largest rotation from the reference pose allowed per joint (AGENTS.md table, widest axis).
LIMITS = dict(thigh=120, calf=150, foot=50, upperarm=180, lowerarm=145, hand=95, neck_01=75, neck_02=75,
              head=75, spine_01=70, spine_02=70, spine_03=70, spine_04=70, spine_05=70)
SKIN = 1.2


# ---------------------------------------------------------------- quaternions (x, y, z, w), UE order
def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz)


def qinv(q):
    return (-q[0], -q[1], -q[2], q[3])


def qnorm(q):
    n = math.sqrt(sum(v * v for v in q))
    return tuple(v / n for v in q)


def qrot(q, v):
    x, y, z, _ = qmul(qmul(q, (v[0], v[1], v[2], 0.0)), qinv(q))
    return (x, y, z)


def qangle(q):
    return math.degrees(2 * math.acos(min(1.0, abs(q[3]))))


def qslerp(a, b, t):
    d = sum(x * y for x, y in zip(a, b))
    if d < 0:
        b, d = tuple(-v for v in b), -d
    if d > .9995:
        return qnorm(tuple(x + (y - x) * t for x, y in zip(a, b)))
    th = math.acos(d)
    s = math.sin(th)
    return tuple((math.sin((1 - t) * th) * x + math.sin(t * th) * y) / s for x, y in zip(a, b))


def arc(u, v):
    """Shortest rotation taking direction u onto v."""
    nu, nv = math.sqrt(sum(c * c for c in u)), math.sqrt(sum(c * c for c in v))
    u, v = [c / nu for c in u], [c / nv for c in v]
    d = sum(a * b for a, b in zip(u, v))
    c = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    return qnorm((c[0], c[1], c[2], 1 + d)) if d > -.9999 else (0.0, 0.0, 1.0, 0.0)


def lerp(a, b, t):
    return [x + (y - x) * t for x, y in zip(a, b)]


# ---------------------------------------------------------------- Gesture 11 file
def read_gesture():
    data = GESTURE.read_bytes()
    magic, version, bones, count, hz = struct.unpack_from("<IIIIf", data, 0)
    assert magic == 0x42313147 and version == 1 and hz == 60, "unexpected Gesture11.bin"
    at = 20
    names = []
    for _ in range(bones):
        (length,) = struct.unpack_from("<H", data, at)
        names.append(data[at + 2:at + 2 + length].decode("ascii"))
        at += 2 + length
    width = 5 + 4 * bones
    clips = {}
    for slot in [i for i in range(28) if i not in (11, 12, 13, 23)]:
        cid, duration, frames = struct.unpack_from("<ifi", data, at)
        at += 12
        assert cid == slot
        values = struct.unpack_from(f"<{width * frames}f", data, at)
        at += 4 * width * frames
        clips[slot] = (duration, [list(values[i * width:(i + 1) * width]) for i in range(frames)])
    assert at == len(data)
    return names, width, clips


# ---------------------------------------------------------------- retarget
class Retarget:
    """World-space rotation from rest, carried over after aligning each bone's rest direction."""

    def __init__(self, gasp, thief, names):
        self.names = names
        self.tracks = gasp["tracks"]
        self.src = {b: (tuple(gasp["reference"][b]["t"]), qnorm(gasp["reference"][b]["q"]), gasp["reference"][b]["parent"])
                    for b in self.tracks}
        self.dst = {b: (tuple(v["offset"]), qnorm(v["local"]), v["parent"]) for b, v in thief.items()}
        for b in names:
            assert self.dst[b][2] == self.src[b][2], f"parent of {b} differs"
        self.src_world = self.fk({b: (self.src[b][0], self.src[b][1]) for b in self.tracks}, self.src)
        self.dst_world = self.fk({b: (self.dst[b][0], self.dst[b][1]) for b in ["root"] + names}, self.dst)
        self.align = {"root": (0.0, 0.0, 0.0, 1.0)}
        for b in names:
            child = AIM.get(b)
            if child:
                ds = [c - p for c, p in zip(self.src_world[child][0], self.src_world[b][0])]
                dt = [c - p for c, p in zip(self.dst_world[child][0], self.dst_world[b][0])]
                self.align[b] = arc(dt, ds)
            else:
                self.align[b] = self.align[self.dst[b][2]]
        # Pelvis motion scales with the leg, so a crouch keeps the feet on the floor.
        legs = [(w["pelvis"][0][2] - (w["foot_l"][0][2] + w["foot_r"][0][2]) / 2) for w in (self.src_world, self.dst_world)]
        self.scale = legs[1] / legs[0]
        self.rest_gap = {b: qangle(self.align[b]) for b in names}
        self.clamped = {}

    @staticmethod
    def fk(local, skeleton):
        world = {}
        for b in local:
            t, q = local[b]
            parent = skeleton[b][2]
            if parent in world:
                pt, pq = world[parent]
                world[b] = (tuple(a + c for a, c in zip(pt, qrot(pq, t))), qmul(pq, q))
            else:
                world[b] = (t, q)
        return world

    def frame(self, raw, arc=True):
        """raw: [time, {t, q} per GASP track]. Returns Gesto row: time, pelvis xyz, lift, local quats.
        arc=False drops the root's height: a looping fall must not carry its whole drop."""
        pose = {b: (tuple(p["t"]), qnorm(p["q"])) for b, p in zip(self.tracks, raw[1:])}
        lift = pose["root"][0][2] * self.scale if arc else 0.0
        pose["root"] = ((0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0))  # in place: the capsule owns root motion
        world = self.fk(pose, self.src)
        out = {"root": (0.0, 0.0, 0.0, 1.0)}
        local = {}
        for b in self.names:
            g = qmul(qmul(qmul(world[b][1], qinv(self.src_world[b][1])), self.align[b]), self.dst_world[b][1])
            q = qnorm(qmul(qinv(out[self.dst[b][2]]), g))
            key = next((k for k in LIMITS if b.startswith(k)), None)
            if key:
                # Never past the human range: ease the rotation back toward the reference pose.
                angle, limit = qangle(qmul(qinv(self.dst[b][1]), q)), LIMITS[key] - .5
                if angle > limit:
                    q = qslerp(self.dst[b][1], q, limit / angle)
                    self.clamped[b] = max(self.clamped.get(b, 0.0), angle)
            local[b] = q
            out[b] = qmul(out[self.dst[b][2]], q)
        rest_s, rest_d = self.src["pelvis"][0], self.dst["pelvis"][0]
        pelvis = [d + (s - r) * self.scale for s, r, d in zip(pose["pelvis"][0], rest_s, rest_d)]
        row = [raw[0], pelvis[0], pelvis[1], pelvis[2] + lift, lift]
        for b in self.names:
            row += list(local[b])
        return row


class Take:
    """A retargeted source clip that can be sampled at any time."""

    def __init__(self, rows, root_z):
        self.rows, self.root_z = rows, root_z
        self.times = [r[0] for r in rows]
        self.length = self.times[-1]

    def sample(self, t, width):
        t = min(max(t, 0.0), self.length)
        i = max(0, min(bisect.bisect_right(self.times, t) - 1, len(self.rows) - 2))
        a, b = self.rows[i], self.rows[i + 1]
        u = 0.0 if b[0] <= a[0] else (t - a[0]) / (b[0] - a[0])
        row = lerp(a[:5], b[:5], u)
        for k in range(5, width, 4):
            row += list(qslerp(tuple(a[k:k + 4]), tuple(b[k:k + 4]), u))
        return row

    def height(self, t):
        t = min(max(t, 0.0), self.length)
        i = max(0, min(bisect.bisect_right(self.times, t) - 1, len(self.rows) - 2))
        u = 0.0 if self.times[i + 1] <= self.times[i] else (t - self.times[i]) / (self.times[i + 1] - self.times[i])
        return self.root_z[i] + (self.root_z[i + 1] - self.root_z[i]) * u

    def crossing(self, level, start, rising):
        """First time from start at which the root passes level."""
        for i in range(len(self.rows) - 1):
            if self.times[i + 1] < start:
                continue
            a, b = self.root_z[i], self.root_z[i + 1]
            if (a < level <= b) if rising else (a > level >= b):
                return self.times[i] + (level - a) / (b - a) * (self.times[i + 1] - self.times[i])
        raise ValueError(f"root never {'rises past' if rising else 'falls to'} {level:.1f} cm")

    def apex(self, start):
        i = max((i for i in range(len(self.rows)) if self.times[i] >= start), key=lambda i: self.root_z[i])
        return self.times[i]


def build(segments, width, blend=6):
    """segments: (take, t0, t1, seconds) played back to back, retimed to the given lengths and
    resampled at 60 Hz. Joins cross-fade over blend frames so two takes never pop."""
    total = sum(s[3] for s in segments)
    frames = int(math.floor(total * 60 + 1e-6)) + 1
    times = [min(j / 60, total) for j in range(frames)]
    if times[-1] < total - 1e-6:
        times.append(total)
    rows, starts, acc = [], [], 0.0
    for s in segments:
        starts.append(acc)
        acc += s[3]

    def at(k, t):
        take, t0, t1, seconds = segments[k]
        return take.sample(t0 + (t1 - t0) * min(max((t - starts[k]) / seconds, 0.0), 1.0), width)

    for t in times:
        k = max(i for i in range(len(segments)) if starts[i] <= t + 1e-9) if t < total else len(segments) - 1
        row = at(k, t)
        if k > 0 and t - starts[k] < blend / 60:
            u = 0.5 + 0.5 * (t - starts[k]) / (blend / 60)
            prev = at(k - 1, t)
            mixed = lerp(prev[1:5], row[1:5], u)
            row = row[:1] + mixed + [v for k2 in range(5, width, 4) for v in qslerp(tuple(prev[k2:k2 + 4]), tuple(row[k2:k2 + 4]), u)]
        elif k + 1 < len(segments) and starts[k + 1] - t < blend / 60:
            u = 0.5 - 0.5 * (starts[k + 1] - t) / (blend / 60)
            nxt = at(k + 1, t)
            mixed = lerp(row[1:5], nxt[1:5], u)
            row = row[:1] + mixed + [v for k2 in range(5, width, 4) for v in qslerp(tuple(row[k2:k2 + 4]), tuple(nxt[k2:k2 + 4]), u)]
        row[0] = t
        rows.append(row)
    for i in range(1, len(rows)):  # one hemisphere per track, so interpolation takes the short way
        for k in range(5, width, 4):
            if sum(a * b for a, b in zip(rows[i][k:k + 4], rows[i - 1][k:k + 4])) < 0:
                rows[i][k:k + 4] = [-v for v in rows[i][k:k + 4]]
    return total, rows


def settle(take, start, width, cap=1.6):
    """Time after start at which the pelvis has stopped moving: the end of a recovery."""
    last = take.sample(take.length, width)
    for t in [start + .3 + j / 60 for j in range(int((take.length - start) * 60))]:
        if t - start >= cap:
            break
        if all(abs(take.sample(u, width)[3] - take.sample(u, width)[4] - (last[3] - last[4])) < 1.0
               for u in (t, t + .1, t + .2)):
            return t - start
    return min(cap, take.length - start)


def from_gasp(gasp, thief, names, width):
    rig = Retarget(gasp, thief, names)
    takes = {}
    for key, clip in TAKES.items():
        raw = gasp["clips"][clip]["frames"]
        root = gasp["tracks"].index("root")
        arc = key != "fall"
        takes[key] = Take([rig.frame(r, arc) for r in raw], [r[1 + root]["t"][2] for r in raw])
    stand, run, fall, land, runland = (takes[k] for k in ("stand", "run", "fall", "land", "runland"))
    log = {}

    # Standing jump: anticipation, rise to the apex, descent to the floor. The descent is the take's own.
    up = stand.crossing(1.0, 0.0, True)
    top = stand.apex(up)
    down = stand.crossing(0.0, top, False)
    half = ((top - up) + (down - top)) / 2
    jump = build([(stand, 0.0, up, up), (stand, up, top, half), (stand, top, down, half)], width, blend=0)

    # Running jump: the run takeoff to its apex, then the run landing from the same height down to
    # the floor and through its recovery.
    rup = run.crossing(1.0, 0.0, True)
    rtop = run.apex(rup)
    apex_height = run.height(rtop)
    rfrom = runland.crossing(apex_height, 0.0, False)
    rdown = runland.crossing(0.0, rfrom, False)
    rhalf = ((rtop - rup) + (rdown - rfrom)) / 2
    rtail = min(runland.length - rdown, 5.0 - rup - 2 * rhalf - .02)
    running = build([(run, 0.0, rup, rup), (run, rup, rtop, rhalf), (runland, rfrom, rdown, rhalf),
                     (runland, rdown, rdown + rtail, rtail)], width)

    # Landing: from the touchdown frame of the standing landing through its recovery.
    contact = land.crossing(0.0, 0.0, False)
    tail = min(land.length - contact, 4.9)
    landing = build([(land, contact, contact + tail, tail)], width, blend=0)

    loop = build([(fall, 0.0, fall.length, fall.length)], width, blend=0)
    recover = settle(land, contact, width)
    rrecover = settle(runland, rdown, width)
    timing = dict(JumpTakeoff=up, JumpSpan=2 * half, FallSpan=fall.length, RunTakeoff=rup, RunSpan=2 * rhalf,
                  RunLand=rup + 2 * rhalf, RunEnd=rup + 2 * rhalf + rrecover, RunCommit=rup + 2 * rhalf + .17,
                  LandEnd=recover, LandCommit=.13, FallLoops=1)
    log.update(takeoff=up, apex=top, touchdown=down, run_takeoff=rup, run_apex=rtop, run_apex_height=apex_height,
               run_join=rfrom, run_touchdown=rdown, land_contact=contact, scale=rig.scale,
               rest_gap_deg={b: round(v, 1) for b, v in rig.rest_gap.items() if v > .5},
               clamped_deg={b: round(v, 1) for b, v in rig.clamped.items()})
    clips = {JUMP: jump, FALL: loop, LAND: landing, RUNNING: running}
    log["pelvis_lift_cm"] = plant(clips, rig, names)
    return clips, timing, log, rig


# ---------------------------------------------------------------- checks
FEET = ("foot_l", "ball_l", "foot_r", "ball_r")


def lowest(row, rig, names):
    """Lowest foot point above the floor in this sample: gameplay floor plus the visual arc."""
    local = {"root": ((0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0))}
    for i, b in enumerate(names):
        t = (row[1], row[2], row[3] - row[4]) if b == "pelvis" else rig.dst[b][0]
        local[b] = (t, tuple(row[5 + 4 * i:9 + 4 * i]))
    world = Retarget.fk(local, rig.dst)
    return min((world[b][0][2] + row[4] - rig.dst_world[b][0][2], b) for b in FEET)


def plant(clips, rig, names, reach=8):
    """Raise the pelvis wherever a foot would sink past the skin tolerance, eased over a window
    of frames as a pelvis adjustment would, so the lift never pops."""
    lifted = {}
    for slot, (duration, rows) in clips.items():
        if slot == FALL:
            continue  # always airborne: the capsule holds it above any floor
        need = [max(0.0, -(SKIN - .2) - lowest(r, rig, names)[0]) for r in rows]
        wide = [max(need[max(0, i - reach):i + reach + 1]) for i in range(len(rows))]
        smooth = [sum(wide[max(0, i - reach // 2):i + reach // 2 + 1]) / len(wide[max(0, i - reach // 2):i + reach // 2 + 1])
                  for i in range(len(rows))]
        for r, a, n in zip(rows, smooth, need):
            r[3] += max(a, n)
        lifted[slot] = round(max(need), 2)
    return lifted


def inspect(clips, rig, names):
    """Joint rotations from the reference pose and the lowest foot point over every frame."""
    ref = {b: rig.dst[b][1] for b in names}
    rest_world = rig.dst_world
    floor_ref = {b: rest_world[b][0][2] for b in ("foot_l", "ball_l", "foot_r", "ball_r")}
    worst, floor = {}, {}
    for slot, (duration, rows) in clips.items():
        if slot == FALL:
            continue
        low = (1e9, 0.0, "")
        for row in rows:
            local = {"root": ((0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0))}
            for i, b in enumerate(names):
                q = tuple(row[5 + 4 * i:9 + 4 * i])
                t = tuple(row[1:4]) if b == "pelvis" else rig.dst[b][0]
                if b == "pelvis":
                    t = (t[0], t[1], t[2] - row[4])
                local[b] = (t, q)
                key = next((k for k in LIMITS if b.startswith(k)), None)
                if key:
                    angle = qangle(qmul(qinv(ref[b]), q))
                    if angle > worst.get(b, (0, None))[0]:
                        worst[b] = (angle, slot, round(row[0], 3))
            world = Retarget.fk(local, rig.dst)
            # Height above the floor: the gameplay floor plus the visual arc the capsule supplies.
            for b, z in floor_ref.items():
                low = min(low, (world[b][0][2] + row[4] - z, round(row[0], 3), b))
        floor[slot] = low
    flags = {b: v for b, v in worst.items() if v[0] > LIMITS[next(k for k in LIMITS if b.startswith(k))]}
    return {b: (round(v[0], 1), v[1], v[2]) for b, v in worst.items()}, flags, floor


def check(names, width, clips, timing):
    for key in CUTS:
        value = float(timing[key])
        assert math.isfinite(value) and 0 <= value <= 5, f"cut {key}={value}"
    assert set(clips) <= set(SLOTS) and clips, "only slots 14, 15, 25 and 27"
    for slot, (duration, frames) in clips.items():
        assert 0 < duration <= 5 and 2 <= len(frames) <= 302, f"clip {slot}: {duration:.2f} s, {len(frames)} frames"
        for j, row in enumerate(frames):
            assert len(row) == width, f"clip {slot} frame {j}: {len(row)} values, expected {width}"
            assert abs(row[0] - min(j / 60, duration)) <= 1e-4, f"clip {slot} frame {j}: not 60 Hz"
            for k in range(5, width, 4):
                n = math.sqrt(sum(v * v for v in row[k:k + 4]))
                assert abs(n - 1) < 1e-3, f"clip {slot} frame {j} track {names[(k - 5) // 4]}: not unit"
                row[k:k + 4] = [v / n for v in row[k:k + 4]]


def write(path, names, clips, timing):
    out = bytearray(struct.pack("<IIIIf", 0x50534147, 1, len(names), len(clips), 60.0))
    for name in names:
        raw = name.encode("ascii")
        out += struct.pack("<H", len(raw)) + raw
    out += struct.pack("<10f", *(float(timing[k]) for k in CUTS))
    out += struct.pack("<I", 1 if timing.get("FallLoops") else 0)
    for slot in sorted(clips):
        duration, frames = clips[slot]
        out += struct.pack("<ifi", slot, duration, len(frames))
        for row in frames:
            out += struct.pack(f"<{len(row)}f", *row)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(bytes(out))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--gasp", type=Path, help="JSON from JumpGASPExport.py")
    parser.add_argument("--thief", type=Path, help="Reference pose, StudyRig.json")
    parser.add_argument("--from-gesto11", action="store_true", help="copy the approved air clips (A/B identity test)")
    parser.add_argument("--out", type=Path, default=TARGET)
    parser.add_argument("--report", type=Path, help="write the anatomy and floor check here")
    args = parser.parse_args()
    if args.from_gesto11 == bool(args.gasp):
        parser.error("choose --from-gesto11 or --gasp with --thief")

    names, width, gesture = read_gesture()
    report = {}
    if args.from_gesto11:
        timing = APPROVED
        clips = {s: gesture[s] for s in SLOTS}
    else:
        if not args.thief:
            parser.error("--gasp needs --thief")
        gasp = json.loads(args.gasp.read_text(encoding="utf-8"))
        thief = json.loads(args.thief.read_text(encoding="utf-8"))
        clips, timing, log, rig = from_gasp(gasp, thief, names, width)
        worst, flags, floor = inspect(clips, rig, names)
        report = dict(timing=timing, events=log, joints=worst, over_limit=flags,
                      floor_cm={str(k): [round(v[0], 2), v[1], v[2]] for k, v in floor.items()})
        sunk = {k: v for k, v in floor.items() if v[0] < -SKIN}
        if sunk:
            print("Feet below the floor:", sunk)
            report["over_limit"] = dict(report["over_limit"], floor=str(sunk))
        if flags:
            print("Over the anatomical limits:", flags)
    check(names, width, clips, timing)
    write(args.out, names, clips, timing)
    if args.report:
        args.report.write_text(json.dumps(report, indent=1), encoding="utf-8")
    print(f"{args.out}: {len(clips)} clips, {len(names)} tracks, "
          f"{sum(len(f) for _, f in clips.values())} samples, fall loops={bool(timing.get('FallLoops'))}")
    return 1 if report.get("over_limit") else 0


if __name__ == "__main__":
    sys.exit(main())
