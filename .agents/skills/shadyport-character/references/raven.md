# From Fit 12 to the game

## Where quality was lost

- Compare front, profiles, three quarters, top and nape. Keep distance, lens, pose and exposure comparable. Use the additional views to look for faults even when there is no matching reference. Confirm the silhouette before the detail.
- On Raven, the interpolated layer fills the parting and the crown. Preserve the main strands, the volume and the continuous surface behind. Avoid cutting a hole around the ear. A few thin locks cross the upper part and let the outline show. Inspect against light and dark backgrounds, with the hair of the lower layer visible and hidden.
- Compare the curves in Blender and the Groom Alembic in Unreal. Measure counts, radius, units in centimetres, root UVs, orientation and pivot on the head bone. Raven had 52 971 strands and 480 guides. Recalculate for each hairstyle. The simulation pulled the fringe and the nape. The approved result uses Groom_Raven_Wolfcut attached to the head. Only test physics again if requested, on a copy, comparing rest, rotation and stop.
- Before new textures consult the material library and Content. Identify maps by the node connections. Check colour in sRGB, normal and ORM as data, channels and orientation. Compare skin under neutral light and in the game, adjusting roughness, normal and scattering. Preserve Raven's distinct irises, veiled eye, scar, heart and dark lips. Avoid baking lighting shadows into the colour. Wait for the shaders to compile.

## Fixed body export

Use only with a compatible Humanoit Blender copy in the reference pose at frame 1. Confirm Skeleton, Fitted body, Right eye, Left eye, Individual brow hairs, Articulated lashes and Teeth. Check the pose before the conversion. Do not use this export to preserve editable morphs or facial animation. The body is evaluated and the facial parts become rigid on the head. The hair, the textures and the clothing go separately.

~~~powershell
blender -b "$copiaBlend" --python-exit-code 1 -P "$tools/export_body.py" -- output/male-01
~~~

The script reads SK_Street_M, retired on 24 December 2026, so point it at the body in use first. It transfers weights to the compatible ancestor, normalises up to eight influences and refuses body vertices without a match. It generates an FBX and a JSON report next to the record. Check six materials, scale, pivots, UVs and weights after reimporting. Raven's proof, made on the old female rig that has since been deleted, gave 168 949 vertices, 88 bones and zero without weights. These numbers are not limits for other characters.

## Unreal proof

Consult ShadyportStreet.cpp, ShadyportStreetRunner.cpp, ShadyportFitting.cpp and ShadyportWearPack.cpp in Source/Shadyport. Keep SK_Model_F, which is Raven herself, as the invisible leader of the poses and impacts. Use the existing following. Raven is a normal asset in /Game/Shadyport/People/Street and also works in the packaged game. Hush is a normal asset too. Also test the absence of the files of each one. Do not copy the female selection as the identifier of a new character.

The strap of Raven is its own piece, /Game/Shadyport/Equipment/Duffel/SK_Raven_Strap. Inferring the base from the _F suffix selected the male strap and caused 4.6 cm of penetration. Use the identity of the mesh. Measure shoulders, back and contact with the arm. Review Tests/duffel.py check, joint ranges and skin independently. Compare with the base before attributing regressions. Never run a generator that writes to Assets without checking the destination.

For Unreal use Development, the queue and Tools/RunTest.py as described in Development.md. Use -RenderOffscreen, -unattended, -NoSaveConfig, -NoSteam, -NoShadyportBooking and distinct -UserDir and -abslog directories in output per run. Do not use the real profile.

1. In /Game/Shadyport/Maps/Menu use -ShadyportWardrobe -RavenShots=<pasta-absoluta> for the Raven regression. Confirm the nine steps and the test Street.ini. For another identity adapt the proof to the real selection. The Raven test alone does not prove a new character.
2. Copy only the test Street.ini to Saved/Street.ini of the new UserDir. In /Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit use -ShadyportPoseMotionTest -PoseWeapon=0 -PosePack=5 -PoseShots=<pasta-absoluta> -UseFixedTimeStep -FPS=30. Review the poses frame by frame and identify the local player. If performance is requested, measure in a separate run without a fixed step, with equal camera and resolution, after warm-up.
3. Pass the fresh logs to the checker. Replace the markers with those of the appearance and equipment actually expected. Confirm that they belong to the local player, since the logs can include bots. The checker looks for textual signals and does not associate actors.

~~~powershell
python "$tools/character.py" logs $wardLog $matchLog --identity 'RAVEN body=SK_Model_F hair=SM_Groom_Raven_Wolfcut match=1' --equipment 'RAVEN pack strap=SK_Raven_Strap'
~~~
