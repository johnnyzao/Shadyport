# Bookcase

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 94 × 34 × 195 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_Bookcase` | 150 / 70 / 48 |

Sheet `T_HouseFurniture`, 1024, borrowed from [DrawerChest](../DrawerChest/final/). Model 5 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 94 × 34 × 195. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 9 boxes, 108 triangles, maximum error 0.000006 cm. SHA-256 eb04108dfab3ea7deb945fc26696e87a1f8cd530551488a7dc988dbc789a9a41.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Side_00|slide|body|
|Side_01|slide|body|
|Back_02|slide|dark|
|Deck_03|slide|body|
|Deck_04|slide|body|
|Shelf_05|slide|face|
|Shelf_06|slide|face|
|Shelf_07|slide|face|
|Shelf_08|slide|face|
