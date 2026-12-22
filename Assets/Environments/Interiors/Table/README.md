# Table

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 135 × 80 × 76 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_Table` | 156 / 80 / 50 |

Sheet `T_HouseFurniture`, 1024, borrowed from [DrawerChest](../DrawerChest/final/). Model 39 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 135 × 80 × 76. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 5 boxes, 60 triangles, maximum error 0.000002 cm. SHA-256 fec8e2101bd4be350680e9a85fd2c02a26a7d90e61d24f5167dbe3271cd74668.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Leg_00|fixed|dark|
|Leg_01|fixed|dark|
|Leg_02|fixed|dark|
|Leg_03|fixed|dark|
|Top_04|fixed|body|
