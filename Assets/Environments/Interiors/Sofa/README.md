# Sofa

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 198 × 85 × 85 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_Sofa` | 512 / 206 / 116 |

Sheet `T_HouseSoft`, 1024, borrowed from [HouseSoft](../../Shared/HouseSoft/). Model 38 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 198 × 85 × 85. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 9 boxes, 108 triangles, maximum error 0.000003 cm. SHA-256 f24dc89997727ecd27e61fa7d34cf1609b76b7bc36399ce43cd9cec5d1b7786b.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Leg_00|fixed|dark|
|Leg_01|fixed|dark|
|Leg_02|fixed|dark|
|Leg_03|fixed|dark|
|Frame_04|fixed|body|
|Cushion_05|fixed|face|
|Back_06|fixed|dark|
|Arm_07|fixed|trim|
|Arm_08|fixed|trim|
