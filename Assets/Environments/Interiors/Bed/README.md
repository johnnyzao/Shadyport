# Bed

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 105 × 202 × 60 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_Bed` | 332 / 156 / 110 |

Sheet `T_HouseSoft`, 1024, borrowed from [HouseSoft](../../Shared/HouseSoft/). Model 37 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 105 × 202 × 60. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 8 boxes, 96 triangles, maximum error 0.000003 cm. SHA-256 9d0dd0c1062c943499d443c2f11f8904bc5c49c0545fe49acd5d1eebdd89067e.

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
|Pillow_07|fixed|trim|
