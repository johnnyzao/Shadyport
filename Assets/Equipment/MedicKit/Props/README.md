# MedicKit · props of proposal 01

The source model is [aid.glb](../../Revision-03/models/aid.glb). The file medkit.blend contains the editable parts. medkit.glb is the export used in the Shipyard comparison. The origin of Compress in the blend is on the tray and the one in the GLB is at zero so that the viewer can position it.

The exporter groups the parts by movement and keeps the linear materials from Blender, with roughness of 0.56 for the box, stripes and button, 0.80 for the rubbers and 0.92 for the gauze. The meshes are visual accessories, with no physical collision. The gesture code controls visibility. The kit already exists in the game as MedicKit.

## Reference frames

Local coordinates in cm in Unreal. For the preview points in metres the conversion is (X,Z,Y) × 100. The X reflection that the viewer applies to the Kit is in the geometry of the box and the lid. The components use unit scale.

| Mesh | Pivot and movement | Triangles in the FBX |
| --- | --- | ---: |
| SM_MedicKit_Kit | Centre of the box. The fixed grip is at (+14,0,0) and the bar follows Y. The tray, the hinges, the spare gauze and the seals stay in the box. | 7448 |
| SM_MedicKit_Lid | Hinge axis at (0,−9.5, +2.5) relative to the box, with X as the rotation axis. The latch follows the lid, 19.5 cm along +Y. The opening of 1.52 radians raises the free end. | 2660 |
| SM_MedicKit_Gauze | Centre of the compress. Rest position 1.6 cm above the centre of the kit. Follows the right hand. | 300 |
| SM_MedicKit_Wrapper | Same pivot and pose as the compress. Hide when the wrapper is torn. | 2100 |

The meshes and the five materials are in `/Game/Shadyport/Equipment/MedicKit`. The table of dimensions and materials is in manifest.json.

## Reproduction at the project root

```powershell
$src = (Resolve-Path Assets/Equipment/MedicKit/Aderecos).Path
blender -b -P "$src/build.py"
blender -b -P "$src/export.py"
$engine = (Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9').InstalledDirectory
$dest = (New-Item -ItemType Directory -Force "output/medickit-import-$(Get-Date -Format yyyyMMdd-HHmmss)").FullName
python Tools/RunTest.py -n 1 -- "$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -run=pythonscript "-script=$src/import_post.py" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics "-abslog=$dest/import.log"
```

To verify the assets already saved, repeat the last line with `-MedicKitVerify`. There is no need to generate the blend again to export a change made directly in it.

## Verification

The four FBX files were reopened in Blender 4.5.15. The bidirectional comparison of the vertices against the preview GLB gave a maximum error below 0.000003 cm. The indices change because the GLB splits vertices at UV seams and hard edges. The proof in the game in motion, including finger contacts and the fit against the clothing, belongs to the animation tests.

On 19/12/2026, the Unreal 5.9 commandlet finished with POSTO_IMPORT PASS and code 0. It saved four meshes and five materials. The local boxes of the four parts matched the manifest and every section received the expected material. Nanite was enabled on all parts. The query get_num_triangles(0) on the fallback geometry returned 1686, 566, 282 and 704 triangles, respectively. The counts in the table refer to the source geometry. The validation of this import ran without rendering.
