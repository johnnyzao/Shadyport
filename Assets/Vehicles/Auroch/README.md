# Urus · pilot SUV · Auroch Koloss

Approved concept in [Concept/Urus.png](Concept/Urus.png). [Real dimensions](Measurements.md).

[Tripo Studio · single generation](https://studio.tripo3d.ai/pt/workspace/generate/95f214ef-0f1f-4e6c-8886-1cb32243efaf). Studio assigned the identifier 95f214ef-0f1f-4e6c-8886-1cb32243efaf. No visible idempotency key. Recover it through the address above, without generating again.

Multiview input with no additional text prompt. Front, left, right and back correspond to front.png, left.png, right.png and back.png in Conceito. [2D prompts](Concept/Prompts.md).

HD model H3.1 Precise, Ultra mesh, limit of 2 million triangles, 2K texture, lighting removal and PBR. No generation in parts, Smart Mesh or retopology. Price shown and charged of 45 credits out of 100. Specific licence to be confirmed.

## SHA-256 of the inputs
- back.png  C71E00DE9B8217FAA2B153727DB66E8697186D166048744024955D3CC6C7FF91
- front.png  BCDF8E1FA01E37082E6809BBB5B97B96FB078C29BD488C1F40F4630E971C88C7
- left.png  6256EFA99997D329311316191762779479B7BFFBC2573404CE64E12569FF8F72
- right.png  21E3C53E832A6E577A360FC5B603F6546F96A2D8A4193843A76F2DC50F6ECBF8
- Urus.png  8CCC2445DCEA98B2E3D6B5815124542F6977FC839E7357AC5D35CA80098629C5

## Original

Auroch-original.glb · 74 947 452 bytes · SHA-256 64E432590B5D4F76C496F86E16245A51B8D0A06A8A7688D6D5AAB61D5CB20B45

2K GLB export at source scale, without reduction. Studio states 1 954 834 faces and 1 043 010 vertices.

## Inspection of the received mesh

GLB 2.0 with one mesh and one material. 1 954 834 triangles, 1 043 003 vertices in the POSITION attribute, 7 fewer than the Studio counter. Colour, normal and metallic/roughness maps of 2048 × 2048 each. Blender with the front at -Y and vertical +Z.

When the length is virtually normalised to 5112 mm, the box measures 2170 mm including the mirrors and 1627 mm high. To estimate the axles, separate the sides and the longitudinal halves and calculate the midpoint of the longitudinal ends of the tyres below 35, 55, 80, 110 and 140 mm from the ground. In the ten measurements, wheelbase from 3002 to 3005 mm, target 3003 mm. The width of the bodywork without mirrors requires a measurement of its own.

The inspection views in output/urus-fase2 use Blender Workbench in grey and with the colour texture. The validation section documents the later trial in Unreal.

## Parts and movements

The measurements in the file AurochConfig.py are in centimetres above the ground, with +X forward and −Y towards the driver. The columns state the checks to be run. The state of the trials is recorded separately.

| Part | Parent and movement | Pivot in cm | Material | Check |
|---|---|---|---|---|
| Bodywork | chassis, fixed | 0,0,0 | plain paint | grazing light, joints and collision |
| Bonnet | bodywork, tilt +48° | 110,0,112 | sheet metal and lining | windscreen and ends of the struts |
| Boot | bodywork, tilt −55° | −155,0,152 | sheet metal, glass and lining | rim, luggage space, lights and spoiler |
| Front left door | bodywork, side rotation +60° | 88,−90,84 | sheet metal, glass, lining | A pillar and driver |
| Front right door | bodywork, side rotation −60° | 88,90,84 | sheet metal, glass, lining | A pillar and passenger |
| Rear left door | bodywork, side rotation +60° | −23,−93,86 | sheet metal, glass, lining | B pillar and wheel arch |
| Rear right door | bodywork, side rotation −60° | −23,93,86 | sheet metal, glass, lining | B pillar and passenger |
| Front wheels | hubs, drive and steering | 146.1 / ±84.75 / 40 | rubber and rim | both ends of the steering and rotation |
| Rear wheels | hubs, drive | −154.2 / ±85.5 / 40 | rubber and rim | rotation and braking |
| Wheel arches | bodywork, fixed | chassis | dark lining | back side with the steering turned |
| Windscreen and fixed side windows | bodywork | chassis | glass | individual breakage and transparency |
| Mirrors | front doors | front hinges | housing and mirror | opening and clearance from the pillars |
| Grilles and lights | corresponding panel | place on the panel | grille, lenses and metal | boundaries and orientation |
| Steering wheel | column, rotation ±42° | 29,−37,106 | dark rim | hands, axis and clearance from the dashboard |
| Front seats | floor | seat at 45.4 | upholstery | contact of the pelvis and legs |
| Rear seat | floor | seat at 46.4 | upholstery | clearance from the front backrests |
| Dashboard and console | bodywork | chassis | plastic and metal | supports, feet and knees |
| Compartments | bodywork | chassis | lining and metal | open lid, back side and bottom |
| Struts | base in the engine bay, tip on the bonnet | 140 / ±45 / 78 and 116.5 | metal | extension on opening |

## Integration

Index 8 adds the Urus to the garage and to the dynamic K catalogue. The SportSUV curve matches that of the Apex. It keeps the three seats of the class. The rear passenger can enter from the side they approach. The bodywork, four wheels, bonnet, four doors and boot take up eleven damage indices. The Urus uses four bits for the part and fifteen for the impact sequence. The other cars keep the original three and sixteen bits. The boot lid is in the main set so that the rear window receives impacts.

The loader matches the LOD1 and LOD2 levels to the intact parts by name and pivot. The damage uses its own meshes per vehicle. The UV sentinel is (-1,-1) in every corner of the solid sections. The RecessApexDeck and FitApexCabin adjustments remain exclusive to the Apex.

## Modelled body, 21 December 2026

The user approved replacing the reduced scan with a body modelled from drawn lines. The scan is only a ruler. Cabin, wheels, suspension, pivots and damage indices are unchanged. The method is in [shadyport-vehicles](../../../.agents/skills/shadyport-vehicles/SKILL.md) and its measurements page.

~~~powershell
python -B Tools/Atelier/CarBody/build.py auroch --install
blender -b --factory-startup -P Tools/Atelier/AurochBlend.py
~~~

The first command works in output/auroch-body, runs Tests/auroch_uv.py, keeps the undressed files in Plain and dresses the ones in Content/Shadyport/Fleet. It takes a little over a minute. The second refreshes Auroch.blend and Auroch.glb.

| Level in the game | Previous body | Modelled body |
| --- | ---: | ---: |
| LOD0 | 65 286 | 61 181 |
| LOD1 | 41 763 | 39 775 |
| LOD2 | 27 756 | 25 551 |

Material sections: 99 in LOD0 and 98 in LOD1 and LOD2, previously 101. The previous files remain in Git history. The sections below describe the previous body.

Doors, bonnet and boot pick their level of detail on their own, so the shut lines keep the same points in every level. A painted jamb closes the gap from behind and a dark collar joins each arch lip to its wheel well.

The Bay mode of Tests/Auroch.ps1 cannot pass: its C++ only accepts the Bay map, deleted on 20 December 2026.

Known small faults: a slit at the left corner of the open boot and a small paint step behind the rear wheel.

## Shared surfaces, 22 December 2026

The car wears the [shared finishes](../Surface/README.md). `Plain/` holds the eight undressed files, identical to the accepted car in Git, and is the source for the car's test, `fit.py` and `AurochBlend.py`. `dress.py` writes the game files. The geometry did not change.

~~~powershell
python -B Assets/Vehicles/Surface/dress.py auroch
python -B Tests/auroch_uv.py
~~~

| Finish | Where |
| --- | --- |
| paint | body paint, the only part that takes the coat |
| plastic | sills, arches, window frames, bumpers and grilles |
| metal | rims, wheel centre, brake disc, exhausts, rails and door releases |
| rubber | tyres (with tread), panel edges, handle recesses, mats, screens, boot floor |
| gloss | lamps, tail lamps and instrument lights |
| carpet | wheel wells |
| leather | linings, dashboard, seat sides, steering wheel, red accents |
| suede | seat and door centres |

The `places` block of the same finish file gives the engine and the wheels their own finish for a shared colour, without touching the geometry: the bay lining (`Bay242932`), the engine covers (`Bay252D38`) and the vents (`Bay414D59`) are plastic, the red cap gloss, the struts and the inner barrel of the rims metal. Seen in Blender only, not yet in the game. The boot lid keeps the leather of the cabin lining.

Checked without the game: `dress.py auroch --check` (135 425 dressed triangles in 8 files) and `Tests/auroch_uv.py` pass. In LOD0 the body file goes from 85 sections to 24 surfaces and the bay file from 14 to 5, glass panes apart. That is a count in the files, not draw calls: the undressed car already merged its flat colours in the game. `look_for_holes.py auroch` reports 18 holes and 6 specks, before and after dressing, with the same places and sizes. They belong to the accepted body and were not touched. Blender pictures of the five colours, with flat materials, show the coat on the body panels, mirrors, door handles and antenna, and on nothing else.

**Not seen or measured in the game.** The player asked for no game launches, so the queued tests were withdrawn before they started. Still to run:

~~~powershell
python Tools/RunTest.py -n 1 -- Tests/CarSurface.ps1 -Car auroch -Coat 0
python Tools/RunTest.py -n 1 -- Tests/CarSurface.ps1 -Car auroch -Coat 4 -Worn
python Tools/RunTest.py -n 1 -- Tests/Auroch.ps1 -Mode Panels
python Tools/RunTest.py -n 1 -- Tests/Auroch.ps1 -Mode Drive
python Tools/RunTest.py -n 2 -- Tests/Auroch.ps1 -Mode Sides
python Tools/RunTest.py -n 1 -- Tests/Auroch.ps1 -Mode Far
python Tools/RunTest.py -n 4 -- Tests/CarSurface.ps1 -Car auroch -Compare
~~~

Repeat the first line with `-Coat 1` to `4`. The last one gives the draw calls and GPU time before and after.

## Reproduction at the Shadyport root

Use Blender in the PATH and Python with NumPy, trimesh, SciPy and Pillow. Save the existing FVC files before regenerating. The first step welds the mesh and reduces it in stages. The second transfers the normals from the original and assembles each level. The third reads the game data and exports the editable file and the GLB.

~~~powershell
blender -b --factory-startup -P Tools/Atelier/AurochReduce.py
python -B Tools/Atelier/Auroch.py
blender -b --factory-startup -P Tools/Atelier/AurochBlend.py
python -B Tests/auroch_uv.py
python -B Tests/lambo_uv.py
python Tests/languages.py
./Tools/Build.ps1
python Tools/RunTest.py -n 2 -- Tests/Auroch.ps1
python Tools/RunTest.py -n 1 -- Tests/Lambo.ps1
./Tools/Shadyport.ps1 Live -TestZone -Urus
~~~

Repeat the Lambo test with each option separately, -CloseUp, -Tyres, -Panels, -Cabin, -Inspect and -Reference. The pilot captures are in output/urus-unreal-*. The intermediates of the reduction are in output/urus-fase2.

| Level in the game | Assembled triangles |
| --- | ---: |
| LOD0 | 65 286 |
| LOD1 | 41 763 |
| LOD2 | 27 756 |

The final GLB has 63 676 triangles. The export omits 1 610 coincident faces on the back side of the wheel arches and walls. To measure the budget in the engine, the two FVC files of each level count. The reduced levels are for intact parts. The geometric checker samples the tyre clearance with the suspension at rest. It does not measure the contact of the occupants during movement.

## Next vehicle

Reuse the cuts, the transfer of normals and the FVC2 writer of FleetPanels.py. Create a configuration equivalent to AurochConfig.py with its own measurements, axles and hinges. Redraw the material boundaries and the cabin sections over the new mesh. Repeat the inspection of both sides before accepting the cuts. The Lambo scripts remain independent. Estimate 45 credits for a generation with these options if the price holds. Confirm in Studio before spending. The reduction and the local corrections do not use credits.

## Validation in Unreal 5.9 Development

The run output/urus-unreal-20261220-011837-658579 passed in the eight modes. The 55 captures were reviewed, including the 16 comparisons with shared camera and light in the TestZone. The archive output/urus-integracao/Comparativo-TestZone.zip contains those 16 images. Logs in output/urus-integracao/revision.log.

- Compare and Details cover front, side, three quarters, lights, joints, windows and wheel arches. After the first pass the grille, the LEDs, the centre pillar, the bonnet joints and the cutout of the tail lights were revised.
- Panels and Tyres show the four side panels, the boot, the bonnet, the cabin and the wheels at both ends of the steering. The inspection views impose the angles. The Drive trial separately tests the driver's door, bonnet and boot in motion, rotation of the four wheels, steering, displacement, entry, seat change, exit, deformation and eight independent windows.
- Admin opened K at the base, searched for Urus and spawned the vehicle. The menu shows the generic vehicle symbol. Bay recorded four views in the Bay.
- Network confirmed in the TestZone the entry of two players, the passenger's move to the back and the exit of both with a playable host and a remote client on the same machine.
- The test processes use NoSound. The code selects the Apex engine profile. The captures allow the posture to be reviewed, but do not quantify the contact of each finger or the distance from the skin in every frame. The shine in each weather condition and the absolute absence of intersections were not certified.
- The SHA-256 of vertice, apexBay, lambo and lamboBay matched the values from before the pilot. The tests auroch_uv and lambo_uv passed. The generation of the Urus reproduced the six FVC2 files byte for byte.
- Index 8 applies to the tested root. In the future integration with motorbikes 8 and 9, keep the Urus at the end of the table, update LastGarageCar and repeat the validation before publishing.
- Lambo passed in the seven requested modes, including Panels and Normal after repetition. In the first attempts at those two modes the game module was missing during the shared build. The success logs are lambo-RetryPanels.log and lambo-RetryNormal.log in output/urus-integracao. LAMBO_CHECK PASS with 295.9 cm, four wheels, steering, door, bonnet and boot. The language test of the delivery checked 1 364 texts with no errors.
