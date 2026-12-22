# Dumpster · control sheet

Version 1 · 22 December 2026 · concept.png (GPT Image, prompt.txt) · real scale 180 x 105 x 135 cm (W x D x H) · seen from about 2 m. Approved by the player on 22 December 2026.

| Component in the PNG | Shape and material | Technique | Control |
|---|---|---|---|
| Body | Tapered steel, three pressed ribs in front | Geometry with a real inside | pair, open |
| Rim | Folded, 8 cm high | Geometry | macro |
| Lid | Arched, 2 cm thick, bar handle, two hinges | Own part, tips back 100 degrees | open |
| Pins and wheels | One steel pin a side, four small wheels | Turned geometry | pair |

## Imperfection map

| ID | Position | Size | Visible at 100% |
|---|---|---|---|
| D1 | Front, between the second and third rib, low | 20 x 12 cm shallow dent | graze |
| W1 | Corners of rim and lid | bare steel | yes |
| G1 | Last 20 cm of the body | light dirt | yes |

## Inferred

Rear, right rear wheel, underside and inside floor. The image draws the open lid flat inside, here it follows the arch.

## Result

LOD0 506, LOD1 234, LOD2 150 triangles, budget 1200. One material, shared 1024 sheet `T_StreetFurniture` in `StreetLamp/final`. Passes check_prop.py. The image came out in the dark blue-grey of the family and not in the bottle green of the prompt. Kept, it matches the other five. The lid needs `pitch` in the movement, which the skill tools and the game do not turn yet: check_prop.py cannot test it, check_tip.py does, in 41 positions.

Not done: Khronos validator (not installed here), Unreal import, frame cost.
