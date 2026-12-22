# Two-door wardrobe

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 120 × 62 × 210 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_Wardrobe` | 356 / 150 / 68 |
| `SM_Wardrobe_Body` | 174 / 60 / 36 |
| `SM_Wardrobe_DoorLeft` | 136 / 52 / 18 |
| `SM_Wardrobe_DoorRight` | 136 / 52 / 18 |

Sheet `T_HouseFurniture`, 1024, borrowed from [DrawerChest](../DrawerChest/final/). Model 2 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 120 × 62 × 210. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 9 boxes, 108 triangles, maximum error 0.000005 cm. SHA-256 ef564521450fd6d6c94982d87f5fb26b939cdb5a64ba49f7b2081c027b45a469.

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
