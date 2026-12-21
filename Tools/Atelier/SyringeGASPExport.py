"""Exports the Game Animation Sample ground get-up clips for BakeSyringeGASP.py (UE 5.9 Python commandlet).

Run on the GASP project, never on Shadyport:
  UnrealEditor-Cmd.exe <GameAnimationSample.uproject> -run=pythonscript -script=<this file>
      -NullRHI -NoSound -unattended -nop4 -NoLiveCoding
with SHADYPORT_SERINGA_OUT naming the JSON to write. It records the UEFN mannequin's reference pose
and, at 60 Hz, the local transforms of root and the Gesture 11 tracks for each source clip.
"""
import json
import os
from pathlib import Path
import unreal as ue

TRACKS = ["root", "pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "neck_02",
          "head", "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "thigh_l", "calf_l", "foot_l", "ball_l",
          "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r", "thigh_r", "calf_r", "foot_r", "ball_r"]
BASE = "/Game/Characters/UEFN_Mannequin/Animations/Ragdoll/"
CLIPS = ["M_ragdoll_getup_" + pose + "_" + side for pose, sides in (("crouch", "LRFB"), ("stand", "LR")) for side in sides]


def transform(t):
    return {"t": list(t.translation.to_tuple()), "q": list(t.rotation.to_tuple())}


mesh = ue.load_asset("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin")
reader = ue.SkeletonModifier()
if not mesh or not reader.set_skeletal_mesh(mesh):
    raise RuntimeError("Cannot read SKM_UEFN_Mannequin")
reference = {}
for bone in TRACKS:
    reference[bone] = dict(transform(reader.get_bone_transform(bone, False)), parent=str(reader.get_parent_name(bone)))

clips = {}
names = [ue.Name(b) for b in TRACKS]
for clip in CLIPS:
    anim = ue.load_asset(BASE + clip)
    if not anim:
        raise RuntimeError("Missing " + clip)
    length = anim.get_play_length()
    frames = []
    count = int(length * 60 + 1e-4)
    for j in range(count + 1):
        time = min(j / 60.0, length)
        poses = ue.AnimationLibrary.get_bone_poses_for_time(anim, names, time, False)
        frames.append([time] + [transform(p) for p in poses])
        if time >= length:
            break
    clips[clip] = {"length": length, "frames": frames}


Path(os.environ["SHADYPORT_SERINGA_OUT"]).write_text(
    json.dumps({"tracks": TRACKS, "reference": reference, "clips": clips}), encoding="utf-8")
ue.log("Syringe GASP export: %d clips" % len(clips))
