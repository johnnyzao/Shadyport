# Shop shelf

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 110 × 48 × 182 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_ShopShelf` | 138 / 64 / 48 |

Sheet `T_ShopFurniture`, 1024, borrowed from [Counter](../Counter/final/). Model 10 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 110 × 48 × 182. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 12 boxes, 144 triangles, maximum error 0.000005 cm. SHA-256 84b875bc52b85568ba8c8773da8bcb12d53ba3664abd5f428476340e3715c2e0.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Side_00|fixed|body|
|Side_01|fixed|body|
|Back_02|fixed|dark|
|Deck_03|fixed|body|
|Deck_04|fixed|body|
|Shelf_05|fixed|face|
|Shelf_06|fixed|face|
|Shelf_07|fixed|face|
|Shelf_08|fixed|face|
|Goods_09|stock|trim|
|Goods_10|stock|trim|
|Goods_11|stock|trim|
