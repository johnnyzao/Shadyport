# Vehicle construction measurements

Measurements of our own cars, from 21 December 2026.

## Our drawn cars, 22 December 2026

| | LOD0 | LOD1 | LOD2 |
| --- | ---: | ---: | ---: |
| Eight new cars and the Urus | 53 000 to 66 000 | 35 000 to 46 000 | 23 000 to 29 000 |

What made the cars lighter to draw was not fewer triangles: small colours were merged into one material (`M_FleetTint`), which cuts draw calls, and `far.py` adds LOD3. In editor samples with the same number of draw calls, the new cars were level with the old ones. A packaged game was not measured.

## Checker comparison

Same welding tolerance for all. The rows are the whole car.

| Mesh | Triangles | Non-manifold edges | Slivers | Border teeth |
| --- | ---: | ---: | ---: | ---: |
| Urus | 63 676 | 1.27% | 12.0% | 3.6% |
| Urus Lab | 74 016 | 2.77% | 13.5% | 3.2% |
| Lambo | 74 127 | 0.13% | 7.8% | 4.5% |

A sliver has longest edge squared over twice its area above 20. A tooth is a border edge that turns more than 35° while its neighbours stay within 30° of each other.

Limits in `check_car.py`: 5 duplicates, 0.5% non-manifold, 10% slivers, 2% teeth and the project ceiling of 75 000 triangles. Treat the teeth limit as a pointer to seams worth inspecting. For a new car aim at 25 000 to 35 000 at LOD0 and justify more by what the player sees. This target is below the current range in the asset rules and is a proposal until the player confirms it.

What did not separate good from bad: open edges (5.4% in the Urus) and the angle between normals and faces. A watertight mesh is not a goal.

The two bodies modelled from lines fail the teeth and non-manifold limits as whole cars, and the player accepted the Urus: 4.9% teeth and 0.84% non-manifold in the Urus, 10.4% and 0.16% in the Lambo, whose lamps, louvres and spine are many small coloured pieces. Read `check_car.py` as a list of places to inspect, not as a verdict. For a car already in the game use `audit_game_car.py`, which reports part by part.

## Pilot: Urus bodywork, 21 December 2026

First trial of the method, from the existing dense source and without credits. Its study files were deleted; the user rejected the result. It is a scripted route: borders and gaps are cut on the dense half shell first, then the surface is faired and reduced with the borders kept, instead of hand-drawn quads.

| Outer skin, same welding and slots | Current Urus | Urus Lab | Rebuild |
| --- | ---: | ---: | ---: |
| Whole car, LOD0 triangles | 65 286 | 74 016 | 52 939 |
| Slivers | 12.0% | 14.4% | 7.4% |
| Non-manifold edges | 0.08% | 0.05% | 0.23% |
| Border teeth | 3.2% | 2.5% | 3.7% |

These rows measure the outer skin only, so they differ from the whole-car table above.

What the pilot showed:

- Cutting first and reducing after keeps gaps and colour borders sharp. It does not reach the teeth limit by itself. Most remaining teeth are on trim against paint and trim against grille.
- A cut that snaps nearby vertices must also move them onto the line. Marking them alone left a visible seam on the centre plane.
- Fit each pane to one smooth surface. The scan carries dents from the cabin.
- Reduction leaves slivers and folded pairs. Remove the pairs and flip edges inside smooth regions, then compute normals.
- Run the tyre clearance test on every LOD. The lowest one touched the turned front tyre until it had more triangles.
- The 25 000 to 35 000 target was not met. The reused wheels alone take about 16 300 triangles and the cabin and bay were kept as they were.

Checked in Unreal from a reserved copy: details, panels, tyres and driving pass with the rebuild. In the comparison views the nose, side windows, door frames and panel gaps are cleaner than the current car. Still worse or unfinished: the tail lamp strip is rougher, dark fragments show at the base of the windscreen, the bonnet gap crosses the crease instead of following it, and the opened rear door and boot show torn edges and a slit.

**Verdict: the pilot is not good enough.** The player saw no difference. The scripted reduction still keeps the facets and wobble of the scan, and the paint was left as a flat palette colour. Do not repeat this route as a finished body. Use it only to extract measurements and feature lines, then model the panels as in steps 2 to 7 of the skill.

## Second trial: modelled side

This route works for the side of the Urus. It uses the scan as a ruler only:

1. Project the scanned side to a depth map and average left and right (they differ by 0.08 cm at the median).
2. Draw the design lines by hand on that sheet: outline, arches, sill, window line, glass, vent, door gaps, creases. Curves are splines through few points.
3. Fit one smooth surface per material region. Only the drawn creases may break it.
4. Triangulate between the lines, so every colour border and gap is an edge. Take vertex normals from the smooth surface, never across a crease or a region border.
5. Close each panel with a 0.2 cm gap on each side and a folded return. Handles and mirrors are separate rounded parts.
6. Judge it with glossy paint under strip lights. Matt paint hides the faults.

Result: 5 398 triangles for one side without wheels, handles and mirror, no edge shared by more than two faces, no paint face outside its outline. 21 thin triangles remain. Lessons: do not let two creases or a crease and a border run almost parallel within 2 cm, and check that the mesh step really ran before looking at the render.

The game paint is a flat palette colour without clear coat, so it hides part of the gain until cars get a proper paint material.

## Whole car with the same route

The rest of the Urus was modelled on four sheets: side, top, front and rear. The drawn seams between sheets are 3D curves shared by both sides, so the shell stays welded. Handles, mirrors, grille blades, fins, exhausts and antenna are separate parts. Cabin, wheels and suspension come from the current car.

| | Previous game car | Modelled car, in the game since 21 December 2026 |
| --- | ---: | ---: |
| LOD0 triangles | 65 286 | 61 181 |
| LOD1 | 41 763 | 39 775 |
| LOD2 | 27 756 | 25 551 |

Half shell: 6 726 faces, 94 thin triangles and 4 edges shared by more than two faces. Before the last arch colour fix, the distance to the scan was 0.8 cm at the median, 3.9 cm at p99 and 7.8 cm at most.

Lessons for the next car:

- Front and rear depth sheets also see the tyres under the bumper. Mask them out, or the lip is solved up to 30 cm behind its place and shows as loose black shards.
- Where the scan has little data, draw the profile (splitter, sill, arch leg). Do not let the solver extrapolate.
- Keep the arch lips outside the tyre radius plus steering clearance while drawing. Run `python Tests/auroch_uv.py --fleet <folder>` before opening Unreal.
- Keep mirrors out of the seam samples, or the front pillar bulges.
- Clean Blender renders are not enough. The shards on the lip were only recognised in the Unreal captures.
- The game culls back faces. Without an inner side, the roof and pillars vanish when seen through a window. Give the fixed skin a reversed copy at the same position. A lining set 2 cm inwards pierced tight folds as black specks, and trimming it reopened holes. Glass also needs an inner face.
- Shut lines: about 0.24 cm in total, with the first 0.9 cm of the fold in body colour. A 0.5 cm gap with black walls looked like a drawn outline.
- Moving panels pick their level of detail alone. If the shut line is resampled per level, a door one level behind the body opens a black wedge up to several centimetres long. Use the same points on shut lines in every level, and test a body in LOD0 with doors in LOD1.
- Join the arch lip to the wheel well with a dark collar, or daylight shows as thin streaks above the tyre.
- Carry the side sheet down to the bumper floor behind the rear wheel, or a hole shows there.
