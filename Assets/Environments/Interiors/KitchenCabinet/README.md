# Kitchen cabinet

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 85 × 38 × 72 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_KitchenCabinet` | 364 / 148 / 68 |
| `SM_KitchenCabinet_Body` | 130 / 50 / 36 |
| `SM_KitchenCabinet_DoorLeft` | 136 / 52 / 18 |
| `SM_KitchenCabinet_DoorRight` | 136 / 52 / 18 |

Sheet `T_HouseFurniture`, 1024, borrowed from [DrawerChest](../DrawerChest/final/). Model 3 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 85 × 38 × 72. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 9 boxes, 108 triangles, maximum error 0.000002 cm. SHA-256 8f9c9a367feee5f82d9269281c79c6eca5afee6bd344f245f17e517e5a70b705.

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
