# Closing the body: no holes, no shards, no stray lines

The Lambo passed every test on 21 December 2026 and the player still circled seven defects in the game. Each one had a cause that a check can find. Go through the five gates in order. A gate that fails sends you back to the build, never forward with a note.

## The gates

| Gate | Command | What it stops |
| --- | --- | --- |
| 1. Sources | Volume and open edges of each separated solid, see below | Solids inside out, torn or toothed ends, crumbs of a neighbour |
| 2. Shell | `mesh.py`, run by the build | Tears in the skin. It closes the small ones and stops if one is left |
| 3. Car test | `Tests/<car>_uv.py`, run by the build | Parts, slots, wheels, panes, bays, budget |
| 4. Look for holes | `look_for_holes.py`, run by `--install` | Holes and specks from 25 directions. Nothing is installed while one is unexplained |
| 5. Unreal | Captures close, whole and open | What only the game shows |

```powershell
python -B .agents/skills/shadyport-vehicles/scripts/look_for_holes.py <car> --fleet output/<car>-body/carfleet
```

It turns every face by its stored normal and hides back faces, as `ReadGeometry` does in the game. The numbered pictures are in the output folder. Enlarge a place with `--zoom X Y Z AZIMUTH ELEVATION SIZE`: azimuth 0 looks from the nose, 90 from the driver's side, 180 from the tail.

A finding is a defect until you have seen it enlarged. If it belongs to the design, such as air under the wing, add it to `cars/<car>/known.txt` with its place, a small radius and the reason. If the lining of a car has other colours, or bright metal is outside trim, name its inner slots in `cars/<car>/inner.txt`. Never widen a radius to silence something new, and look again at the list whenever the shape there changes.

**When Unreal shows something the detector does not, repair the detector first.** That is how the turned faces were found: the file was right, the game turned some thirty faces, and the detector drew the file and not the game.

The detector ignores lines one pixel wide (0.3 cm), because panel gaps look the same. It also counts dark trims as one colour, so a dark fleck on a dark roof needs your eyes. And it only draws the closed car, from outside: open everything in Unreal and look from inside too. Zoom on every corner where three sheets meet: lamp corners, tail corners and pillar feet.

If it stops for lack of memory, that is not a finding and not a pass. Free the memory and run it again. The build refuses the installation in both cases.

LOD1 and LOD2 may keep marks under about 4 cm2 that show lining and not background, after they were seen in `-Mode Far`. Write them in the README of the car.

The Urus was accepted before this gate existed and has no `known.txt`. The detector lists its exhausts, arches and lamps, and a few small real holes. Before installing a new Urus, go through that list once: fix the real ones and write the reasons for the others.

## Gate 5, in Unreal

Run them one at a time, always on the installed files of the last build. Captures of an earlier build prove nothing.

```powershell
python Tools/RunTest.py -n 1 -- Tests/Lambo.ps1 -CloseUp
python Tools/RunTest.py -n 1 -- Tests/Lambo.ps1 -Inspect
python Tools/RunTest.py -n 1 -- Tests/Lambo.ps1 -Panels
python Tools/RunTest.py -n 1 -- Tests/Lambo.ps1
```

The pictures go to a new `output/lambo-<date>` folder. View them together first, then enlarge at full size: both ends of the bonnet edge, lamp corners, bumper corners, the top of the side intakes, window corners, the handle, and the underside of every open lid. The last three defects of the Lambo passed all four earlier gates and were found this way: a crumpled bumper edge, a dark fleck at a window corner and a pale bar under the engine cover. A drawn car uses `Tests/<Car>.ps1` with `-Mode`, see [game](game.md).

## What is seen, why, and what fixes it

