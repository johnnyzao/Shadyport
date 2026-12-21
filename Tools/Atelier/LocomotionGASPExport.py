"""Exports the Game Animation Sample ground loops for BakeLocomotionGASP.py (UE 5.9 Python commandlet).

Run on the GASP project, never on Shadyport:
  UnrealEditor-Cmd.exe <GameAnimationSample.uproject> -run=pythonscript -script=<this file>
      -NullRHI -NoSound -unattended -nop4 -NoLiveCoding
with SHADYPORT_LOCOMOCAO_OUT naming the JSON to write. Same layout as JumpGASPExport.py: the UEFN
mannequin's reference pose and, at 60 Hz, the local transforms of root and the Gesture 11 tracks.
The root keeps its motion, so the bake can measure each loop's speed and direction.
"""
import json
import os
from pathlib import Path
import unreal as ue

TRACKS = ["root", "pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "neck_02",
          "head", "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "thigh_l", "calf_l", "foot_l", "ball_l",
          "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r", "thigh_r", "calf_r", "foot_r", "ball_r"]
BASE = "/Game/Characters/UEFN_Mannequin/Animations/"
CLIPS = ["Idle/M_Neutral_Stand_Idle_Loop", "Idle/M_Neutral_Crouch_Idle_Loop",
         "Idle/M_Neutral_Idle_turn_left", "Idle/M_Neutral_Idle_turn_right",
         "Walk/M_Neutral_Walk_Loop_F", "Walk/M_Neutral_Walk_Loop_B",
         "Walk/M_Neutral_Walk_Loop_LL", "Walk/M_Neutral_Walk_Loop_RR",
         "Run/M_Neutral_Run_Loop_F", "Run/M_Neutral_Run_Loop_B", "Run/M_Neutral_Run_Loop_FL", "Run/M_Neutral_Run_Loop_FR",
         "Run/M_Neutral_Run_Loop_LL", "Run/M_Neutral_Run_Loop_LR", "Run/M_Neutral_Run_Loop_RL", "Run/M_Neutral_Run_Loop_RR",
         "Sprint/M_Neutral_Sprint_Loop_F",
         "Crouch/M_Neutral_Crouch_Loop_F", "Crouch/M_Neutral_Crouch_Loop_LL", "Crouch/M_Neutral_Crouch_Loop_RR"]
CLIPS += ["Crouch/M_Neutral_Crouch_Loop_" + direction for direction in ("B", "FL", "FR", "BL", "BR")]


def transform(t):
    return {"t": list(t.translation.to_tuple()), "q": list(t.rotation.to_tuple())}


mesh = ue.load_asset("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin")
reader = ue.SkeletonModifier()
if not mesh or not reader.set_skeletal_mesh(mesh):
    raise RuntimeError("Cannot read SKM_UEFN_Mannequin")
reference = {b: dict(transform(reader.get_bone_transform(b, False)), parent=str(reader.get_parent_name(b))) for b in TRACKS}

clips = {}
names = [ue.Name(b) for b in TRACKS]
for path in CLIPS:
    anim = ue.load_asset(BASE + path)
    if not anim:
        raise RuntimeError("Missing " + path)
    length = anim.get_play_length()
    frames = []
    count = int(length * 60 + 1e-4)
    for j in range(count + 1):
        time = min(j / 60.0, length)
        frames.append([time] + [transform(p) for p in ue.AnimationLibrary.get_bone_poses_for_time(anim, names, time, False)])
        if time >= length:
            break
    clips[path.split("/")[-1]] = {"length": length, "frames": frames}

Path(os.environ["SHADYPORT_LOCOMOCAO_OUT"]).write_text(
    json.dumps({"tracks": TRACKS, "reference": reference, "clips": clips}), encoding="utf-8")
ue.log("Locomocao GASP export: %d clips" % len(clips))
