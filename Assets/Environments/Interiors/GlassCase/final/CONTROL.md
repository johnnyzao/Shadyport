# Display case · control sheet

Version 1 · 22 December 2026 · concept.png (GPT Image) · real scale 110 x 55 x 140 cm · seen from about 2 m in game. Inferred: ceiling of the inside. Approved by the player on 22 December 2026.

| Component in the image | Shape and material | Technique |
|---|---|---|
| Case | Dark steel, solid sides, recessed plinth | Geometry |
| Top, shelf | Wood | Geometry |
| Lining | Warm grey felt | Texture |
| Pane | Clear, one part of its own | 2 triangles, second material M_ShopGlass, no maps |
| Lock | Round, centre of the lower rail | Geometry |

## Imperfection map

| ID | Position | Size and layer |
|---|---|---|
| C1 | Both front lower corners | 2 x 10 cm, paint down to steel |
| W1 | Front edge of the top | bevel strip |

## Differences and notes

The diagonal reflection of the image is not painted: the reflection comes from the scene. In the game the pane needs a translucent material made by hand, import_prop.py only makes the opaque one. The Glass part can be hidden when it breaks.

## Result

Triangles near / mid / far, everything open: 128 / 64 / 44. Sheet `ShopFurniture`, 1024, owned by the folder Counter. Checked with `check_prop.py` and seen beside the image, open or from behind, and at game distance on the three levels. Not tested: Unreal, collision in play, frame cost.
