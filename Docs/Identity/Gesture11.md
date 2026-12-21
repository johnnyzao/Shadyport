# Gesture 11 in Shadyport

The in-game bank keeps 24 actions of the gallery approved on 15 December 2026. The game reads `Content/Shadyport/Motion/Gesture11.bin` through the Unreal file system. The folder is included in UFS. The game works without Chrome and without the study folder.

## Reproduce

With Unreal 5.9, Chrome and Playwright, run `node Tools/Atelier/BakeGesture11.cjs` in the Shadyport root. The optional second argument is the folder of the approved gallery. The exporter uses the skeleton hierarchy of the studies (`Tools/Atelier/StudyRig.json`) and checks the transforms. The 2 188 samples keep the source identifiers.

## Playback and limits

The third-person animation with free hands uses the local rotations and the position of the pelvis. The normal transition lasts 160 ms. The equipment keeps its torso and arm layer. The movement speeds, the collision and the jump height remain the responsibility of CharacterMovement. The airborne phase follows the vertical speed. The standing jump combines the segments of rise, fall and landing. The running jump comes in at the push-off of track 27.

Gliding and swimming correspond to the Unreal flying and swimming modes. Climbing an obstacle has no dedicated game action. The crouched retreat uses the lift of the low step with the foot directed backwards, because there was no track for it in the gallery.

## Verification

In Development, `-Gesture11Clip=N` plays one of the 24 actions. The indices go from 0 to 27, excluding 11, 12, 13 and 23. Use 22 for the climb, 26 for the complete jump and 27 for the running jump.

In the Bay, `-game -ShadyportWalkthrough -ShadyportLocomotionTest -ShadyportMotionCheck -ShadyportFreeHandsTest` checks the samples on the skeleton and the locomotion route. For a trial without rendering add `-nullrhi -benchmark -fps=90`. Look for `Gesture11 parity` and `SHADYPORT_TEST` in the log. The first compares the tracks with the exported file. The second assesses the game with the controls and the physics active.

## Left arm with equipment

The reference for this layer is the [interaction with items](../../.runtime/previews/gesto-11/itens/index.html) of commit `b93e534`. In third person, `FShadyportFreeArm` uses the 12 control poses, the cycles of 1.28 s, 0.60 s and 0.51 s and the 215 ms response of the aim. The layer comes in during the last 35% of the draw gesture and precedes the shoulder switch. The right hand keeps the trajectory of the game.

After compiling ShadyportEditor Win64 DebugGame, run `node Tests/gesture11_arm.cjs` in the root. Add `--dx12` to render or `--30fps` for the in-match trial at 30 fps. The test reads the gallery in Chrome without changing the files. It compares 2 434 samples of the MK4-A and the PX9-S on five bones, from the clavicle to the index finger, with the same input posture. It checks separately the final pose in a match with `ShadyportAimPoseTest`. The angular comparison isolates the arm layer and does not measure the visual equivalence of the whole body.

## GASP run and sprint (approved on 21 December 2026)

`Content/Shadyport/Motion/RunGASP.bin` replaces tracks 2 and 3 in every version. Source: Epic's Game Animation Sample (Fab, UE 5.9, Fab content licence), `M_Neutral_Run_Loop_F` and `M_Neutral_Sprint_Loop_F`. The [locomotion page](../Locomotion.md) has the behaviour.

To reproduce:
1. Run `Tools/Atelier/LocomotionGASPExport.py` in the GASP project, with `SHADYPORT_LOCOMOCAO_OUT` indicating the output JSON.
2. Run `python -B Tools/Atelier/BakeRunGASP.py --gasp <gasp.json> --report <report>`. It returns an error if a joint leaves its range.
3. Convert `Assets/Characters/Motion` with `RetargetDriver.py`, as in its [README](../../Assets/Characters/Motion/README.md).

<a id="salto-gasp-aprovado-a-18-de-dezembro-de-2026"></a>
## GASP jump (approved on 18 December 2026)

The approved jump, fall and landing come from `Content/Shadyport/Motion/JumpGASP.bin`: mocap from Epic's Game Animation Sample (Fab, UE 5.9, Fab content licence) adapted to the player skeleton in the same 25 tracks of Gesture 11. It replaces tracks 14, 15, 25 and 27 and brings its own timings. The standing jump and the running jump have their own descent. The looped fall only comes in when the fall exceeds the speed of the jump, and that fall ends in the landing. It is the default in all versions, including the distribution. In development, the old jump of Gesture 11 stays available only for comparison: `.\Tools\Atelier\Jump.ps1` toggles the open Live session through the MCP port, without a console (`GASP` or `Gesture11` forces one of the sides), and `Shadyport.Jump 1` / `0` in the console also work.

