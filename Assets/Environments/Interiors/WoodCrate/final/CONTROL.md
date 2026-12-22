# WoodCrate · control sheet

Version 1 · 22 December 2026 · concept.png (GPT Image, closed left, open right) · real scale 115 x 90 x 90 cm · seen from 2 to 6 m in game.

**Inferred:** Back boards and hinges from outside, the left side and the crate floor. The technical block had no front panel: a front was added, since the crate is cover.

| Component in the PNG | Shape and material | Technique | Capture in shots/ |
|---|---|---|---|
| Boards | Five horizontal pine boards per side with dark joints | Texture, joints in colour and normal | pair, a |
| Battens | Posts, bottom rail and middle batten 12 mm proud | Geometry, 3 mm bevels | clay |
| Lid | Boards, two end battens on top, two under it | Geometry, pivot at the rear edge, 100 degrees | open |
| Steel | Riveted plates: strap, catch, corner brackets, hinges | Thin boxes, rivets in texture | a |

## Imperfection map

| ID | Position | Size | Visible at 100% | Layer |
|---|---|---|---|---|
| K1 | Boards, right half, two upper knots | 2 cm | yes | colour, normal |
| D1 | Middle batten, about 45% up | 3 cm splintered dent | macro | colour, normal, roughness |
| S1 | Lowest board | slightly darker dirty band | yes | colour, roughness |

## Result

| Mesh | Near | Mid | Far |
|---|---:|---:|---:|
| `SM_WoodCrate` | 554 | 198 | 18 |
| `SM_WoodCrate_Body` | 360 | 156 | 8 |
| `SM_WoodCrate_Lid` | 194 | 42 | 10 |

Budget 900, everything open 554. One material, `M_YardProps`, 1024 sheet shared by the family.

**Collision:** 1 box closed, 5 + 1 open. Outline within 1 cm.

**Differences from the image:** The strap turns with the lid. The image leaves it standing on the front, which could not close. Inside faces stay in the closed mesh, 10 triangles.

Approved by the player on 22 December 2026. Not tested in Unreal: import, light, frame cost, shots and opening.
