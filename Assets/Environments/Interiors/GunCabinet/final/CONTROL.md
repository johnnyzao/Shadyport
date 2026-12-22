# Weapons cabinet · control sheet

Version 1 · 22 December 2026 · concept.png (GPT Image) · real scale 120 x 55 x 205 cm · seen from about 2 m in game. Inferred: back sheet and the inner face of the doors. Approved by the player on 22 December 2026.

| Component in the image | Shape and material | Technique |
|---|---|---|
| Case | Steel frame around inset doors | Geometry, 3 mm bevels |
| Doors | Pressed panel with round corners, 4 x 4 vents | Geometry for the leaf, panel and vents in normal and colour |
| Handles, lock | Blackened bars, round steel key lock on the viewer's right door | Geometry |
| Hinges | Three barrels per door on a strip that closes the gap | Geometry |
| Inside | Steel shelf, wood rack with 7 round notches, wood step, no weapons | Geometry |

## Imperfection map

| ID | Position | Size and layer |
|---|---|---|
| C1 | Each door, outer lower corner | 5 x 4 cm, paint down to steel |
| R1 | Around the handles | smoother paint |
| W1 | Door and case edges | bevel strip |

## Differences and notes

Doors turn 98 degrees around x 25, y 56.85 and not the 21.5, 57 of the block, so they clear the frame. Left and Right follow boxes.json: Left is the viewer's right. The low step has one front face, without the joint line of the image.

## Result

Triangles near / mid / far, everything open: 366 / 104 / 66. Sheet `ShopFurniture`, 1024, owned by the folder Counter. Checked with `check_prop.py` and seen beside the image, open or from behind, and at game distance on the three levels. Not tested: Unreal, collision in play, frame cost.
