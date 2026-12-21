# Repairing a car that is in the game

## 1. Find the defects

```powershell
python -B .agents/skills/shadyport-vehicles/scripts/audit_game_car.py <car>
```

Then look for holes, shards and specks as the game would draw them:

```powershell
python -B .agents/skills/shadyport-vehicles/scripts/look_for_holes.py <car>
```

Both only read. The audit lists levels of detail, fixed paint, slivers, border teeth, duplicates, loose painted shards with their place, and painted points without a mirror image. Capture the car in Unreal from the same places, and collect the player's screenshots. Write one row per defect: place in centimetres, what is seen, cause. The audit cannot see dents, bad proportions or dull reflections, so the captures decide.

Holes, shards, splinters and stray lines are in the table of [closing](closing.md). The rest:

| What is seen | Usual cause | What fixes it |
| --- | --- | --- |
| Paint differs between panels, or does not follow the chosen colour | Colour from a generated atlas, or a fixed slot such as `BayE6E9ED` | One uniform `paint` slot for every painted face |
| Two colours overlap or a border is ragged | The border was painted or cut after reduction, or no line was drawn there | Draw the border. `mesh.py` lists undrawn borders |
| Dented, faceted panel | The scan's noise survived | New surface from the lines. More triangles do not help |
| Wavy light along a seam | Normals of the two sheets weighed by area, or a crease too near the seam | `EXACT_SEAM`, or move the crease |
| Panel disappears from some angles | Back faces are culled and the piece has one side | Reversed copy of the inner side |
| Black visible around a door or a wheel | No return on the panel, no lining, or arch not joined to the well | Folded edge, lined opening, dark collar |
| Gap looks like a drawn outline | Gap too wide with dark walls | About 0.24 cm, first part of the fold in body colour |
| Black wedge at a door at some distance | Door and body at different levels with different points on the shut line | Same shut line points in every level |
| One side differs from the other | Generated asymmetry | Build one half and mirror it |
| Boot at the wrong end | Bays copied from a front-engined car | Swap the bays and use a negative `Boot` distance |

## 2. Decide how much to rebuild

- A single misplaced detail or a wrong slot: fix that part and keep the rest.
- Defects on borders, seams or panels in several places: the construction order is the cause. Rebuild the body. Patching the reduced mesh was tried for days on the Urus and did not work.
- Keep what is good. Cabin, wheels, brakes and suspension came unchanged from the live files in both cars. Copy each old section to the start of the new one: the game finds the steering wheel and the seats by face index, so their order must not change.

## 3. Go back to the best source

Use the dense original in `Assets/Vehicles/<Car>/`, not the reduced game mesh, and follow [intake](intake.md) from there. No credits are needed.

Before replacing anything write down the contract the game expects: part names and order, pivots, slots, tyre radius, window tags, seat and wheel indices, and the assertions in `Tests/<car>_uv.py`. If an old assertion described the old mesh and not the game's need, change it and say why.

## 4. Mind the cars already accepted

Rebuild the other modelled cars after any change to the shared builder and compare every FVC with `cmp`. A difference of one byte means that the change needs an option. Do it once more after the last change, not only after the first.

## 5. Compare

Run the audit on the old and the new files and put both in the car README. Lambo, 21 December 2026:

| | Before | After |
| --- | ---: | ---: |
| LOD0 triangles | 74 641 | 71 043 |
| Loose painted shards | in 6 places | none |
| Painted points without a mirror image | 28.3% | none |
| Paint | fixed white | follows the player's colour |
| Slivers | 8 to 14% per part | 4 to 7% on the visible parts |
