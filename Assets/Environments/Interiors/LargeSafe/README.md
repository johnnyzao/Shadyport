# Large safe

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 95 × 82 × 148 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported and imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_LargeSafe` | 462 / 162 / 67 |
| `SM_LargeSafe_Body` | 142 / 62 / 20 |
| `SM_LargeSafe_Door` | 44 / 12 / 8 |
| `SM_LargeSafe_Dial` | 116 / 22 / 16 |
| `SM_LargeSafe_Wheel` | 160 / 66 / 23 |
| `SM_LargeSafe_Bolts` | 140 / 50 / 30 |

**Opening:** Dial, then five-spoke wheel, then five bolts, while the key is held. The door follows and the bolts spring out again.

Sheet `T_SteelProps`, 1024, borrowed from [SteelProps](../../Shared/SteelProps/). Model 8 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h).

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 95 × 82 × 148. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 8 boxes, 96 triangles, maximum error 0.000003 cm. SHA-256 323baf3b72cac624e3953fd4c92af7bc54c992720a0b09ee94b159e7ee0bddab.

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
|Dial_07|door|dark|
