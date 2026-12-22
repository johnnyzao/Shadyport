# Bottles and packages for the shelves

Approved by the player on 22 December 2026, from `final/concept.png`. Ten separate objects, each standing on its own origin with the label on +X in Unreal. Exported and imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_ShelfGoods_Whisky` | 122 / 46 / 46 |
| `SM_ShelfGoods_Wine` | 132 / 88 / 44 |
| `SM_ShelfGoods_Rum` | 180 / 120 / 60 |
| `SM_ShelfGoods_Gin` | 180 / 120 / 60 |
| `SM_ShelfGoods_Flask` | 122 / 46 / 46 |
| `SM_ShelfGoods_Tin` | 112 / 56 / 28 |
| `SM_ShelfGoods_Carton` | 30 / 10 / 10 |
| `SM_ShelfGoods_Bag` | 10 / 10 / 10 |
| `SM_ShelfGoods_Perfume` | 86 / 32 / 32 |
| `SM_ShelfGoods_Can` | 156 / 104 / 52 |

| Item of the game | Meshes |
|---|---|
| Bottle of liquor (112) | Whisky, Wine, Rum, Gin and Flask, chosen by the place on the shelf |
| Tobacco (113) | Tin |
| Perfume (114) | Perfume |
| Medicine box (119) | Carton |

The bag and the can have no item yet, so nothing shows them. The choice is in [ShadyportLootGesture.cpp](../../../../Source/Shadyport/Visuals/Characters/ShadyportLootGesture.cpp). Bottles are opaque to stay light.

Sheet `T_SteelProps`, 1024, borrowed from [SteelProps](../../Shared/SteelProps/). From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md).
