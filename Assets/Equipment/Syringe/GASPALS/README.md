# Syringe GASPALS · v6

Approved version B of the syringe study. Reference A stays in `Assets/Characters/Motion/Downed/syringe.bin`. The export does not change the reference, the fall or the rest pose.

## Reproduce

In the Shadyport root, with Node.js, Playwright, Chrome installed and Python with NumPy, run the following commands. The first writes the two binaries. The second repeats the calculation in Chrome and compares every byte without writing. The third checks both wrists on the study skeleton. For the game, then run the converter described in [Motion](../../../Characters/Motion/README.md).

```powershell
node Tools/Atelier/BakeSyringeGASPALS.cjs
node Tools/Atelier/BakeSyringeGASPALS.cjs --check
python Tests/syringe.py
```

The exporter serves the versioned files to Chrome in memory. It reuses Three.js, the loader and `Ladrao.glb` from `.runtime/previews/gesto-11/`. It does not require the outputs folder, Unreal or an external server.

## Sources and layers

- `base.bin` is the GASP body layer at 60 Hz. The gesture uses the first 0.30 s of `M_ragdoll_getup_crouch_L` from the Game Animation Sample, over the original action. To redo only that layer from the Epic project, use `Tools/Atelier/SyringeGASPExport.py` in GASP and `python Tools/Atelier/BakeSyringeGASP.py --gasp <json-exportado> --ladrao Tools/Atelier/StudyRig.json`. The finished layer is versioned.
- `Tools/Atelier/StudyRig.json` stores the reference of the study skeleton. `Street_M.glb` is the study mesh used to correct the support on the ground, the position of the fingers and the contact of the tip on the thigh.
- `hinge.json` contains the 241 keys of the approved v6. They are world rotation deltas XYZW in Three.js of the right clavicle, upper arm, forearm, hand and four twist bones. The hinge is shared by the arm and the forearm. The pronation is distributed over the twist bones without changing the elbow axis.
- `pose.js` is the v6 evaluator, without the viewer. Over the base, it applies the left support of A, the right-arm layer and the fingers relative to the hand. It solves the opposition of the thumb with 1.1 cm of travel and the depth of the syringe on the surface of the thigh. The lift of the body by ground contact comes in and goes out over six frames to connect to `downed.bin`. At both ends it uses the rest values of the game.

## Output and validation

`syringe_gasp.bin` uses ERGB v2, 88 local bones, 241 poses from 0 to 4 s and six contact heights in cm, in the order of `BakeDowned.cjs`. `syringe_gasp_grip.bin` is a sequence of 241 transforms relative to the driver's `hand_r`. Each one has seven little-endian float32, position XYZ in cm and rotation XYZW. The needle points at +X. The model appears between frames 45 and 194. The pressing runs from 112 to 139 with smoothstep interpolation.

The exporter measures the elbow flexion, the deviation between the two hinge axes and the rotation of the forearm between poses. In v6, the maximums on the street mesh were 125.38°, 0.0012° and 11.19° per frame. On the driver's wrists, `Tests/syringe.py` passed on both sides. The preview checker flagged an arm–torso approach above the tolerance in 59 poses, up to 1.67 cm, with the torso estimated by elliptical sections. This study measurement does not replace the assessment of the final mesh in the game.

## Playback in Unreal

v6 is the default. With a Live session open, use `Tools/Atelier/Syringe.ps1 Original` for A and `Tools/Atelier/Syringe.ps1 GASPALS` for B. The local variable `Shadyport.Syringe` accepts 0 and 1. To compare on the network, both clients must use the same variant. If the clip or the grip track is missing, the game uses A.

The assembled model stays available for A. In B, `SM_SyringeBarrel` and `SM_SyringePlunger` share the origin of the FBX and the original materials. The scale of 13/13.56 reproduces the length of the preview. The rod advances 11 mm along the needle axis. To regenerate the pieces use `SyringePartes.py` in Blender and `SyringePartesImport.py` in Unreal through the project queue.

In the TestZone, `-ShadyportDownPoseTest -DownSyringeOnly -UseFixedTimeStep -FPS=60 -PoseDrawn -DownExit` accepts `-DownShots=<pasta>` and `-DownSkin=<pasta>`. Use a new folder per body and per variant. To measure timings, replace the fixed step, capture and skin arguments with `-DownPerf`. The network trial uses `-ShadyportGestureNet -DownSyringeNet` with GestureA and GestureB. The rules test `-ShadyportDownTest` starts without the initial kit.

The Development sample of 20 December included 240 rendered poses per run, with 150 poses with the syringe visible on male Slim and Lean. The hand kept contact with both pieces. The skin checker flagged approaches above 1.2 cm between head and torso (up to 4.8 cm), between the hands on the way back (3.1 cm), between arm and torso on Lean (2.3 cm), between pelvis and arm on Lean (1.4 cm) and between pelvis and backpack on Slim (3.7 cm). The matrices of the visible mesh also gave maximums of 104.1° in the pronation-supination near rest and 21.4° in the lateral tilt of the right ankle. The global anatomical validation is still pending.
