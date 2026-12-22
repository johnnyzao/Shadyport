# ATM

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 72 × 68 × 158 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported and imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_ATM` | 610 / 140 / 40 |
| `SM_ATM_Body` | 422 / 78 / 14 |
| `SM_ATM_Door` | 188 / 62 / 26 |

**Opening:** The whole front is a door, hinge on the right. Four cash cassettes inside.

Sheet `T_SteelProps`, 1024, borrowed from [SteelProps](../../Shared/SteelProps/). Model 13 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h).

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 72 × 68 × 158. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 8 boxes, 96 triangles, maximum error 0.000006 cm. SHA-256 29a76370d5b0ab354e90ad21c5d790eea35085527ebe8b422ee7c2c2baad1e7f.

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
|Panel_07|door|dark|
