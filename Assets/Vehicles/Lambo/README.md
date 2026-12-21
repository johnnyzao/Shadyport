# Lambo · driving test

The file supplied by the player, "white sports car 3d model.glb", was exported by Tripo. The local original has SHA-256 1DC4D2F74CF81A4B76C5061D81EA1009588A830322B73AFC67A5035D997F9056. The licence for external distribution remains to be confirmed.

Variant 7 uses two seats, 4.70 m of length and the supercar profile of the Tidal GT. The front wheels steer. Each wheel has its own pivot and its own rubber area. The doors go up when the occupancy changes. The boot follows the usual command and the bonnet opens with O next to the front, in local play.

## Rebuilding from the root

1. `blender -b -P Tools/Atelier/LamboReduce.py` merges the coincident vertices before reducing the single mesh of 4 983 414 triangles to 63 398 (target of 63 400). Blender keeps the UVs per corner and the textures in the intermediate GLB.
2. Run `python -B Tools/Atelier/Lambo.py --geometry-only` with NumPy, SciPy and Pillow to rebuild the parts using the existing maps. To restore the maps from the intermediate GLB, omit `--geometry-only` and also install OpenCV. The exporter uses the original to transfer the normals and LOD0 to define the mesh. The two FVC files go to `Content/Shadyport/Fleet/`.
3. The Unreal Python command for `Tools/Atelier/LamboMaterial.py` is only needed when importing the rim maps. The material is in `/Game/Shadyport/Art/Lambo/Bodywork/QuarterGlass`. The exterior paint, the windows, the tyres and the finishes use solid colour sections without sampling the atlas.
4. Run `blender -b -P Tools/Atelier/LamboBlend.py` to update the editable file and the GLB. The game reads the FVC files directly.

## Parts and materials

The Blender file and the GLB organise the car into 77 objects, with 14 roots corresponding to the FVC sets. Unreal groups the finishes by material and by the movement of the main part. The editing parts are not all actors or independent articulations in the game.

- The bodywork has objects for bumpers, roof, rear pillars, wing mirrors, windscreen, rear window, trims, lights, air intakes and linings of the four wheel arches. The driver and passenger sides use the suffixes `.L` and `.R`.
- The tyres are attached to the wheels. The linings and the side windows follow the doors. The front tinted triangles and the mirrors stay fixed. The spoiler and the engine cover follow the boot.
- `LamboTopology.py` splits the mesh at the material boundaries, interpolates the normals and checks area conservation before the reduction. The simplification of the interior and the grilles keeps the perimeter of each section. `LamboCabin.py` adds the cabin equipment.
- In Blender and in the FVC files there are 74 641 triangles. The GLB has 74 127 after deduplication on export.

## Validation

- `python Tests/lambo_uv.py` checks the UVs of the rims, the absence of texture on the exterior, the pivots, the tyres, the wheel arches, the continuity of the bonnet and the trims, the movement of the spoiler and the fit of the side windows.

- `Tests/Lambo.ps1 -DebugGame -Cabin` captures the cabin to check seats, steering wheel, dashboard, console and linings. Use this option separately from `-Panels`.
- `Tests/Lambo.ps1 -DebugGame -Panels` makes a static inspection with doors, bonnet and boot open. Confirm visually that the lining follows each door and that no strips of sheet metal are left in the opening. It does not measure the opening animation.
- `Tests/Lambo.ps1 -DebugGame -Reference` and `Tests/Lambo.ps1 -DebugGame -RegentReference` capture, in separate runs, the Tidal GT and the Regent for comparison.
- `Tests/Lambo.ps1 -DebugGame -Tyres` shows each tyre, with the front wheels turned 32 degrees to each side.
- `Tests/Lambo.ps1 -DebugGame -CloseUp` captures the fit of the bodywork in detail in the TestZone.
- `Tests/Lambo.ps1 -DebugGame -Inspect` captures the front, the side and the rear before and after a dent in the TestZone.
- `Tests/Lambo.ps1 -DebugGame` checks the moving parts while driving. To play, use -TestLambo in the local TestZone with administrator or choose Lambo in K at the base.

The separation of the doors, the bonnet and the boot cuts the triangles on the planes of each panel. The exporter interpolates the UV coordinates and checks the conservation of the area on each source face. The trims sit on the same edges, in the reference frame of the moving part. The rear opening widens after the air intakes, leaving their rims fixed. The walls of the two compartments sit on the outline of the cuts and stay on the car. The four windows, the trims and the inner compartments are approximations. The reduction was done in Blender, without Tripo's Smart Mesh.
