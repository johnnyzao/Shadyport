# Jewellery counter

## Final model

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 150 × 62 × 95 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported and imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_JewelryCounter_Body` | 210 / 98 / 50 |
| `SM_JewelryCounter_Glass` | 10 / 10 / 10 |
| `SM_JewelryCounter_Slider` | 2 / 2 / 2 |

**Opening:** One of the two rear panes slides 68 cm in front of the other. The block had a loose front glass.

Sheet `T_SteelProps`, 1024, borrowed from [SteelProps](../../Shared/SteelProps/). Model 12 of the block kit, connected in [ShadyportFurnitureMeshes.h](../../../../Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h).

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).

## Technical block

Measurements W × D × H in cm · 150 × 62 × 95. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials. Replaced by the final model above.

Blender 4.5.15 LTS · GLB reimported, 7 boxes, 84 triangles, maximum error 0.000001 cm. SHA-256 d9a5893a435d8258a15117740a4d5d40041df77ac9bc0e373b5edf3c8a2477ce.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Side_00|fixed|body|
|Side_01|fixed|body|
|Back_02|fixed|dark|
|Deck_03|fixed|body|
|Deck_04|fixed|body|
|Pane_05|glass|glass|
|Shelf_06|fixed|face|