To reproduce:
1. Run `Tools/Atelier/JumpGASPExport.py` in the GASP project, with `SHADYPORT_SALTO_OUT` indicating the output JSON.
2. Run `Tools/Atelier/Gesture11Ref.py` in Shadyport, with `SHADYPORT_GESTURE11_REF` indicating the output JSON.
3. Run `python Tools/Atelier/BakeJumpGASP.py --gasp <gasp.json> --thief <ladrao.json> --report <relatório>`.

The bake keeps the rotations within the joint limits, measured by the total angle in relation to the reference pose. It raises the pelvis where a foot would go down more than 1.2 cm below the ground and returns an error if any limit fails. `--from-gesto11` generates a file with the approved tracks, to confirm that the connected alternative stays identical to Gesture 11.

## GASP locomotion (under review) and weapon carry up (approved on 18 December 2026)

A/B study, not approved yet. It only exists in development and the game starts with Gesture 11.

**Locomotion.** `Content/Shadyport/Motion/LocomotionGASP.bin` brings 16 Neutral cycles from the Game Animation Sample (Fab, UE 5.9, Fab content licence), adapted to the player skeleton in the tracks of Gesture 11 with the same retarget and the same limits as the jump. They replace Idle, Walk, Run, Sprint, Back, RunBack, Left, Right, the diagonals, Crouch, LowWalk, LowLeft, LowRight and the turns in place. Each cycle is a complete stride that starts at the support of the left foot, so the phase passes from one pace to the next on the same foot. The cadence follows the speed of the capsule between 0.75× and 1.4× of the original take. The start and the stop of Gesture 11 are left out and the cycles make the direct transition to the idle. The climb, the glide and the approved GASP jump do not change. The speeds of the takes are: walk 200, run 500, sprint 700, sideways 350, back 150/300 and crouched 225/200 cm/s.

**Weapon carry (approved on 18 December 2026).** All weapons go up: the weapon goes upright, only in the right hand and beside the head, with the grip at shoulder height and the barrel towards the sky (`Shadyport.CarryUp`, 84°). The left arm is loose and swings with the stride. It applies with Gesture 11 and with GASP. The old carry with one hand beside the leg and the studies with two hands down and with the pistol up were removed on the same day. The transitions follow the clock of the draw and stow gesture (Gesto10): when stowing, the weapon goes down as the gesture moves back; when drawing, it goes up from the holster straight upwards in the last third of the gesture. When switching weapon, the gesture turns at the holster: one weapon goes in and the other comes out in the same movement, without the empty hand returning to rest. When reloading, it goes down in 0.2 s; when aiming, it leaves the carry with the same curve with which the aim pose comes in (215 ms envelope). When crouched, the layers specific to that action stay. The official tests are done with the MK4-A; the old pistol (`SM_Charcoal`) is still broken.

To toggle in the Live session, without a console: `.\Tools\Atelier\Locomotion.ps1` toggles the locomotion. `GASP` turns on the GASP locomotion and `Gesture11` returns to the approved one. On the command line, use `-LocomotionGASP`.

**Layers of the standing carry · under review.** In the TestZone solo, in development, `Insert` toggles A (current carry, default) and B (`Shadyport.CarryLayers`). Try running and sprinting with the MK4-A or the PX9-S and switch shoulder with `N`. The choice is local and is not saved. Variant B reads the normalised stride, blends the free arm with the corresponding take of `LocomotionGASP.bin` and uses rotations relative to the average of the take on the spine, neck and clavicles before solving the grip. When aiming, the stride layer loses weight. In B, the final corrections of the neck, shoulders, wrists, legs and feet stay active when standing with a weapon, including the aim. The grip is adjusted per weapon and per shoulder. The extra rotation of the MK4-A stock disappears when aiming. The root and the pelvis follow A. The selected locomotion bank stays. The promotion of B depends on the player's approval.

**Coverage of carry B · 18 December 2026.** In the tested configurations, MK4-A and PX9-S passed. R-880, AWX, KA-47, MX7 and GR-12 respect the ranges but go through the body. The seven utilities keep the joint deviations of A. Review the grip when switching from GR-12 to Mist on the right. Keep A as the default. The network trial with B is separated from normal matches by the test argument `-ShadyportGestureNet` on TestZone clients.

