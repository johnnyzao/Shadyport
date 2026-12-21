# Shadyport · PvP movement and combat

Study of 14/12/2026 on base 8ca247f. The damage and the proximity retraction are implemented. The exit, the changes of direction and the rhythm remain under study. The movement parameters are proposals for Shadyport, without measurements on FiveM servers.

## What can be verified in FiveM

- **Drop.** The Cfx.re reference for [TASK_LEAVE_VEHICLE](https://github.com/citizenfx/natives/blob/master/TASK/TaskLeaveVehicle.md) lists normal exit (0), exit without closing the door (256), repositioning (16) and jump (4160). It is a list obtained from scripts, with exceptions indicated in the source itself. It does not establish when the server accepts the first action on foot. To compare two configurations, film the same place and speed and separate request, first footfall, control and accepted action. The door may keep moving after control is recovered.
- **Tight space.** A [development report on the Cfx.re forum](https://forum.cfx.re/t/force-player-into-gun-too-close-to-wall-animation/5133723) describes automatic retraction and unavailability of the action next to a wall or door. The answer suggests a space test. It does not confirm thresholds or identical behaviour next to players. Including characters is a decision to try in Shadyport.
- **Stance.** [SET_PED_MOVEMENT_CLIPSET](https://github.com/citizenfx/natives/blob/master/PED/SetPedMovementClipset.md) lets you change the locomotion and the transition. The optional resource [px_stance](https://forum.cfx.re/t/stance-control-px-stance-crouch-prone-action-mode-management/5101685) announces crouching, crawling and turning off the post-action combat stance. The author notes an experimental variant without synchronisation. A server that installs that resource can show a different recovery from another that keeps the original behaviour.
- **Reversals.** A [2021 OneSync report with video and discussion](https://forum.cfx.re/t/onesync-sync-issue-with-movement-spam/4777228) associates quick changes of direction while running with discontinuities seen by third parties. It is historical evidence of a synchronisation problem. It does not establish that it persists today. Measure the remote view separately.

## Current Shadyport and proposal for trial

[Dismount](../Source/Shadyport/Gameplay/Vehicles/ShadyportCar.cpp) looks for ground and space at the sides and ends. Above 420 cm/s in magnitude it excludes positions in the car's trajectory. Without a place, the normal request fails. On success it frees the seat, repositions and orients the view by the car. [ResolveAttempt](../Source/Shadyport/Gameplay/ShadyportCharacter.cpp) requires being on foot and validates phase, load, fire rate, switch and reload. The occlusion of a contact after consuming ammunition is different from refusing the action before the consumption.

Separate three independent states. The position belongs to the server, the camera responds locally and the silhouette communicates the state to the other players. No visual transition should hold back the next command.

| Axis and proposed transition | Condition, cancellation and signal |
| --- | --- |
| Occupant → request → on foot | Keep the exterior view until there is a valid exit. If it fails, keep the occupancy and signal the refusal once. On success recover the chosen perspective and accept movement on the first step. Test keeping the direction of the view against the current rotation towards the car. |
| On foot → available or retracted | Assess space right at the exit. Do not store clicks made while still in the car. Reassess only continuous commands still pressed. Entering the car or elimination clears pending intentions. |
| Available → retracted | Try a short front volume at chest level, radius 8 cm and extension 45 cm, relative to the stance. Include scenery and capsules of other players, even allies. Ignore one's own. Predict locally and confirm on the server before changing ammunition, initial protection or fire rate. Show arms close to the body in both views. Keep movement, mouse and reload. |
| Retracted → available | Require 55 cm free during two consecutive steps to avoid oscillations. Restart the count if there is a new contact. Return to the requested stance without repeating rejected clicks. Changing perspective never clears the block. A switch reassesses space at the end. |
| Free ↔ aim ↔ run | Give priority to the active aim over the run. Releasing or toggling recovers the requested pace. Keep the [camera](Identity/Camera.md) modes. In the A/D reversal invert the acceleration immediately and let the speed cross zero, without rotating the view or adding an impulse. |
| Run → crouch | Ctrl also crouches while sprinting. Releasing raises the character when there is space. |

For the arcade reading, compare the side silhouette of running, aiming and retraction at the same distance. Shoulders and elbows should make it possible to tell the three states apart even without the HUD. Avoid recovery pauses imposed on the locomotion. Rig and poses are left for the animation session.

### Proposed acceptance protocol

PC, 60 and 120 fps, solo and two clients with 0 and 50 ms of configured delay. Record 20 repetitions per condition, time of the request and of each decision on the same clock, p95 and worst case. Separate the network time from the local delay.

1. Car stopped, 420 and 421 cm/s, both directions, one side closed and all sides closed. Zero overlaps and zero actions accepted before the exit. With space, without other restrictions, accept on the first server step after receiving the valid command. Local response to movement within one frame after confirmation.
2. Wall, corner, ally and opponent approaching and moving away, standing and crouched. Intersperse camera switch, reload and car exit. Zero consumption during a block, zero late actions from a released click and a single state change per complete crossing. Check both clients.
3. Alternate A/D every 250 ms for 10 s with and without running and aiming. Compare the distance with a continuous run of equal duration and stance. No gain above 1%. Measure inversion of the acceleration within one step and remote corrections above 20 cm, target zero without packet loss. Correctly identify at least 18 of 20 random silhouettes at 15 m.

## Proximity retraction implemented

In [ShadyportCharacter.cpp](../Source/Shadyport/Gameplay/ShadyportCharacter.cpp), the character on foot tests a spherical volume of radius 8 cm from 24 cm below eye height, in the direction of the view. It travels 45 cm to retract and 55 cm to release. Against a flat front wall, the total reach is therefore 53 and 63 cm from the axis of the character. It counts the visibility collision of scenery and characters, including allies. The shoulder camera does not move the origin. Utilities and carrying loads are left out.

The block is immediate and ends at the first free assessment beyond the margin, dispensing with the two steps proposed above. The animation takes about 83 ms per direction. The 10 cm margin avoids oscillations without adding waiting to the command. A released click or an interrupted series are not queued. The continuous mode responds again if the button stays pressed. The server repeats the proof with the orientation of the request before spending ammunition, removing protection or changing the fire rate. The owner predicts the retraction and the observers receive the state from the server.

## Origin of the shot in third person

The shoulder camera is 172 cm from the ground standing and 151 cm crouched, always above the eyes. The crosshair chooses the aimed point and the server checks the cover from the body, at the height of the aim ray, standing or crouched. A car or a low wall that is below the crosshair does not receive the shot. Vehicles only receive the shot when they are under the crosshair: with the dot free in the opening of a window, the pillar beside it does not divert it. In the scenery, the shot leaves from the weapon line, inside the body, so a corner that covers it also blocks the shot, even if the shoulder is already exposed. With a ceiling just above the head, the check starts from the eyes. Since 20 December 2026, when crouched behind a car or a low wall, the shot leaves from the top of the exposed head, at most at the height of the camera, and whoever is on the other side can return fire. To repeat the trial, open the TestZone and run `Shadyport.TestLowShot`. Expect SHADYPORT_LOWSHOT PASS.

## Effective damage integrated

Values of [Designs](../Source/Shadyport/Gameplay/ShadyportRules.h) kept for compatibility with [DanoPorZona](DamageByZone.md). This table complements the previous one with the current distance falloff and protection. Values per contact up to the first limit. Between limits, linear interpolation down to the minimum percentage, kept from there on.

| Model | Head | Torso | Arms | Legs | Range in m | Minimum |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| MK4-A | 93 | 31 | 25 | 22 | 20–60 | 55% |
| PX9-S | 60 | 24 | 19 | 17 | 12–40 | 50% |
| R-880 | 18 | 12 | 10 | 8 | 6–20 | 20% |
| AWX | 150 | 90 | 72 | 63 | 50–150 | 75% |
| KA-47 | 90 | 30 | 24 | 21 | 25–70 | 60% |
| MX7 | 44 | 20 | 16 | 14 | 10–35 | 45% |
| GR-12 | 36 | 22 | 18 | 15 | 10–30 | 35% |

[HitRunner](../Source/Shadyport/Gameplay/Equipment/ShadyportCombat.cpp) requires authority, a distinct target on foot and contacts. In the city, civilians are excluded. The server calculates the head mask. On the rest of the body, a relative height below −0.15 counts as legs, then an absolute sideways offset ≥ 0.55 of the radius counts as arm, remaining contacts as torso. Team, initial protection and exhausted health cancel the loss.

DamageEvent adds the contacts per target after adjusting each distance and rounds once to the nearest integer, with halves up. All zones first discount the [protection](Economy.md#proteção-dos-coletes), at most 100 with 4, 3, 2 or 1 plates. The rest discounts health down to zero. The confirmation includes both losses. With 100+100, 150 leaves 50+0. With 7+25, 73 confirms only 32. Seven contacts of 12 at 25 m add up to 16.8 and confirm 17.

### Repetition

- In a new folder in output, in the MSVC x64 development terminal, run `cl /std:c++20 /EHsc ../../Tests/DamageBalance.cpp` and `DamageBalance.exe`. Repeat with `../../Tests/rules.cpp` and `rules.exe`. Keep the assertions active.
- Unreal 5.9 Development Editor, TestZone at `/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1 -game`, run `Shadyport.TestDamageZones`. Expect SHADYPORT_DAMAGE PASS checks=163/163 and SHADYPORT_VEST_ZONES PASS. The count 155 of the old document is out of date.
- In the root, `./Tests/DamageNet.ps1` and `./Tests/DamageNet.ps1 -LagMs 50` with the Unreal queue free. Expect 66 equal events between server, attacker and victim per run. The last four alternate nearby player, free space, wall and free space. Since 21 December 2026 the trigger never locks: beside the nearby player and the wall the round is spent, the wall protects whoever is behind it and the weapon folds again after the shot. In solo also check SHADYPORT_CLEARANCE PASS. The vest matrix is local.

### Results of 14/12/2026

Windows x64, Unreal 5.9, Bay in training. MSVC passed 196 combinations, aggregation and rules.cpp. Solo without rendering passed 163/163 and the two additional vest cases. SHA-256 of the module UnrealEditor-Shadyport.dll in solo `9A85C79A997228F636BB792F54314BE67811ABD0BC4B0026764A9141DBAD857D`.

The first network trial expected maximum damage even outside the initial range. The independent expectations in [ShadyportDamageNet.cpp](../Source/Shadyport/Tests/ShadyportDamageNet.cpp) were corrected, preserving the geometry. Control example, PX9-S to the torso at 16.6 m of contact gives 24 × (1 − 0.5 × 4.6 / 28) ≈ 22. After recompiling, a dedicated server and two clients with off-screen rendering passed 62/62 at 0 and 62/62 at 50 ms requested, with identical values in both series. SHA-256 of the network module `FBD32B32921E300B126D15B84B7182F3D01636A425CDEB2D2C29787D238A5FEA`. The effective delay was not instrumented. Civilian immunity was reviewed in the code, outside this training scenario.

### Retraction · validation in Unreal 5.9

Bay, training, Windows x64. In module 8438, solo passed player at 82 cm between axes, hold at 98 cm, 90° rotation, wall and release, besides 163/163 and vests. The seven-contact regression now uses 100 cm between axes to keep the seven contacts on the torso outside the block. At 110 cm two moved to the arms. In the distance trials, the test waits 350 ms after repositioning the target to stabilise the pose. That interval only exists in the test.

Dedicated server and two clients with off-screen rendering passed 66/66 without additional delay (8438) and 66/66 with 50 ms requested (8571). The four new cases confirmed losses of 0, 93, 0 and 31. While blocked, the rotation of the local arms and the tilt of the remote model, the ammunition and the fire rate were measured. No artistic assessment or measurement of the effective delay. The animation session updated the module between series. SHA-256 of 8438 `BC7C5F55DF77F50BD6397A9678DBC19D6A449194F712228953AA5EDD54DD2356` and of 8571 `D847A120375CF921480F3F7E91A056DDA497B4B6CA8F26E1B8A601672BF14723`.
