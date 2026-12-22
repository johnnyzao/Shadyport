# Evidence box

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 58 × 42 × 32 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported and imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_EvidenceBox` | 360 / 100 / 34 |
| `SM_EvidenceBox_Body` | 158 / 74 / 18 |
| `SM_EvidenceBox_Door` | 202 / 26 / 16 |

**Opening:** Front door, hinge on the right. The block had a lid on top: the approved image has the door in front.

Sheet `T_SteelProps`, 1024, borrowed from [SteelProps](../../Shared/SteelProps/). Model 19 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h).

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 58 × 42 × 32. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 5 boxes, 60 triangles, maximum error 0.000001 cm. SHA-256 4097039b7e8d546d299004eb5deaf48015d3a50f1d1286e966180795bf3d8ca2.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Side_00|fixed|body|
|Side_01|fixed|body|
|Back_02|fixed|dark|
|Deck_03|fixed|body|
|Lid_04|lid|face|
