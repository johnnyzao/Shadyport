---
name: shadyport-vehicles
description: Build, rebuild or repair Shadyport cars and other bodied vehicles with clean panels, paint and seams, with or without Tripo. Use when creating a car, turning a Tripo or concept vehicle into a game mesh, or fixing paint split across parts, colours bleeding between materials, torn panels, jagged seams or loose triangles. Excludes paint jobs on approved bodies (shadyport-skins), driving physics and audio.
---

# Shadyport Vehicles

Apply the [root rules](../../../AGENTS.md), [shadyport-graphics](../shadyport-graphics/SKILL.md), [Assets](../../../Docs/Rules/Assets.md) and [Tripo polish](../../../Docs/Tripo-Polish.md). For a new or redesigned car also follow the concept, passes and authorisations of [nano-banana-blender-pbr](../nano-banana-blender-pbr/SKILL.md). This skill decides how the car is constructed. The numbers behind it are in [measurements](references/measurements.md).

## The rule that prevents most defects

**Material borders and panel gaps are edges of the mesh from the start. A generated shell is a shape reference, never the game mesh.**

The Urus was one Tripo shell of 1.95 million triangles with one atlas. It was decimated first and then cut with planes typed by hand. Decimation had already moved the edges away from the real borders, so each cut left slivers, saw-toothed seams and paint on the wrong side. Do not repeat that order. More triangles do not fix it.

| Defect | Cause | Fix |
| --- | --- | --- |
| Paint changes between panels | Colour sampled from a generated atlas, or a different material per panel | One uniform paint material for every painted face |
| Colours overlap at a border | Border drawn in the texture or cut after reduction | Edge loop on the border, whole faces assigned to one region |
| Broken or dented panel | Decimated noise, normals transferred from a dense scan | Rebuild the panel as a sparse quad surface |
| Loose triangles, flicker | Plane cuts, coincident layers | Rebuild the border. Never leave the old skin under a new part |

## Choose the shape source

1. Reuse an existing dense original or a licensed base. The Urus already has `Assets/Vehicles/Urus/Urus-original.glb`, so rebuilding it needs no credits.
2. Otherwise block out in Blender from the approved front, side, back and top views, using real length, width, height, wheelbase and track.
3. Tripo only under the graphics and credits rule, one authorisation per operation. Ask for shape, not finish: multiview input and no texture. Generation in parts, segmentation and low-poly quads are options to test on one car. They are unproven here and their output still goes through every step below.

Study cars from other games for proportions of budget and construction only. Never import, trace, shrinkwrap to or ship their meshes and textures.

## Build in this order

1. **Sheet.** List parts, pivots, materials and measurements as in the [Urus record](../../../Assets/Vehicles/Urus/README.md). Lock the source as a non-rendering reference. Align the axles, ground and centre plane.
2. **Feature lines.** On one half, draw the wheel arches, window openings, door, bonnet and boot gaps, lamp outlines, grille, bumper split, sill and shoulder crease. These become edge loops.
3. **Panels.** Fill between the lines with sparse quads, mirrored. Put density on arches, silhouette and creases, and leave broad panels light. Shrinkwrap to the source only for position, then relax by hand: do not copy its noise. Check with a striped reflection before continuing.
4. **Parts.** Separate only what moves, breaks or is swapped: hull, doors, bonnet, boot, each glass, wheels, steering wheel. Fixed trim stays in the hull. Leave real openings behind moving parts. Close them with jambs, linings and wheel wells. Place each origin on its hinge or axle.
5. **Edges.** Give panels a folded return into the gap and a narrow bevel where light must catch. Apply weighted normals after the bevel. Do not transfer normals from the dense shell.
6. **Regions.** Assign whole faces to paint, second colour, trim, glass, lamps, metal, rubber and interior. Split vertices on the border. Both sides must share the same border positions.
7. **Surface.** Paint is a uniform colour with roughness and clear coat as parameters, with no atlas. Put grilles, lamps, badges, tyre tread, brakes and interior on one small trim sheet with flat swatches for plain materials. Details that do not change the silhouette go in its normal map. Dirt is a separate mask.
8. **LODs.** Derive them from the clean mesh, part by part, with region borders, silhouettes and arches locked. Merge parts and drop the interior and suspension only at far levels.

In FVC2, each region is a named section and solid sections use the UV sentinel described in Tripo polish. The format has no vertex colours: region flags per vertex would need a loader change. Sections already give the same clean border.

## Gate every step

- Steps 1 to 3: grey material and moving stripes, both sides, next to the source. A wave in the reflection is a shape defect. Do not hide it with normals or colour.
- Step 6: one loud flat colour per region, without textures. Every border must be crisp here.
- After each export run the checker from the root. `--paint` is a regular expression for the paint material name.

```powershell
python -B .agents/skills/shadyport-vehicles/scripts/check_car.py path/car.glb --paint paint
```

Fix failures at the step that caused them. Do not weld, blur or recolour the result, and do not raise a limit to pass. The checker cannot see bad proportions, dents or ugly reflections.

Then validate in Unreal Development with the inspection list of Tripo polish: near, game distance, each LOD, both sides, everything open, steering at both ends, glass broken and at least three contrasting paint colours. White hides dents and black hides seams.

Record source, hashes, steps, part table, triangles per part, checker output, captures and untested points in the car README.
