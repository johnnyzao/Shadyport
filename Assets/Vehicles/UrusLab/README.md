# Urus Lab

Playable study in Development. The process with -UrusLab loads six FVC2 files from Content/Shadyport/Fleet/UrusLab for cars of the Urus type. It keeps the identifier, the behaviour, the interior, the seats, the audio and the articulation points of the Urus. The Urus entry in the K menu uses the experiment only in that window. For comparison, the usual start without the argument still uses the previous Urus. The Apex does not take part in the selection.

## Origin and materials

The file revision.glb comes from the local study of the original generation documented in ../Urus/README.md. There was no new generation. The reduction preserves the UVs per corner and transfers the normals of the dense mesh. The separation combines the cutting of the parts with the colour and the metallic value of the atlas. The paint, the trims, the lights, the mirrors, the grille, the exhausts and the rims have their own materials in /Game/Shadyport/Art/UrusLab. The paint and the trims use uniform colours, without sampling the atlas. The other five use the three 2K maps with their own ranges of metallic and roughness. The green channel of the OpenGL normal map is inverted on import. The eight windows use the transparency and the breakage of the fleet. The tyres, the interior, the linings and the mechanics use solid sections.

## Reproduction from the root

~~~powershell
blender -b --factory-startup --python-exit-code 1 -P Tools/Atelier/UrusLabReduce.py
python -B Tools/Atelier/UrusLab.py
blender -b --factory-startup --python-exit-code 1 -P Tools/Atelier/UrusLabBlend.py
python -B Tests/urus_uv.py --lab --fleet output/urus-lab/Art
Copy-Item output/urus-lab/Art/lab*.fvc Content/Shadyport/Fleet/UrusLab/
./Tools/Build.ps1
python Tools/RunTest.py -n 1 -- Tools/Atelier/RunUrusLabImport.py
python Tools/RunTest.py -n 2 -- Tests/Urus.ps1 -Lab
python Tools/RunTest.py -n 1 -- Tests/Urus.ps1 -Mode Compare
./Tools/Shadyport.ps1 Live -TestZone -UrusLab
~~~

The assembled Blender file and GLB are lab.blend and lab.glb. Regeneration writes the copies in output/urus-lab/Art. Check the files before promoting them. The 16 sets add up to 74 016, 46 677 and 31 787 triangles. The geometric test covers three levels, pivots, eight windows, materials with valid UVs and tyre clearance by sampling at rest. The images from the game are the reference for assessing the finish.

## Validation of 20 December 2026

Unreal Development, output/urus-lab-20261220-104944-063620. The eight modes passed with 55 captures, including panels, tyres, driving, K menu, the Bay and two players with seat change and exit. The reference without the option is in output/urus-unreal-20261220-075019-110911. The comparison in the TestZone shows greater contrast in the door joints, the headlights and the grille. Small creases persist on the flanks. The visual check covers the captured views and does not guarantee the same detail in all light and distance conditions.
