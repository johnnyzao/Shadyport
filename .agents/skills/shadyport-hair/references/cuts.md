# Cuts and heads

State on 2026-12-24. Confirm in the game files before relying on it.

## Raven

| Cut | File in `People/Street/Hair` | State |
| --- | --- | --- |
| Wolf cut | `SM_Groom_Raven_Wolfcut` | locks, seen in the game and liked |
| Swept back | `SM_RavenSweep` | locks, seen in the game and liked |
| Mullet punk | `SM_RavenMullet` | locks, black over silver, approved in Unreal pictures; index 3, where Layered bob was |
| High bun | `SM_RavenKnot` | locks, redrawn, approved in pictures and installed |
| Boxer | `SM_RavenBoxer` | locks and two plaits, shown as "Boxer braids" in English because "Boxer" is already another option; approved in Unreal pictures; index 5, where Side crest was |
| Buzz cut | `SM_RavenBuzz` | painted scalp on thin shells, approved in pictures and installed |
| Shadow shave | `SM_RavenStubble` | painted scalp only, cool grey, approved in pictures |

Side crest and Layered bob were removed at the user's order. The approved cuts are closed: do not change them unasked. Her code loads `SM_<Id>` by name, so a better version of a cut needs no C++. The order of `RavenCuts` is part of the network packet and of saved profiles: a new cut takes the place of a removed one, entries never move.

### Near-shaved cuts

Too short for locks. Paint them: a texture with pores, strand height, density and cover, on thin copies of the scalp for the Buzz cut and on the scalp alone for the shave. The shave multiplies the skin colour, so it follows any skin. Multiply by a bluish grey for silver hair: an even dark tone over skin turns brown. Keep the pores much darker than the shade or they vanish in Unreal. Fade the edge at the nape over several millimetres, a sharp mask shows teeth.

### Two tones and plaits

- `T` in the saved level says which locks are dark. It travels in the second value of `Tone`, **which the import flips**: read it as `1 - y`. `M_Raven_LocksTwo` keeps the dark part black and dyes the rest with `Color`.
- Black needs its shine cut to about a fifth, or it turns into grey patches under a strong light.
- A plait is three strips weaving round one path. Comb the hair into it in layers at clear heights, lift the plait a little in each lighter level so the hair does not swallow it, and close its end before the band.
- A straight fringe needs wide locks cut short of the pointed end of the sheet (`vf` near .8). Pointed ends open slits over the forehead.
- A lock running across others at the temple comes from a point too far forward on the top of the head. List the locks whose direction is nearly level there.

### Highlights

A second hair colour in **fine threads**, on every cut made of locks. The user refused whole locks in the second colour.

- The threads are noise along the painted strands inside the material, so they need no texture. Their density travels with the mesh: in the second value of `Tone` for Wolf, Swept back and High bun (read as `1 - y`), and in a third UV set, `Thread`, for Mullet and Boxer, where `Tone` already says which locks are dark. A new cut has to carry one of the two.
- `HasTips` 0 is the plain look. `Tips` is the colour. `M_Raven_LocksCalm` and `M_Raven_LocksTwo` have them. `M_Raven_Locks` does not. Hush uses it until a highlight is chosen, then `HushGroom` changes to `M_Raven_LocksCalm`. The density of his nine cuts is written in all four levels by the local `output/hush-ink/threads4.py`, run on the finished FBX. Run it again after rebuilding one of his cuts, or its highlights disappear.
- Far away the threads become an average colour, or they flicker.
- Shaved cuts have none, and the Wardrobe hides the palette there (`RavenTipsAvailable`).

The hair and the highlights share 24 colours, in `RavenTone`.

## Hush

**Swept back** is made of locks: shape approved in pictures and installed on 2026-12-24 as `SM_HushSwept`, not yet seen in the game. Recipe in `output/hush-locks/swept.py`, 98 locks, 4 984 triangles near. Its sides are only the painted fade: short locks laid there looked like loose tufts in Unreal. Space the locks evenly round the skull, not in plan, or the lower sides turn into steps.

The other nine cuts are made of locks too, approved in Unreal photographs and installed on 2026-12-24, not yet seen in the game. Seven of them (Crop, Side part, Buzz cut, Classic, Mohawk, Middle part, Top knot) are second versions: the user sent the first ones back. Recipes in `output/hush-locks/hush.py`. The eight beards were converted the same day, see Beards below.

