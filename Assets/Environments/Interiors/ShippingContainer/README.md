# Shipping container

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 244 × 606 × 259 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_ShippingContainer` | 1620 / 642 / 352 |
| `SM_ShippingContainer_Body` | 1398 / 624 / 318 |
| `SM_ShippingContainer_Left` | 330 / 28 / 18 |
| `SM_ShippingContainer_Right` | 332 / 30 / 20 |

Sheet `T_YardProps`, 1024, borrowed from [YardProps](../../Shared/YardProps/). Model 22 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 244 × 606 × 259. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 8 boxes, 96 triangles, maximum error 0.000010 cm. SHA-256 3ded4b10e9f9377fbcfbc4fe0945ef879eff376a18a28a2253f627ff27b01c96.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Side_00|fixed|body|
|Side_01|fixed|body|
|Deck_02|fixed|body|
|Deck_03|fixed|body|
|Leaf_04|left|face|
|Handle_05|left|trim|
|Leaf_06|right|face|
|Handle_07|right|trim|
