# Desk with locked drawer

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 140 × 70 × 76 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported and imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_Desk` | 254 / 102 / 38 |
| `SM_Desk_Body` | 130 / 56 / 26 |
| `SM_Desk_Drawer0` | 124 / 46 / 12 |

**Opening:** One drawer, on the left seen from the front.

Sheet `T_SteelProps`, 1024, borrowed from [SteelProps](../../Shared/SteelProps/). Model 16 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h).

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 140 × 70 × 76. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 10 boxes, 120 triangles, maximum error 0.000003 cm. SHA-256 27c51a6d6b61a8cb6acc3f92b8f98f20d25e8dcb423c2a33c69c217d949523de.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Leg_00|fixed|dark|
|Leg_01|fixed|dark|
|Leg_02|fixed|dark|
|Leg_03|fixed|dark|
|Top_04|fixed|body|
|Front_05|drawer0|face|
|Pull_06|drawer0|trim|
|Tray_07|drawer0|dark|
|Rail_08|drawer0|body|
|Rail_09|drawer0|body|
