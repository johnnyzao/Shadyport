# Caldera HD

The four GLBs came from the player's Downloads folder, from a Tripo Image-to-3D generation. The originals kept here have the same SHA-256 as the downloaded files. The terms of the player's Tripo account apply. None of the four files uses meshopt.

| Grenade | Original | Source triangles | Dimensions X × Y × Z in cm |
| --- | --- | ---: | --- |
| Mist | smoke grenade 3d model.glb | 22 093 | 8.29 × 7.45 × 16.20 |
| Tremor | he grenade 3d model.glb | 25 404 | 7.38 × 6.85 × 10.10 |
| Glare | flashbang 3d model.glb | 21 167 | 7.03 × 5.62 × 14.50 |
| Kelp | gas grenade 3d model.glb | 22 234 | 6.85 × 5.85 × 14.10 |

| Part | Parent part | Movement | Pivot and contact |
| --- | --- | --- | --- |
| Body | Root | Rigid with the hand and then with the projectile | Centre of the box, aligned with the Caldera grip point |
| Fuse, ring and lever | Body | Rigid with the body in the existing gesture | Part of the same atlas and the same mesh. There is no articulation of their own in the current gesture |

I kept the triangles, UVs, silhouettes and marks of the atlas. Uniform metric scale per model, +Z up and the illustrated front at −Y in Blender. The editable files with packed textures are in `HD/`. The finish maps the roughness to 0.36–0.86 and the metallic to 0.02–0.72. In Unreal, the 2K normal texture uses the inverted green channel for DirectX and the 2K RM uses G for roughness and B for metallic.

## Reproduce

From the Shadyport root:

```powershell
New-Item -ItemType Directory -Force output/caldeira-hd
blender -b --factory-startup --python-exit-code 1 -P Assets/Grenades/Caldera/finish_hd.py -- output/caldeira-hd
$engine = (Get-ItemProperty 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.9').InstalledDirectory
$root = (Get-Location).Path
python Tools/RunTest.py -n 1 -- "$engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$root\Shadyport.uproject" -run=pythonscript "-script=$root\Assets\Grenades\Caldera\import_hd.py" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics "-abslog=$root\output\caldeira-hd\unreal.log"
```

The importer uses `/Game/Shadyport/Caldera/{Mist,Sismo,Lume,Alga}_HD` for the meshes, with Nanite and simple box collision. The projectile keeps its own game collision.

## Checks

I reopened the four editable files, confirmed the three packed 2048 × 2048 textures and confirmed the pivots in Blender. I inspected the six orthographic directions and the three-quarter view with the atlas and with a neutral material. The inspection sheets are in `output/caldeira-hd/`. Validating the finger closure, the intermediate poses and the throw requires the test in the TestZone.

The UE 5.9 importer finished with `CALDEIRA_HD_IMPORT PASS`. The four saved meshes have Nanite enabled and the same dimensions as in Blender. The fallback meshes of Mist, Tremor, Glare and Kelp have 1 759, 2 671, 1 964 and 2 481 triangles, respectively. The first attempt saved only the Mist textures and material because the mesh editing subsystem is not available in the commandlet. The final FBX contains the collision box named `UBX_<modelo>_00`, so the importer uses the collision of the file itself.
