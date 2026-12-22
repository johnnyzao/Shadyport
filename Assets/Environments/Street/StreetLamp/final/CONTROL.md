# StreetLamp · control sheet

Version 1 · 22 December 2026 · concept.png (GPT Image, prompt.txt) · real scale 60 x 140 x 520 cm (W x D x H) · seen from the ground, shade 4.5 m up. Approved by the player on 22 December 2026.

| Component in the PNG | Shape and material | Technique | Control |
|---|---|---|---|
| Pole | Round, tapered, 18 cm sleeve with one collar, flat cap | Turned geometry, 8 sides | pair, game |
| Arm and brace | Straight round arm falling to the shade, short diagonal brace | Geometry | macro |
| Shade | Bell 60 cm wide, cream inside, warm white diffuser, off | Turned geometry, 12 sides | macro, near |
| Floor plate | 24 cm square, four bolts | Geometry, bolts in colour and normal | near |

## Imperfection map

| ID | Position | Size | Visible at 100% |
|---|---|---|---|
| C1 | Floor plate, front and right edges | 1 to 2 cm chips | macro |
| Clean | Pole, arm, shade | none | keep intact |

## Inferred

Underside of the shade and the diffuser (the image only shows its edge), stem end cap.

## Result

LOD0 340, LOD1 168, LOD2 92 triangles, budget 400. One material, shared 1024 sheet `T_StreetFurniture` (this folder owns it). Passes check_prop.py. Origin at the pole, not at the middle of the box: X runs from -12 to 128 cm. No emissive map: the lit state is a light and a material decision for the game.

Not done: Khronos validator (not installed here), Unreal import, frame cost.
