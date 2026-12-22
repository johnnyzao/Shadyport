# Glass display case

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 110 × 55 × 140 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_GlassCase_Body` | 126 / 62 / 42 |
| `SM_GlassCase_Glass` | 2 / 2 / 2 |

Sheet `T_ShopFurniture`, 1024, borrowed from [Counter](../Counter/final/). Model 11 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 110 × 55 × 140. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 7 boxes, 84 triangles, maximum error 0.000003 cm. SHA-256 6c1e011a9df5177d642ccc8986eb6828509b4b172b24e5b12e4cbf93e1fd15a4.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Side_00|fixed|body|
|Side_01|fixed|body|
|Back_02|fixed|dark|
|Deck_03|fixed|body|
|Deck_04|fixed|body|
|Pane_05|glass|glass|
|Shelf_06|fixed|face|
