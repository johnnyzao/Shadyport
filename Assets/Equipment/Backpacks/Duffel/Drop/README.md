# Open Duffel · personal loot

Static variant of [Duffel.blend](../Duffel.blend) (SHA-256 `C9293B3E444439A5413633C0E37DEF7DE777E6C8CAA55773AF59BA7A9552CD2E`). The origin of the Tripo model supplied by the player is in the [backpack record](../README.md). The money is set dressing. The lootable content is still the lost inventory, even when there is no money.

| Fixed part | Origin and contact | Material |
| --- | --- | --- |
| Body, pockets, side zips | Level body, bottom at Z=0, curved upper cut | M_Duffel and M_Duffel_Metal |
| Rear strap | Strap_Display folded at the suspension points | M_Duffel_Webbing and M_Duffel_Metal |
| Mouth and inner bottom | Zip_Lining closed with folded edge, Zip_Teeth along the perimeter | M_Duffel_Inside and M_Duffel_Metal |
| 18 stacks | Four piles of four and two loose stacks on top | M_CashStack from the [official Cash Stack](../../../Cash/Cash.glb) |

The Blender file and the GLB contain 18 instances of the same mesh. The two upper stacks keep the original measurements. The inner ones use 86% of the width and length to respect the curvature of the lining. The FBX gathers only the parts of the bag, with the pivot at the base, length in X and vertical in Z. In Unreal, the actor adds the 18 instances of SM_CashStack with Nanite. The extended strap counts towards the total width. The bag has a simple box collision. The actor keeps movement collision disabled and checks the reach and visibility of the loot.

## Reproduction from the root

```powershell
$d = 'Assets/Equipment/Backpacks/Duffel/Drop'
blender -b --factory-startup --python-exit-code 1 -P "$d/drop.py"
python Tools/RunTest.py -n 1 -- "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -RenderOffscreen -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384 "-ExecutePythonScript=$PWD/$d/import_drop.py"
./Tools/Build.ps1
python Tools/RunTest.py -n 2 -- Tests/DuffelDrop.ps1
```

The script requires the official CashStack.blend. The source Cash.glb has the same SHA-256 as the file supplied by the player, cash stack 3d model.glb. The importer uses the editor with offscreen rendering to create the LODs, like the original Duffel one. It reuses the three existing materials without saving them again.

## Verification

The FBX reopened in Blender 4.5.15 has 13 828 triangles. Unreal 5.9 Development imported the bag with 13 815, 6907, 3453 and 1382 triangles in the four LODs, four materials and one collision box. The bag without the stacks measures 47.65 × 38.50 × 22.06 cm, with the base at Z=0. The new lining and the teeth have two faces per edge and consistent orientation. The outer skin and the original straps are partial surfaces, with a separate lining.

The 3D preview was approved in Chrome. The validation of death and looting over the network in Unreal is pending.

The network test uses a local TestZone room. To exercise the death rule for whoever has a base, it temporarily enables that condition only during the call to Eliminate. It empties the observer's supplies to make room and requests access and transfer through the inventory RPCs. The normal Alpha room still restocks the kit. The test does not change the rules of the room or save a base.
