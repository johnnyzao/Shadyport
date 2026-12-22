# Nightstand

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 46 × 40 × 52 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_Nightstand` | 226 / 92 / 48 |
| `SM_Nightstand_Body` | 88 / 38 / 32 |
| `SM_Nightstand_Drawer` | 174 / 74 / 32 |

Sheet `T_HouseFurniture`, 1024, borrowed from [DrawerChest](../DrawerChest/final/). Model 1 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 46 × 40 × 52. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 10 boxes, 120 triangles, maximum error 0.000002 cm. SHA-256 4115ef46c39f1a75e24070bdc030bfc130af80ef885849351a359a7ad3c3c079.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Side_00|fixed|body|
|Side_01|fixed|body|
|Back_02|fixed|dark|
|Deck_03|fixed|body|
|Deck_04|fixed|body|
|Front_05|drawer0|face|
|Pull_06|drawer0|trim|
|Tray_07|drawer0|dark|
|Rail_08|drawer0|body|
|Rail_09|drawer0|body|
