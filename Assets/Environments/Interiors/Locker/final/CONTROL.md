# Locker · control sheet

Version 1 · 22 December 2026 · concept.png (GPT Image, closed left, open right) · real scale 45 x 52 x 188 cm · seen from 2 to 6 m in game.

**Inferred:** Back, left side, inside of the door and floor.

| Component in the PNG | Shape and material | Technique | Capture in shots/ |
|---|---|---|---|
| Body | Folded sheet with a thin front lip | Geometry, 4 mm bevels | pair |
| Door | One leaf, two groups of six vents, blank label holder | Leaf in geometry, vents and holder in colour and normal | a |
| Handle | Blackened bar with riveted ends | Geometry, rivets in texture | a |
| Inside | Shelf and rail | Geometry in level 0 | open |

## Imperfection map

| ID | Position | Size | Visible at 100% | Layer |
|---|---|---|---|---|
| S1 | Door, above the middle | 10 cm oblique scratch | yes | colour, normal, roughness, tint mask |
| S2 | Door, below the middle | 18 cm oblique scratch | yes | same |
| C1 | Lower corners of door and sides | 1 cm chips, bare steel | macro | colour, metal, roughness, tint mask |

## Result

| Mesh | Near | Mid | Far |
|---|---:|---:|---:|
| `SM_Locker` | 172 | 50 | 34 |
| `SM_Locker_Body` | 60 | 26 | 18 |
| `SM_Locker_Door` | 112 | 24 | 16 |

Budget 500, everything open 172. One material, `M_YardProps`, 1024 sheet shared by the family.

**Collision:** 1 box closed, 5 + 1 open. Handle left out.

**Differences from the image:** The hinge side of the leaf is slanted 22 mm so it clears the lip when it turns. Vents are flat relief.

Approved by the player on 22 December 2026. Not tested in Unreal: import, light, frame cost, shots and opening.
