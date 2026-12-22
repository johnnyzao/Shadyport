# Gun cabinet

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 120 × 55 × 205 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_GunCabinet` | 228 / 82 / 46 |
| `SM_GunCabinet_Body` | 226 / 44 / 42 |
| `SM_GunCabinet_DoorRight` | 56 / 28 / 12 |
| `SM_GunCabinet_DoorLeft` | 84 / 32 / 12 |

Sheet `T_ShopFurniture`, 1024, borrowed from [Counter](../Counter/final/). Model 20 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 120 × 55 × 205. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 9 boxes, 108 triangles, maximum error 0.000009 cm. SHA-256 9c6825d8eda5c0ff52e346e509af4a539360950dd29e1cdbb94c4230a531b119.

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
