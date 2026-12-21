# Street · modular clothing fit

The fit stage runs on the local male Humanoit body. It uses the same SK_Mannequin skeleton as the Street body. The female body of the original trial was deleted on 2026-12-21, when Raven became the only woman. The originals are in `Assets/Characters/Models/Street/fbx/Clothing/`, outside Git and the distribution. Do not publish the FBX files, the Blender files, the pose data or the copies of the meshes. The normal import of the bodies still goes through the parent folder only.

## Run

With Python 3.13 and the dependencies in `requirements.txt`, from the project root, run `python Tools/Street/Clothing/fit_stage.py`. The option `--check-only` validates the integrity of the local files without starting the engine. The full run uses the test queue and creates a new folder in `output/rua-fit-*` with the captures, the transforms, the range report and `fit.csv`. Unreal 5.9 Development imports in memory. It does not save the temporary clip or replace the bodies of the game.

On the work machine, the program detects the local environment in `Intermediate/StreetFit`. To rebuild it, run `python -m venv --system-site-packages Intermediate/StreetFit` and `Intermediate/StreetFit/Scripts/python.exe -m pip install -r Tools/Street/Clothing/requirements.txt`. The option `--verify-run output/rua-axila22b` measures the reference run again without opening another instance.

The local reference passed in the 158 poses of the two original bodies. When aiming, the 28 frames had no arm–torso intersections and no measured penetration of the jacket. The largest deviation of the hands and fingers was 0.54 mm and 0.135°. The largest penetration in the other poses was 7.224 mm. The FBX importer rebuilt the bind pose. The checks were run with test materials and without a physical weapon.

## Pieces and corrections

- The file Jacket_M.blend contains the editable mesh with UVs, weights and 28 corrective shapes. The FBX files SK_Jacket and SK_Mask are the test pieces. The controllers Fdriver and Mdriver contain examples of ten bones in component space, in centimetres. Fdriver now drives only Raven's private jacket.
- The rifle aim rotates the right elbow 24° around the shoulder–wrist line and compensates the rotation of the hand. The correction is calculated at each sample. The twist and finger tracks are preserved. Do not apply the angle indiscriminately to other weapons or poses.
- In the armpits, the long edges were split on both sides with interpolated UVs. The weights were smoothed between arm and torso with up to eight influences. The corrections minimise penetration and stretching. The controller combines the three closest examples. The FBX on its own does not activate these per-pose weights.
- Each NPZ contains a reference mesh for the skin calculations. When changing an FBX, regenerate the mesh reading, the corrections, the references and the manifest in the same batch. The validation checks the integrity of the files. Never update only the hashes to pass the test.

## Criteria and scope

There are 79 poses, including 14 consecutive aiming frames at 30 Hz. Also test rest, run, armed run, crouch, sprint and head rotation. The last three are samples of a temporary clip. The test measures the penetration of the jacket at vertices, triangle centres and edge midpoints, with a limit of 12 mm. The mask is checked against the jacket and the skin by triangle intersection. The validation uses linear deformation on the re-read FBX files with the poses recorded in the engine. It does not measure the GPU vertices directly.

As protection against regressions in this set, reject edges initially above 2.5 mm that exceed twice the original length. When aiming, reject contacts of the arms with the torso, range failures and deviations of the hands or fingers greater than 1 mm or 1° relative to the reference clip. The stretch and grip conservation limits are specific to this trial.

## Wardrobe

After validating the base, `python Tools/Street/Clothing/wardrobe.py` transfers the body and face variations in Blender, prepares two derived FBX files in output and imports the two local meshes into /Game/Shadyport/People/Street/Clothing. The command replaces only these pieces. Use the Bulk barrier before saving the content. The approved FBX files and the references of the previous test stay intact.

The Wardrobe uses Leader Pose, the variations of the character and the Fit_ corrections on the jacket. Open with `Tools/Shadyport.ps1 Live -Wardrobe`. In Clothing, click Jacket and Mask to turn each piece on or off. The side arrows go through the four combinations. Saving the look keeps the local choice in Street.ini. The choice does not enter the network data and does not equip items in a match.

To repeat the integration test, run `python Tools/RunTest.py -n 1 -- Tests/StreetWardrobe.ps1`. The test keeps captures in output without saving the profile. The geometric trial of 158 poses refers to the bases. Inspecting the remaining bodies in the Wardrobe does not replace contact measurements of all the combinations.

For use in a match, what is missing is the budget and the LODs of the complete set, the final materials and the validation in the TestZone with physical weapons, transitions, equipment and applicable shoulders.
The importer prepares M_StreetFit for skeletal meshes with morph targets. Keep the residuals Mheavy and Mbulky and the table Mvariants next to the FBX files. The Wardrobe fit trial covered 38 samples per body on the ten bodies, with a maximum of 7.685 mm.
