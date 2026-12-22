# Counter

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 180 × 68 × 105 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_Counter` | 122 / 58 / 42 |

Sheet `T_ShopFurniture`, 1024, its own. Model 36 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 180 × 68 × 105. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 2 boxes, 24 triangles, maximum error 0.000002 cm. SHA-256 62b4e8abd72267bc97abba0cf44991e22cac840d477ba82c72e1e4bf6812d330.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Body_00|fixed|body|
|Panel_01|fixed|trim|
