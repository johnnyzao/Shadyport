# Shadyport · Locomotion on foot

Ctrl crouches while it is held. Crouched is the lowest posture. The maximum crouched speed is 300 cm/s and the capsule half-height is 59 cm.

During the sprint, Ctrl also crouches. The key can be changed in Settings → Keys. The [slide was removed](Future/Slide/README.md).

**Pace, 21 December 2026.** Sprint 640 cm/s and normal run 440 cm/s, down from 860 and 560 at the player's request. Aiming stays at 295, slow walk at 175 and crouching at 300. Reloading keeps 70% of the pace, stolen gold blocks the sprint and cocaine adds 15% to it. The values live in `ShadyportFps::Pace`. Movement spread follows the normal run. Wearing an item on the move is cancelled above 445 cm/s.

**Stride cadence, 21 December 2026.** The Run and Sprint cycles of Gesture 11 follow the speed of the capsule between 0.75× and 1.4×. Measured on the study rig, their feet plant at 507 and 593 cm/s. Run plays at 0.87× at 440. Sprint keeps its original cadence at 640, 8% above the plant. The sprint cycle comes in above 560 cm/s. The poses do not change. The walk, side and back cycles keep their fixed cadence.

**Run and sprint, 21 December 2026.** The player chose the Neutral run and sprint of the Game Animation Sample, the same family as the approved GASP jump. They replace the Run and Sprint cycles of Gesture 11 above and leave the walk, side, back and start or stop cycles alone. The clips live in `Content/Shadyport/Motion/RunGASP.bin`. The cadence follows the capsule, about 183 steps a minute at 440 and 244 at 640. The planted foot moves at the speed of the source. In the engine it slips 3.2 cm at most per contact, against 7.9 before, and the hip and ankle stay inside the anatomy table. A sprint takes over from the running landing at phase 0.32 and a run at 0.86, on the same foot. In development, `Shadyport.RunGASP 0` shows the old cycles. Without the file the game uses Gesture 11.

**Shooting while running.** A new fire click with the run key held cancels the sprint and shoots at once, on the ground or halfway through a jump. In the air the momentum is kept. On the ground the speed changes to normal running speed while you shoot. With the key still held, the sprint returns 0.45 s after the last shot. Pressing the run key again while shooting releases the trigger and resumes the sprint.

The trial `Tests/Walkthrough.ps1 -Scenario LocomotionTest -Render -Fps 60 -NoCapture` checks the change from sprint to crouch, crouched movement and the running jump. For the network, add `-Pair -LagMs 50` and repeat with `-ClientLocomotion`.

## Change of direction and shoulders with a weapon · 16 December 2026

Outside aiming the body turns towards the path. The visible rotation accelerates and brakes continuously, without changing the speed or the collision. While the body rotates, the legs use the forward stride. A new stride only comes in when the direction holds for 0.1 s and it continues in the same phase of the cycle. When aiming, the side steps and the backward step stay, swapped when the weapon is on the left shoulder.

With the weapon down, the torso, the neck and the arms follow Gesture 11. When aiming, the chest opens towards the target and sits at 30° on the MK4-A and 12° on the PX9-S, without moving the hands or the weapon. These angles were studied in Clay Graph with the Thief skeleton and are in `AimChest`. The clavicles have a soft limit.

In the Bay, `-game -ShadyportPoseMotionTest` goes through the poses on both shoulders, the reload and six quick key changes. Add `-PoseShots=<pasta>` to save images and look for `SHADYPORT_TEST` in the log.

## Approved reference and motion capture · 13 December 2026

The character uses motion capture from the [CMU Graphics Lab](https://mocap.cs.cmu.edu/), with funding from NSF EIA-0196217. BVH conversion by Bruce Hahne, distributed in the [CMU archive](https://github.com/una-dinosauria/cmu-mocap/tree/09a07f54f3bbb58797325f009282d0b2048a2871). The [usage note](https://github.com/una-dinosauria/cmu-mocap/blob/09a07f54f3bbb58797325f009282d0b2048a2871/READMEFIRST.txt#L156-L162) allows commercial projects. Keep these credits in the distribution.

| Recording | Original frames at 120 Hz | Application |
| --- | --- | --- |
| 09_01 | 8–96 | Forward running cycle, pelvis, torso, knees, ankles and foot orientation |

To regenerate the data, run `python -B Tools/BakeLocomotion.py` with NumPy and SciPy. The converter checks the SHA-256 signatures, resolves the BVH hierarchy, adapts the measurements to the skeleton and writes [the tracks at 60 Hz](../Source/Shadyport/Visuals/Characters/ShadyportMotionData.inl). The [character component](../Source/Shadyport/Visuals/Characters/ShadyportBodyMesh.cpp) interpolates this data directly in Unreal and adjusts the joints to the ground. Movement stays under the control of the simulation. There are no BVH files to load in the game and no new UAnimSequence sequences in the editor.
