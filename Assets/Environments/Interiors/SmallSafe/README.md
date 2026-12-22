# Small safe

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 48 × 38 × 38 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported and imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_SmallSafe` | 346 / 90 / 40 |
| `SM_SmallSafe_Body` | 126 / 48 / 14 |
| `SM_SmallSafe_Door` | 44 / 12 / 8 |
| `SM_SmallSafe_Dial` | 116 / 22 / 16 |
| `SM_SmallSafe_Lever` | 60 / 8 / 2 |
| `SM_SmallSafe_Bolts` | 56 / 20 / 12 |

**Opening:** Dial, then lever, then two bolts, while the key is held. The door follows and the bolts spring out again.

Sheet `T_SteelProps`, 1024, borrowed from [SteelProps](../../Shared/SteelProps/). Model 7 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h).

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 48 × 38 × 38. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 8 boxes, 96 triangles, maximum error 0.000002 cm. SHA-256 c3f61305b0832f184a8af7ff5d2a49a2fbeca2f38e47f11b85ad2597d7f392a7.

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
