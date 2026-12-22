# Pharmacy cabinet

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 100 × 40 × 168 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported and imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_PharmacyCabinet` | 426 / 183 / 78 |
| `SM_PharmacyCabinet_Body` | 182 / 82 / 32 |
| `SM_PharmacyCabinet_DoorRight` | 136 / 57 / 28 |
| `SM_PharmacyCabinet_DoorLeft` | 108 / 44 / 18 |
| `SM_PharmacyCabinet_GlassRight` | 2 / 2 / 2 |
| `SM_PharmacyCabinet_GlassLeft` | 2 / 2 / 2 |

**Opening:** Two glazed doors. Each pane is its own mesh, always drawn, and follows its door.

Sheet `T_SteelProps`, 1024, borrowed from [SteelProps](../../Shared/SteelProps/). Model 17 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h).

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 100 × 40 × 168. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 9 boxes, 108 triangles, maximum error 0.000004 cm. SHA-256 e4bc68612f1b0accb71d3e9f53243fe2419624af853c58f928d754d2105d5337.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Side_00|fixed|body|
|Side_01|fixed|body|
|Back_02|fixed|dark|
|Deck_03|fixed|body|
|Deck_04|fixed|body|
|Leaf_05|left|face|
|Handle_06|left|trim|
|Leaf_07|right|face|
|Handle_08|right|trim|
