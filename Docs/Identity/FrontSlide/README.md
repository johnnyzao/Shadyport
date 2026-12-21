# Front slide · FUGA movement reference

Approved by the player on 13 December 2026. The reference is the way the character goes from running to both knees, keeps the momentum and plants the feet again. Historical reference of the [removed slide](../../Future/Slide/README.md).

| Entry | Descent |
| --- | --- |
| ![Entry](Locomotion-10-Entry.png) | ![Descent](Locomotion-03-Front.png) |
| **Support seen in profile** | **Exit** |
| ![Support](Locomotion-07-Knees.png) | ![Exit](Locomotion-11-Exit.png) |

## What to preserve

- From the front, the torso stays upright and the feet trail behind. Both knees take the weight. The sideways hip belongs to the other slide.
- The action lasts 0.54 s. The weight of the pose grows with a smooth curve up to 0.15 s and starts to ease at 0.34 s. The entry filter uses a rate of 21 per second and the exit uses 14.
- In the full pose, the pelvis targets (0, −16, 48) cm in mesh space. The ankles are 15 cm to each side and set back 48 and 58 cm. The support corrects the height from the sole. The torso has a tilt of −5°.
- Keep the entry speed for 0.07 s and decelerate to 175 cm/s. With an entry of 860 cm/s, the rehearsed path measured 229.50 cm at 0.30 s and 305.18 cm at 0.55 s.
- The preceding run can receive motion capture. The contribution of the run ends within 75 ms of the entry. The front curve and the support targets keep the original FUGA authorship.

## How to compare a revision

Run `Tests\Walkthrough.ps1 -Scenario LocomotionTest -Render -Fps 60` in the project root. Compare the captures listed and the `FUGA_LOCOMOTION frontal=` lines with [Trajectory.csv](Trajectory.csv). The coordinates are in centimetres, relative to the centre of the character on flat ground. X points forward, Y to the right and Z up. E and D identify left and right.

This visual reference was re-recorded in Unreal 5.9 with the new run, from the approved front curve. There is no recording of the player's original session. The 36 samples include the exit and the deceleration after releasing the controls. Compare in motion as well, because the skeleton reading can vary by one frame in the transition.
