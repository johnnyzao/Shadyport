# Filing cabinet

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 48 × 62 × 130 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported and imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_FilingCabinet` | 290 / 111 / 64 |
| `SM_FilingCabinet_Body` | 70 / 50 / 18 |
| `SM_FilingCabinet_Drawer0` | 84 / 30 / 14 |
| `SM_FilingCabinet_Drawer1` | 84 / 30 / 14 |
| `SM_FilingCabinet_Drawer2` | 112 / 43 / 24 |

**Opening:** Three separate drawers, from the bottom up.

Sheet `T_SteelProps`, 1024, borrowed from [SteelProps](../../Shared/SteelProps/). Model 15 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h).

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 48 × 62 × 130. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 20 boxes, 240 triangles, maximum error 0.000005 cm. SHA-256 3e2ff21ccfe76020026a76538e2f9eac6d8cde1db4997c2f93f0f1c12fb7ece0.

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
|Front_10|drawer1|face|
|Pull_11|drawer1|trim|
|Tray_12|drawer1|dark|
|Rail_13|drawer1|body|
|Rail_14|drawer1|body|
|Front_15|drawer2|face|
|Pull_16|drawer2|trim|
|Tray_17|drawer2|dark|
|Rail_18|drawer2|body|
|Rail_19|drawer2|body|
