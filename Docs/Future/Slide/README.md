# Future · Character slide

Removed from the game on 21 December 2026 by decision of the player. Ctrl crouches even when running. The vehicle drift is independent. The instructions below describe the old version.

## Recovering the implementation

Commit `f25ed264` contains the implementation from before the removal, with some names that predate the translation of the folders. Consult the history by component and adapt only the passages needed. The old bank may appear as `Gesto11.bin`. The local root also had changes still to be integrated, including a second bank for Raven.

1. In ShadyportKeys and ShadyportCharacter, recover the action with two bindings, the sharing of Ctrl and the reading of profiles. In ShadyportLocomotion and ShadyportGlideMotion, recover the impulse, the prediction, the numbered request to the server and the state replication. The impulse braked after 70 ms, exited at 175 cm/s and had a 240 ms wait.
2. In ShadyportMotionPlayer, recover IDs 11, 12 and 13 and regenerate the two Gesture11 banks with the same tracks. Keep ID 23 retired. In ShadyportBodyMesh and ShadyportRig, review the foot phase, the pelvis, the knees, the weapon and the camera. The side tracks Cut and Lower came from the CMU takes 127_13 and 133_01 in Tools/BakeLocomotion.py.
3. Review the firing height in ShadyportShot and the spread in ShadyportFpsRules. In ShadyportFootAudio recover the eight Movement12 variants (two floors, four takes) with a gain of 0.57. Review importers, inventory, diagnostics and localisation.
4. Recover the old scenarios of ShadyportLocomotionTest, ShadyportPoseMotionTest and field_inventory.py. Compare the [front reference](../../Identity/FrontSlide/README.md), the side entries, both shoulders, the low ceiling and the use of plates. Test in Development at 60 Hz, solo and networked with 50 ms of latency, alternating who controls the character.

## Previous controls

To slide, press Ctrl during a sprint on the ground, already at 640 cm/s or more. The trajectory determines whether the slide is frontal or lateral. It lasts up to 0.54 s. Hold Ctrl to finish crouched or release it to stand up if there is room.

**Crouch** and **Slide** are separate actions in **Settings → Keys**. They share Ctrl by default and can have the same key. With different keys, the crouch one never slides, even when running, and the slide one only acts during a sprint and finishes standing, unless the crouch key is pressed or there is no room. To join them again, assign the same key to both. Old profiles keep the key they had in both actions.

## Slide study · 18 December 2026

State at the date of the study, under review. Gesture 11 was the default. The alternative blends the pelvis orientation with the pose, preserves the stride on entry and follows the chest when turning with a weapon. The entries last 180 ms from the front and 205 ms from the side, with 235 ms on the return to locomotion. The capsule impulse keeps its 540 ms.

The free-hands frontal slide uses M_Relaxed_Slide_FootOut_Into_Lfoot, M_Relaxed_Slide_FootOut_Loop and M_Relaxed_Slide_FootOut_Out_Moving_Run from Epic's Game Animation Sample (Fab, Fab content licence). Tools/Atelier/SlideGASPExport.py and BakeSlideGASP.py produce Content/Shadyport/Motion/SlideGASP.bin for the study rig (the retired SK_Thief), 91 samples at 60 Hz. The classification of the diagonals still follows the game impulse.

For QA in Development, Tools/Atelier/Slide.ps1 GASP and Tools/Atelier/Slide.ps1 Gesture11 select the study and the reference. In the TestZone, use -ShadyportPoseMotionTest -PoseSlides -PoseSkin=<folder> at 60 Hz with Shadyport.SlideGASP at 0 and 1 in separate runs. Check with Tests/amplitudes.py and Tests/skin.py. Completion of the 15 gestures only confirms that the impulses started.

The comparison on DLL 7523 measured 173.8° of maximum spine rotation in the reference and 38.5° in the study. The mesh still fails the 1.2 cm tolerance, above all between the shin and the opposite thigh in the lateral slides and between the forearm and the thigh in the frontal slide without a weapon. Review the hip on recovery and the support wrist too. Full validation against held objects is pending. Do not promote this version.
