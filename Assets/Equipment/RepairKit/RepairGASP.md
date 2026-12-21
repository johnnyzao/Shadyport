# RepairKit · approved repair

The variant combines the hip movement of `M_Neutral_Stand_Idle_Loop` and
`M_Neutral_Crouch_Idle_Loop` from the Game Animation Sample (Epic Games, Fab
content licence) with the five tightenings of `Anim_RepairCar_ClayGraph.usda`.
GASP does not provide a mechanic take. The `LocomotionGASP.bin` bank is the
one from the locomotion study. Enabling the gesture keeps the walk and the weapon carry.

The gesture follows the replicated phase of the case. For six seconds the
character follows the opening of the bonnet, rests the left hand, moves the screwdriver to
another point between 3.1 and 3.6 s and tests the part before standing up. The
Mareta penalty extends the gesture to 6.5 s. The hands use targets relative to the shoulders.
The player has to stand facing the engine. There is no specific fit
for each vehicle.

## Comparison and test

In development, `Tools/Atelier/Repair.ps1 GASP` selects the study and
`Tools/Atelier/Repair.ps1 Original` selects the old gesture. Use `-Port` to
choose a single Live session. The startup option `-RepairGASP` forces the GASP base.

In the TestZone, use `-ShadyportPoseMotionTest -PoseRepair -PoseRepairCar -RepairGASP -UseFixedTimeStep -FPS=60`
with `-PoseSkin=<pasta>` and `-PoseShots=<pasta>` in output. The test forces the gesture
and the bonnet of the Tidal GT, without using up inventory. Check the 360 frames with
`Tests/amplitudes.py` and `Tests/skin.py`. The correction of the resting posture follows the blend of the gesture. The arm solver stays active until the hands move away from the thighs and acts again on the way out. The neck correction also applies at rest with the variant on. The layered version with the corrected wrist was approved and is the default.


## Grip and sound of the screwdriver

In both variants, the axis of the handle follows the knuckles and sits on the
inner side of the closed fingers. The tool only appears after the hand closes.
Also run `python Tests/screwdriver.py <pasta>` on the export from
Unreal. The test checks the position of the handle in relation to the palm, the closing of the
middle finger and the orientation of the shaft. A minimum distance of zero between hand and
tool, on its own, also occurs when the handle goes through the palm.

The five tightenings start at 0.96, 1.45, 3.00, 3.92 and 4.88 s. The Mareta
keeps the relative phases in the 6.5 s version. The `Screwdriver` bank has three
takes per duration, synthesised locally by `Tools/Audio/render_screwdriver.py`.
The originals are in `Assets/Shared/Audio/Screwdriver/` and the packages
in `Content/Shadyport/Audio/Screwdriver/`. The bonnet sound is independent.

## Layered repair · approved

Native adaptation of the overlay principle of [GASPALS](https://github.com/PolygonHive/GASPALS)
to the Shadyport solver in UE 5.9. It does not import the PolygonHive project.
The locomotion session keeps the carry and the shared infrastructure. Here the blend
is exclusive to the standing RepairKit, on top of the GASP base. The curves for the gaze, torso,
left support and tool hand are independent. The support is defined in
character space before the IK and the transfer of the screwdriver starts after
the third tightening. The height uses the bonnet axis with a correction limited to
âˆ’2/+7 cm. The player still needs to face the engine.
The adjustment is approximate and does not guarantee the fit on every model.

In the Live session use `Tools/Atelier/Repair.ps1 GASPALS -Port 18594` and
`Tools/Atelier/Repair.ps1 GASP -Port 18594` to compare. For the automated
test use the default layers and, in the reference, `-ExecCmds="Shadyport.RepairLayers 0"`. Compare two
exports with `python Tests/repair_layers.py <gasp> <camadas>`.
On the Tidal GT, TestZone at 60 Hz, the maximum separation of the left wrist at the support
went from 9.10 to 0.00 cm in mesh space. On the right it went from 21.63 to
5.74 cm and from 15.85 to 4.86 cm in the two measured intervals. The wrist
measurement does not measure contact between the tip of the screwdriver and the engine.

### Right wrist

The gesture shares the axial rotation between the two twist bones of the right
forearm and limits the residual bend to 16° with the full grip. To inspect
the tool side, add `-PoseRepairWrist -StreetPick -StreetSex=1 -StreetBody=1`
to the test with captures. Run `python Tests/repair_wrist.py <pasta>` in addition to the
skin, amplitude and screwdriver tests. On body 1 of the female model, the largest
rotation difference between the last twist bone and the hand during the work
went from 45.16° to 19.43°. This measurement includes flexion and twist.
