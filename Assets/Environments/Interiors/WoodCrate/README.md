# Wooden crate

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 115 × 90 × 90 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_WoodCrate` | 554 / 198 / 18 |
| `SM_WoodCrate_Body` | 360 / 156 / 8 |
| `SM_WoodCrate_Lid` | 194 / 42 / 10 |

Sheet `T_YardProps`, 1024, borrowed from [YardProps](../../Shared/YardProps/). Model 21 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 115 × 90 × 90. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 5 boxes, 60 triangles, maximum error 0.000001 cm. SHA-256 aea0119589fd08aacc34a5b82f1472eb88b06ac996ed6ff8b7d13bf9b6482842.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Side_00|fixed|body|
|Side_01|fixed|body|
|Back_02|fixed|dark|
|Deck_03|fixed|body|
|Lid_04|lid|face|