- **Buzz cut** is only the painted shade. Locks looked like scales, so its mesh is a token one hidden inside the head.
- **Crown.** Start the locks on the far side of the crown so they cross over it. A ring of roots leaves a hole, and a plug over the hole looks like a button.
- **Temple.** Use one family of locks from the temple to behind the ear. Two families leave a window of skin.
- **Shade on top.** On `SK_Model_M` some triangles on top of the head cross an empty part of the skin texture, which showed as a pale strip on the Buzz cut and Middle part. `output/hush-locks/fill.py` finds those texels and the corrected shades are `output/hush-locks/w/Scalp-<Cut>.png`. The tool there installs them with the mesh. Reimporting from `output/hush-hair` brings the strip back.
- **Shade hair by hair.** `output/hush-locks/paint.py <Cut>` paints the clipped part and the hairline hair by hair at 2048, dark under the edge of the long hair so it melts in. It replaces the flat shade of the seven corrected cuts.
- **Black roots.** `T_Hair_Locks` darkens the first 22% of every lock, a wide black band on long hair. The local `output/hush-locks/locks.py` has `v0`, `quick` and `soon` to pass that part sooner. At the temples use narrow roots (`rw` about .3) or the hairline turns into steps.
- **Known limit.** Seen from behind, the farthest level of the Mohawk loses pieces.

- **Head.** Any `output/hush-hair/Hush-<Cut>.blend`, object `Skin dressed`. Open it, never save it.
- **Hairline and fades.** `line()` and `fade()` in `output/hush-hair/HushHair.py` hold his measured hairline and clipper line by angle. Use those numbers. The example cut has only a rough line.
- **Scalp shade.** His skin material already paints it per cut with `T_Hush_Scalp_<Cut>`, so his meshes need only `Hair_Cards`. The `Hair_Scalp` slot is not needed. The standard photographs lack that shade. The copy in `output/hush-locks/tool` turns it on and photographs all four levels.
- **Colour.** 24 colours in `HushTone` since 2026-12-24. The strand groom already carries colour 0, so the present code skips it. The lock material is silver by default, so colour 0 must also be set.

### Beards

The eight beards are made of small cards since 2026-12-24: approved in Unreal photographs and installed, not yet seen in the game. Recipes and tools in `output/hush-beards/` (local).

- **Stubble** is only the painted shade, hair by hair, with a token mesh. The others have a painted shade `T_Hush_Beard_<Id>` under the cards.
- **Sheet.** Beards have their own `T_Hush_BeardLocks` through `MI_Hush_Beard`, an instance of `M_Raven_Locks`. Leave gaps between the hairs and give each its own tone, or the beard turns into one flat dark piece.
- **Colour.** That sheet is dark, so `HushGroom` uses the hair colour x 5 + .02. Checked in photographs on all 14 colours with Full and Circle.
- **Shine.** Keep the light channel of the sheet low and stop the normals under the chin from pointing down, or the chin shines grey.
- **Holes.** Choose the cards by what they cover, and for Full by the gaps seen from five sides. The far levels keep the cards that cover most.
- **Triangles near.** 4 to 2 490. The user accepted up to 2 500 per beard.
- **One beard per face type.** Beards are rigid, so each of the eight faces has its own set: `SM_HushBeard<Id>` for the first and `SM_HushBeard<Id>1` to `7` for the others. A new or rebuilt beard needs all eight (`output/hush-faces/beards.py`).
- **Far levels of the face.** Reimporting `SK_Model_M` or `SK_Model_F` loses the face shapes in levels 1 and 2. Run `output/hush-faces/tool/lod.py` through `run-lod.ps1` with `MESH` and `PART=write`, which turns on SkeletalReduction. `Shadyport.HushLook` catches it.
- **Wardrobe photographs.** `tool/wall.py` and `wall.py` retake the beards and the cuts. A second picture with a light screen behind gives the outline of dark hair.

### Code

Done on 2026-12-24 in `HushGroom` and `HushCutAvailable` of `ShadyportStreet.cpp`: when `Hair/SM_Hush<Cut>` exists it is used in place of the groom, with a turn of 0 degrees, colour 0 applied and the crown correction Raven has. Beards follow the same rule since the same day, with `Hair/SM_HushBeard<Id>`. Anything not converted keeps its groom, so a new cut or beard needs only its mesh. Open: compare the crown in the wardrobe and in a match, and `ShadyportMenuScene.cpp` still preloads the groom.

The order in `HushCuts` is part of the network packet and of saved profiles. Never reorder or remove entries.

### Suggested order

Crop, Buzz cut and the sides of Undercut and Mohawk are short: locks on top, painted shade on the sides.
