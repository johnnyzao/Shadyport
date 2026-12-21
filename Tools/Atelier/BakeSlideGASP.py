"""Retarget the Epic Game Animation Sample slide (Fab license) to SK_Ladrao, GASL v1."""
import argparse
import json
import struct
from pathlib import Path

from BakeJumpGASP import Retarget, Take, build, read_gesture
from BakeLocomotionGASP import check, constrain_ankles, floor_fix


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gasp", type=Path, required=True)
    parser.add_argument("--thief", type=Path, required=True)
    parser.add_argument("--out", type=Path, default=Path(__file__).resolve().parents[2] /
                        "Content/Shadyport/Motion/SlideGASP.bin")
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    names, width, _ = read_gesture()
    data = json.loads(args.gasp.read_text(encoding="utf-8"))
    rig = Retarget(data, json.loads(args.thief.read_text(encoding="utf-8")), names)
    segments = []
    cuts = {}
    for part, start, end, duration in [
        ("Into_Lfoot", .82, 1.24, .35),
        ("Loop", 0, .5, .50),
        ("Out_Moving_Run", .23, 1.26, .65),
    ]:
        key = "M_Relaxed_Slide_FootOut_" + part
        raw = data["clips"][key]["frames"]
        take = Take([rig.frame(r, False) for r in raw], [0.] * len(raw))
        cuts[key] = (start, end, duration)
        segments.append((take, *cuts[key]))
    clips = {11: build(segments, width)}
    constrain_ankles(clips, rig, names)
    lift = floor_fix(clips, rig, names, reach=4, clearance=1.35)
    joints, over, floor = check(clips, rig, names, width)
    report = dict(cuts=cuts, joints=joints, over_limit=over, floor_cm=floor, lift_cm=lift)
    args.report.write_text(json.dumps(report, indent=2), encoding="utf-8")
    if over:
        raise ValueError(over)
    duration, rows = clips[11]
    out = bytearray(struct.pack("<IIIIf", 0x4C534147, 1, len(names), 1, 60.))
    for name in names:
        out += struct.pack("<H", len(name)) + name.encode("ascii")
    out += struct.pack("<iffi", 11, 0., duration, len(rows))
    for row in rows:
        out += struct.pack(f"<{width}f", *row)
    args.out.write_bytes(out)
    print(duration, len(rows), floor, lift, [round(r[3]) for r in rows[::6]])


if __name__ == "__main__":
    main()
