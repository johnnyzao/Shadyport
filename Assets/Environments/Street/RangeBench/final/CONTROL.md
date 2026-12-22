# RangeBench · control sheet

Version 1 · 22 December 2026 · concept.png (GPT Image, front left, rear right) · real scale 160 x 70 x 105 cm · seen from 2 to 6 m in game.

**Inferred:** Underside of the top.

| Component in the PNG | Shape and material | Technique | Capture in shots/ |
|---|---|---|---|
| Top and shelf | Oiled brown wood, shelf of four boards | Geometry, worn bevels | pair, rear |
| Mat | Black ribbed rubber | 8 mm slab, ribs in normal | a |
| Frame | Four black legs, green rails under the top | Geometry | rear |
| Divider | Folded green frame, foam set back 8 mm | Geometry, foam in texture | a |

## Imperfection map

| ID | Position | Size | Visible at 100% | Layer |
|---|---|---|---|---|
| W1 | Edges of the top | lighter worn wood | yes | bevel strip |
| C1 | Divider edges | lighter paint | macro | bevel strip |

## Result

| Mesh | Near | Mid | Far |
|---|---:|---:|---:|
| `SM_RangeBench` | 388 | 92 | 60 |

Budget 600, everything open 388. One material, `M_YardProps`, 1024 sheet shared by the family.

**Collision:** 7 boxes: top with its rails, divider, shelf, legs. Shots pass between the legs.

**Differences from the image:** The divider rises 17 cm above the top. One per bench, at the right of the shooter side, so benches in a row share it. Two ribs of the image are drawn as one.

Approved by the player on 22 December 2026. Not tested in Unreal: import, light, frame cost, shots and opening.
