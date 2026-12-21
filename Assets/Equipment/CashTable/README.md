# Cash table

Player's Nano Banana concept (`concept.png`), modelled in Blender 4.5.15 without Tripo credits. Approved by the player on 20 December 2026.

| Part | Measurements | Mesh | Unreal |
|---|---|---|---|
| `SM_CashTable` | 154 × 58 × 78 cm, pivot on the floor | 6 712 triangles, wood and metal, 2K maps | Nanite, five collision boxes (top and legs) |
| `SM_CashBrick` | pile of 5 stacks, 15 × 7 × 9 cm, pivot at the base | 60 triangles, 1K maps baked from `SM_CashStack` | Instances, no collision |

Destination `/Game/Shadyport/Equipment/Cash`. OpenGL normals, green inverted once in the importer.

## Reproduce
1. `blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/CashTable/export_table.py`
2. `import_table.py` with UnrealEditor-Cmd `-run=pythonscript`, through the queue `python Tools/RunTest.py -n 1 --`. It ends with `CASH_TABLE_IMPORT PASS`.
3. `sources/` holds the construction scripts. They were run in `output/mesa-dinheiro/` and use paths from that folder. `build-rule.mjs` generates the table in `ShadyportCashRules.h` from `pyramid.mjs`.

## In the game
Only in the TestZone, with admin. It spawns with 2 100 000 in three pyramids of 14 piles. The last pile placed is always the one removed. In the integration the money ended up 3 cm closer to the player than in the approved preview.

## Verification
`Tests/CashRules.cpp` (support, overlap and conservation) and `Tests/cash_cycle.py --capture` pass in Unreal 5.9 in Development, twice in a row. Captures viewed with the table full, half full and empty.
To be checked: hand contact with the new gesture and the performance gain of the light pile. The loose stack and the one in the hand come out grey until `M_CashStack` gets the permission for instances.
