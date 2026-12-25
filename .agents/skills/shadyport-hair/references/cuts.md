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

### Recipes

| Cut | Recipe |
| --- | --- |
| Wolf cut | `raven_wolf.py <out prefix>` |
| Swept back, High bun | `raven_cuts.py Sweep` or `Knot`, then the prefix; `LV=1` to `3` for the lighter levels |
| Mullet punk, Boxer | `raven_mullet.py`, `raven_boxer.py`, both on `two_tones.py` |
| Buzz cut, Shadow shave | `raven_short.py buzz` or `shave` for the texture, `scalp_shells.py` for the meshes |

`scalp_shells.py` also writes `SM_Scalp`, the painted scalp that goes to `export_locks.py` under her cuts.

### Near-shaved cuts

Too short for locks. Paint them: a texture with pores, strand height, density and cover, on thin copies of the scalp for the Buzz cut and on the scalp alone for the shave. The shave multiplies the skin colour, so it follows any skin. Multiply by a bluish grey for silver hair: an even dark tone over skin turns brown. Keep the pores much darker than the shade or they vanish in Unreal. Fade the edge at the nape over several millimetres, a sharp mask shows teeth.

### Two tones and plaits

- `T` in the saved level says which locks are dark. It travels in the second value of `Tone`, **which the import flips**: read it as `1 - y`. `M_Raven_LocksTwo` keeps the dark part black and dyes the rest with `Color`.
- Black needs its shine cut to about a fifth, or it turns into grey patches under a strong light.
- A plait is three strips weaving round one path. Comb the hair into it in layers at clear heights, lift the plait a little in each lighter level so the hair does not swallow it, and close its end before the band.
- Hair turns rigidly with the head. When she runs the chest leans and the head goes up to 30 degrees back from it, so anything hanging below the nape sinks into the back. The Boxer plaits stop at 154.6 cm for that reason. Check long cuts in the running poses of [poses.npz](../../shadyport-character/data/poses.npz) with the head tilted 10 to 30 degrees more, not only at rest.
- A straight fringe needs wide locks cut short of the pointed end of the sheet (`vf` near .8). Pointed ends open slits over the forehead.
- A lock running across others at the temple comes from a point too far forward on the top of the head. List the locks whose direction is nearly level there.

### Highlights

A second hair colour in **fine threads**, on every cut made of locks. The user refused whole locks in the second colour.

- The threads are noise along the painted strands inside the material, so they need no texture. Their density travels with the mesh: in the second value of `Tone` for Wolf, Swept back and High bun (read as `1 - y`), and in a third UV set, `Thread`, for Mullet and Boxer, where `Tone` already says which locks are dark. A new cut has to carry one of the two.
- `recipes/thread_set.py` writes the `Thread` set on the exported FBX of a cut in two tones. Run it last.
- `HasTips` 0 is the plain look. `Tips` is the colour. `M_Raven_LocksCalm` and `M_Raven_LocksTwo` have them. `M_Raven_Locks` does not. Hush uses it until a highlight is chosen, then `HushGroom` changes to `M_Raven_LocksCalm`. The density of his nine cuts is written in all four levels by `recipes/threads.py`, run on the finished FBX. Run it again after rebuilding one of his cuts, or its highlights disappear.
- Far away the threads become an average colour, or they flicker.
- Shaved cuts have none, and the Wardrobe hides the palette there (`RavenTipsAvailable`).

The hair and the highlights share 24 colours, in `RavenTone`.

## Hush

All ten cuts are made of locks or painted shade, approved in Unreal photographs, installed on 2026-12-24 and closed. Not confirmed by the user in the game.

| Cut | Recipe |
| --- | --- |
| Swept back | `hush_swept.py <head.npz> <out prefix>`, 98 locks, 4 984 triangles near |
| Crop, Mop, Buzz, Classic, Middle, Undercut, Knot, Mohawk, Parted | `hush_cuts.py <Cut> <head.npz> <out prefix>` |
| The shade under a cut | `hush_shade.py <Cut> <out folder>` |

- **Buzz cut** is only the painted shade. Locks looked like scales, so its mesh is a token one hidden inside the head.
- **Sides of Swept back** are only the painted fade: short locks laid there looked like loose tufts in Unreal. Space the locks evenly round the skull, not in plan, or the lower sides turn into steps.
- **Crown.** Start the locks on the far side of the crown so they cross over it. A ring of roots leaves a hole, and a plug over the hole looks like a button.
- **Temple.** Use one family of locks from the temple to behind the ear. Two families leave a window of skin. Narrow roots (`rw` about .3), or the hairline turns into steps.
- **Shade.** His skin material paints it per cut with `T_Hush_Scalp_<Cut>`, so his meshes need only `Hair_Cards`. `hush_shade.py` paints it hair by hair at 2048 and dark under the edge of the long hair, so the edge melts in. It also covers the triangles on top of the head that cross an empty part of the skin texture: a shade without them shows a pale strip there. The hairline and the clipper line by angle are the tables `LINE` and `FADE` in it.
- **Photographs** from `import_locks.py` lack that shade, so clipped parts look bald in them. Say so when showing them.
- **Black roots.** `T_Hair_Locks` darkens the first 22% of every lock, a wide black band on long hair. `v0`, `quick` and `soon` in `locks.py` pass that part sooner, and `--light-roots` lifts the shade there.
- **Colour.** 24 colours in `HushTone`. The lock material is silver by default, so colour 0 must also be set.
- **Known limit.** Seen from behind, the farthest level of the Mohawk loses pieces.

### Code

`HushGroom` and `HushCutAvailable` in `ShadyportStreet.cpp` load `Hair/SM_Hush<Cut>` and `Hair/SM_HushBeard<Id>` by name, so a better version of a cut needs no C++.

The order in `HushCuts` is part of the network packet and of saved profiles. Never reorder or remove entries.
