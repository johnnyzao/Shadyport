# Shape

## The sculpt table

`data/hush-sculpt.json` is the full recipe of Hush and rebuilds his approved body exactly. Copy it to `output/`, change the numbers there and read the first lines of `sculpt.py` for every field.

- Heights are millimetres **on the body being shaped**. Print them first with `measure.py` and the joints of the skeleton.
- `mix` names shapes that exist in the base. The base of Raven has its own names.
- Change limbs by thickness round the bones, never by scaling the arm sideways: that changes its length and moves the hand.
- Move the shoulders in with `shoulders`, so the bones go too. Skin moved without its bones tears in every animation.
- A push has a soft edge. If its reach is under two triangles wide it leaves a dent: make it wider and weaker.
- Smooth only where a wave shows. Open edges are locked, and smoothing everywhere removes the character.
- A finer face needs the same kind of small step repeated: move, look close up, smooth that place, look again. Do lids, nose, mouth and jaw one by one.

The approved head was redone once, after the first light version lost the face. `light.py` now guards against that by giving lids, nose, mouth and ears their own share of triangles.

## What fooled us

| What the user saw | Real cause |
| --- | --- |
| Arms too wide, though measured right | The shoulders stood 2.1 to 2.4 cm further out than they should. Compare the whole silhouette in the match pose |
| "Too heavy" | A sculpt shown as if it were the game mesh. Say which one a picture shows, with its triangles |
| Waves on cheeks and beside the mouth | Many small corrections on top of each other. Calm the skin, then give the broad volume back in one move |
| Dark gap in the corner of the eye | The slit was too deep. Raise only its bottom |
| Eyeball through the lid | The ball does not fill the opening. Fit its size and place, keep its front |
| Bad in the game, good in Blender | Judged under a soft light. See Unreal |

## Judging

- Research and compare fully before rebuilding. Two careful comparisons cost less than five rebuilds.
- Same distance, lens, pose and light for both bodies, and the picture's real proportions. A stretched picture has already led to a wrong correction.
- Compare numbers and pictures. Numbers alone approved arms that looked wrong.
- Look in plain grey, in Solid and in Material Preview, and with the texture at a quarter of its size.
- For the user, leave an open Blender scene with both characters side by side, lit like the game.

## Face types

`faces.json` lists small moves by region, in millimetres. They are shapes of the finished mesh, so they cost no triangle and no texture. `data/hush-faces.json` has the seven of Hush. The regions follow the eyes and chin of any head.

- Keep the lids close to the eyeball. The eyeball itself never changes shape.
- Zero triangles turned over, as printed.
- Hair does not move with the face; beards do, one set for each type.
- Lay out the choices like the ones of the other character, with the same order and the same kinds of names.
