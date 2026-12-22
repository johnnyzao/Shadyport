# Fridge

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 74 × 74 × 185 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported and imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_Fridge` | 226 / 86 / 26 |
| `SM_Fridge_Body` | 122 / 54 / 16 |
| `SM_Fridge_Door` | 134 / 32 / 10 |
| `SM_Fridge_Glass` | 16 / 8 / 2 |

**Opening:** One door, hinge on the right. Glass shelves are a separate mesh, drawn once it opens.

Sheet `T_SteelProps`, 1024, borrowed from [SteelProps](../../Shared/SteelProps/). Model 4 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h).

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 74 × 74 × 185. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 7 boxes, 84 triangles, maximum error 0.000004 cm. SHA-256 4eebd429114e3671766764f5d1792b9af1de27c73045c4e3b110f169ba3530c0.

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
