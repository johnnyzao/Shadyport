# Metal locker

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 45 × 52 × 188 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_Locker` | 172 / 50 / 34 |
| `SM_Locker_Body` | 60 / 26 / 18 |
| `SM_Locker_Door` | 112 / 24 / 16 |

Sheet `T_YardProps`, 1024, borrowed from [YardProps](../../Shared/YardProps/). Model 14 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 45 × 52 × 188. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 7 boxes, 84 triangles, maximum error 0.000002 cm. SHA-256 0c83bdfc5b7e712016ba35496b36dc12e545795ab85223b8ef47be2414dcf4e1.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Side_00|fixed|body|
|Side_01|fixed|body|
|Back_02|fixed|dark|
|Deck_03|fixed|body|
|Deck_04|fixed|body|
|Leaf_05|door|face|
|Handle_06|door|trim|
