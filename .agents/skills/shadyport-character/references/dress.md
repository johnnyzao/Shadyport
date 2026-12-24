# Clothes, textures and weights

## The budget

| Part | Near |
| --- | --- |
| Bare light skin | 9 000, of which 3 300 on the head |
| After the clothes hide their part | about 5 000 to 6 000 |
| Clothes and shoes | what is left, about 5 500 |
| Eyes, lashes, small pieces | a few hundred |
| **Whole dressed character** | **12 388** |

Hair and beards are separate meshes with their own limits, in the hair skill.

## Clothes

- Cut cloth on the light skin, a few millimetres away, with real openings, thickness at hems, seams and folds where cloth folds. A coloured body is not clothing.
- The shape carries the big folds, the baked normal map the small ones. Use [nano-banana-blender-pbr](../../nano-banana-blender-pbr/SKILL.md) for the material.
- **Clothes replace the skin they hide.** `cover.py` keeps 3 cm of skin inside each opening, gives it the weights of the cloth over it and sinks it a little. That is what stops skin coming through.
- Shoes: delete the whole foot before `cover.py`. With only 3 cm kept, toes came through the boots in a trial.
- Copy weights from the skin to the cloth, then look at shoulder, elbow, hip and knee in `pose.py`.

## Armpits

A vest shows a hole or a spike under the raised arm because the cloth follows the arm. `armpits.py` hands that part to the chest and spreads the bend. It changes only weights. It refuses sleeves, which must follow the arm.

Look with the arms level, up, forward and down. Fixing one often breaks another.

## Textures

- `UVMap` for the textures, `Layers` for the sheet of face and body paint. `game_mesh.py` writes both. The head keeps the layout of the base, so painted skins, scars and beards still fit.
- Small loose islands turn into triangles at a distance. Keep pieces large and leave room round them.
- `skin_map.py` prints flipped, empty and overlapping parts. A few tiny ones on the head are normal, none on the body.
- Colour sheets are sRGB. Normal, roughness and masks are data.
- `Col`, the corner colour, holds roughness in red.

## Rules of the game mesh

One mesh, slots `Outfit`, `Skin`, `Detail` in that order, 88 bones with the names of `SK_Model_F`, at most four influences a point, no point without a bone, rest pose untouched. The FBX options are in `export` of `body.py`. Changing one turns the character or breaks its shading.