With the Development module up to date, run `python Tests/carry_testzone.py catalog` and repeat with `--control` for A. In each output folder, use `Tests/carry_catalog.py` to confirm the presence of the models, `Tests/amplitudes.py` for the limits and `Tests/skin.py` for the contacts. The capture collects one in every three vertices in all the frames of the measured window. For the network, use `python Tests/carry_testzone.py net` with and without `--control`. The network test covers MK4-A and PX9-S with two local clients. For timings, run `python Tests/carry_testzone.py pairs` and analyse the file `pairs.log` with `Tests/carry_fps.py`. The paired sequence starts in A, switches to B, repeats B and returns to A in each movement.

To repeat the comparison, use the TestZone with `?Admin?Parque?Profile=1?Kit`, rendering, a fixed step at 60 Hz, `-ShadyportPoseMotionTest -PoseLayerAB -PoseEveryFrame -PoseSkin=<pasta>` and the log `run.log` in the same folder. The test presses Insert once, so run A starts with `-CarryLayers` and B without that argument. Keep the two runs in separate new folders and wait for them to finish before opening the binaries. Run `python Tests/carry_layers.py <A> <B>` for isolation and `Tests/amplitudes.py` and `Tests/skin.py` in each folder for anatomy.

To reproduce:
1. Run `Tools/Atelier/LocomotionGASPExport.py` in the GASP project, with `SHADYPORT_LOCOMOCAO_OUT` indicating the output JSON.
2. Run `python Tools/Atelier/BakeLocomotionGASP.py --gasp <gasp.json> --thief <ladrao.json> --report <relatório>`, with the `ladrao.json` from `Gesture11Ref.py`.

The bake of 18 December does not exceed any joint limit. It held the left knee at 149.5° (it came at 151.2°) and the right ankle at 49.5° (it came at 50.4°). The pelvis rises at most 1.7 cm when crouched so the feet do not go through the ground.

## Crouching in eight directions · default of 18 December 2026

Active by default. In Live sessions, use `Tools/Atelier/Locomotion.ps1 -Agachado 0` to compare with the previous one and `-Agachado 1` to return. If the file is missing or invalid, the game uses the previous crouch. It keeps the standing locomotion selection. With a weapon at rest, the torso and the free arm follow the unarmed stride. The weapon arm keeps the approved raised carry. Aiming and firing recover the grip of the weapon.

**Low torso (approved on 21 December 2026).** Crouched, firing, aiming and reloading raise only the arms and the weapon. The spine and the neck keep the lean of the stride (`UShadyportBodyMesh::KeepLowTorso`), so the head and its hit area no longer rise and fall with every shot. The weapon keeps its place in front of the eyes and the neck stays inside its range. The hold lasts 1.2 s after the last crouched shot (`ShadyportFps::CrouchShotHold`), so spaced shots share it. The R-880 keeps its own time. Two cases still raise the torso: throwing utilities, so the hand clears low cover, and reloading the GR-12, whose drum swings on a path that would cross the leaning head. In Development, `Shadyport.LowTorso 0` returns to the previous rise to compare.

`python Tests/low_fire.py run <folder>` measures the nine weapons standing still, walking, strafing, looking up and down and reloading, on both shoulders. Add `--control` in another folder and compare with `python Tests/low_fire.py check <folder> --against <control>`. Expected: `PASS low_fire 126 cases`. Before, the head rose 26 to 29 cm on each shot on the move. Now it stays within 3 cm, or 5 cm on the GR-12. Still to be validated: another player's view over the network and the performance.

Source in Epic's Game Animation Sample (Fab, Fab content licence), UEFN Mannequin, M_Neutral_Crouch_Idle_Loop and M_Neutral_Crouch_Loop_{F,LL,RR,B,FL,FR,BL,BR}. Export as in the locomotion section and pass `--crouch-only --out Content/Shadyport/Motion/CrouchGASP.bin` to BakeLocomotionGASP.py. The indices 28–32 are exclusive to this file. The support correction of the forward stride uses the 55-interval cycle of that take.

In the TestZone, Development at 60 Hz, `-ShadyportPoseMotionTest -CrouchGASP -PoseSkin=<pasta>`, pose_motion and the measurements of joints and skin collisions passed in 288 samples of low and low_walk (designs 0 and 1, two shoulders). The collection keeps one frame in every two and did not return the mesh of the weapons. Still to be validated are the grips and the barrels, the remaining directions, the transitions, the low aim and the unarmed body. Local evidence in `output/crouch-8way-1218/v6/`.

The [slide study](../Future/Slide/README.md) stayed in the archive.
