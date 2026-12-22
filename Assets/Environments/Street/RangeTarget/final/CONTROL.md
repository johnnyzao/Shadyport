# RangeTarget · control sheet

Version 1 · 22 December 2026 · concept.png (GPT Image, front left, rear right) · real scale 60 x 50 x 180 cm · seen from 2 to 6 m in game.

**Inferred:** Nothing large: both faces are in the image.

| Component in the PNG | Shape and material | Technique | Capture in shots/ |
|---|---|---|---|
| Board | Abstract outline with cut corners, 16 mm thick | Geometry, real outline | pair |
| Print | Charcoal shape, three rings, orange centre, one upper ring | Texture, 4.1 pixels per centimetre | a |
| Stand | Two feet, two posts, cross bar, clamps | Geometry | rear |

## Imperfection map

| ID | Position | Size | Visible at 100% | Layer |
|---|---|---|---|---|
| H1 to H6 | Around the rings, same places on the back | six holes with torn pale edges, 3 cm | yes | colour, normal |
| E1 | Ends of the feet | thin bare steel line | macro | colour, metal |

## Result

| Mesh | Near | Mid | Far |
|---|---:|---:|---:|
| `SM_RangeTarget` | 248 | 100 | 86 |

Budget 320, everything open 248. One material, `M_YardProps`, 1024 sheet shared by the family.

**Collision:** 7 boxes: board in two parts, posts, feet and cross bar. Shots pass between the posts.

**Differences from the image:** The holes are painted, light does not pass through. No face or body.

Approved by the player on 22 December 2026. Not tested in Unreal: import, light, frame cost, shots and opening.
