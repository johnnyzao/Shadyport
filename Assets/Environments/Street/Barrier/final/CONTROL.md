# Barrier · control sheet

Version 1 · 22 December 2026 · concept.png (GPT Image, front left, rear right) · real scale 200 x 60 x 100 cm · seen from 2 to 6 m in game.

**Inferred:** Nothing large: both long faces and one end are in the image, the other end repeats it.

| Component in the PNG | Shape and material | Technique | Capture in shots/ |
|---|---|---|---|
| Profile | Foot, slope, wall and 20 cm top | Geometry, 14 mm chamfers | pair, clay |
| Lift slots | Two through the foot, 26 x 9 cm | Geometry | pair |
| End groove | Vertical, 4 cm | Colour and normal | side |
| Yellow band | Worn, along both long faces | Texture | a |

## Imperfection map

| ID | Position | Size | Visible at 100% | Layer |
|---|---|---|---|---|
| C1 | Upper corner of the long face, right | 6 cm chip with coarse stones | yes | colour, normal |
| C2, C3, C4 | Lower corners and upper left | 3 to 6 cm chips | yes | colour, normal |
| S1 | Under the band | grey water streaks | yes | colour |
| P1 | Everywhere | small air holes | macro | colour, normal |

## Result

| Mesh | Near | Mid | Far |
|---|---:|---:|---:|
| `SM_Barrier` | 96 | 52 | 28 |

Budget 220, everything open 96. One material, `M_YardProps`, 1024 sheet shared by the family.

**Collision:** 11 boxes following the slope in steps, slots open. Largest gap to the mesh 2 cm.

**Differences from the image:** Chips are painted, the outline stays straight.

Approved by the player on 22 December 2026. Not tested in Unreal: import, light, frame cost, shots and opening.