| Seen in the game | Cause | Fix |
| --- | --- | --- |
| White or dark shards where a blade, wing foot or mirror meets the body | The solid was taken from the scan triangle by triangle, so its end is toothed | Simplify first, then cut straight with `clip` just inside the teeth. Continue the edge into the body with `skirt`, or close it with `cap` |
| Triangles folded over each other at the end of a solid | The simplifier had a locked border of hundreds of points | Do not lock. Cut after simplifying: `solid(..., trim=...)` |
| Light seen through a dark piece, or a piece visible only from behind | The scan delivered the solid inside out. Dark parts hide it | `solid` measures the volume and turns it. Check the sign of new solids |
| A loose splinter near a tyre or sill | A few triangles of a neighbour stayed with the separated part | `without_crumbs` |
| A stub of another colour through the middle of a wing | Two materials in one solid | Cut it out and draw both pieces: `middle` and `fin` of the Lambo |
| A hole that shows engine red or lining, although the triangle is in the file | The stored normal points against the face, and the game turns it | `assemble.py` gives such a face its own normal |
| Saw teeth along the end of a bonnet or lid | The lid met a deeper dark part halfway, so its edge sank behind the next row of points | The painted side keeps its height (`skin` in `mesh.py`) |
| A dark scratch of 1 to 3 cm at a lamp corner | Three sheets meet and points under 1 cm apart cross | `mesh.py` draws them together and patches the rest |
| A hole on the step inside an intake | The wall faced the wrong way, decided by the mean depth of a large face | Compare depth on the shared edge (`EXACT_SEAM`) |
| Light lines round the glass or along a dark trim | The fold under the shut line was always painted | `FOLD_FOLLOWS`: the fold takes the colour of its own skin |
| A dark thread through a lid beside a steep intake | The strip under the seam followed the normal of the dark wall | It follows the lid (`down` in `assemble.py`) |
| A black splinter at the ends of a slot | Pale walls over a dark floor | Give the walls of narrow slots the colour of the floor, in `wall` |
| A dark thorn beside a headlight | The gasket ended on a slant | Draw it as a closed area whose short ends are square to the lens |
| Crumpled facets along a bumper edge | The surface jumps across a crease because the part above it is hidden from its sheet | `fair.py` prints `CREASE JUMP` with the place. Draw the hidden shelf as a ramp in `settle`. Under the Lambo's shoulder 2.5 cm were enough, and 4 cm swallowed the door handle |
| A dark fleck beside a window corner | The strip under the seam followed a lid that is not flat there | It follows the lid only where both are nearly horizontal |
| A pale bar under an open lid | The foot of a solid goes through the lining | Foot one centimetre under the skin, measured with `above` at each point, never a fixed height |
| A thin pale line beside the windscreen pillar, seen through the glass | The street, through the door gap: the fold has no back | `FOLD_BACK = True` in `fit.py` |
| The foot of a wing or mirror inside an open lid or door | It goes deeper than the lining | End it about 1.2 cm under the skin |
| Lamps, trim or panels that look wrong from afar and right from near | A lower level of detail, not the light. Seen by the player in the Supra and the Porsche | Look at LOD1, LOD2 and LOD3 at their real distance with `-Mode Far`, and fix the level. `-FleetClassic` turns LOD3 off to compare |
| An amber lamp that goes dark in the shade | A `Bay` colour | Slot `amber` |
| A dark tooth under the sill, at the arch | The arch liner goes out beyond a tucked sill | Limit it to the edge of the skin |
| The car does not appear, `FLEET_MESH FAIL load` | Empty part, wrong count of parts, or a wheel slot that is not `rubber` or `gasket` on the tread | See the parts in [game](game.md) |
| A pale patch under the console with a door open | The opening of the far door | Not a defect. Close the doors and look again |
| A black rectangle beside a window, or a strip under the sill | Bay, well or old cabin comes out through the new skin | Clamp the old cabin under the roof (`under_roof`), keep wells above the sill, skip upright edges when building tubs |
| Stairs of texels along the border of two colours, only on a light car | Both colours shared one piece of the atlas | Each finish its own piece (`welded` in `game_car.py`) |
| Ground or sky through a window or between spokes, only on a light car | Hidden faces were searched too coarsely, or a long face was taken as shut in | `see_through.py`, then [the light car](light.md) |
| A pale patch on a sill or ledge that moves with the eye | Twisted normals under the clear coat | One normal for the ledge (`steady` in `look.py`) |

## Rules for separate solids

1. **An end is either clear of the skin or well under it.** An end that lies on the skin flickers and shows teeth. `above(points, sheet)` gives the distance.
2. Order: turn outwards, simplify, cut, skirt or cap, add to the part that moves with it.
3. Cut functions are positive on the side that stays. Combine several with `np.minimum.reduce`.
4. The skirt goes towards the inside of the body and takes the colour behind it, not the colour of the piece.
5. Flat blades, plates and strips are modelled again with `tube`. Only rounded shapes are worth keeping from the scan.

To check a source, sum `dot(cross(a, b), c) / 6` over its triangles, measured from its centre. In game coordinates the outside gives a positive value in the scan's order. List the open edges too: they show where the cut has to go.

## Working on a defect

1. Write the place in centimetres and the picture number for every defect the player circled.
2. Zoom from the player's angle until the triangle is identified: part, slot, corners.
3. Name the cause from the table. If it is new, find it in the source, the shell or the file, in that order: the first one that is wrong holds the cause.
4. Fix the cause in the shared builder when any car could have it, gated by an option if an accepted car would change. Fix it in the car's own files when it is a matter of drawing.
5. Rebuild level 0 only, zoom on the same place, and run the detector on the whole car. A cut that is too tight opens a notch somewhere else.
6. Add the new cause to the table, and teach the detector to see it if it did not.
