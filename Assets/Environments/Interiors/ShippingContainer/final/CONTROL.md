# ShippingContainer · control sheet

Version 1 · 22 December 2026 · concept.png (GPT Image, closed left, open right) · real scale 244 x 606 x 259 cm · seen from 2 to 6 m in game.

**Inferred:** Rear wall, left side, underside (not built), inside of the leaves (plain, with faint painted ribs) and ceiling.

| Component in the PNG | Shape and material | Technique | Capture in shots/ |
|---|---|---|---|
| Long walls | 22 trapezoidal waves, 36 mm deep | Real geometry on both sides in level 0, outside only in level 1, plain waves in level 2 | pair, clay |
| Doors | Five pressed panels per leaf, one lock rod each, black seal, three hinges | Geometry | a |
| Frame | Posts, rails and eight castings | Geometry, hole and rust of the castings in texture | a |
| Roof | 12 shallow pressed panels | Geometry in level 0 | pair |
| Inside | Light grey paint and brown floor | Own regions, removed from the closed mesh | open |

## Imperfection map

| ID | Position | Size | Visible at 100% | Layer |
|---|---|---|---|---|
| R1 | Edges of rails and posts | 1 to 3 cm rust chips | yes | colour, normal, roughness, tint mask |
| R2 | Castings | rust around the hole and edges | yes | colour, roughness, tint mask |
| L1 | Side and door paint | three thin long scratches per 2.3 m | macro | colour, roughness |
| W1 | Side | faint vertical water streaks | yes | colour |

## Result

| Mesh | Near | Mid | Far |
|---|---:|---:|---:|
| `SM_ShippingContainer` | 1620 | 642 | 352 |
| `SM_ShippingContainer_Body` | 1390 | 598 | 318 |
| `SM_ShippingContainer_Left` | 330 | 28 | 18 |
| `SM_ShippingContainer_Right` | 332 | 30 | 20 |

Budget 2400, everything open 2060 (levels 2 and 3: 682 and 356). One material, `M_YardProps`, 1024 sheet shared by the family.

**Collision:** 1 box closed. Open: floor, roof and three walls, plus one box per leaf. Closed outline within 4 cm, between castings.

**Differences from the image:** The open left leaf of the image shows its outside, which a leaf turned 98 degrees cannot do. The model shows the inside. Paint is 1.8 pixels per centimetre, soft when seen from under one metre.

Approved by the player on 22 December 2026. Not tested in Unreal: import, light, frame cost, shots and opening.
