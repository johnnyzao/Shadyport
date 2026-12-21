# Polishing Tripo assets in Shadyport

Apply this procedure both to a new generation and to a GLB supplied by the player. The first version delivered for play must already go through the whole finishing cycle. Do as many internal iterations as necessary. If the request is only to study proportions, identify the result as a study and keep it out of the fleet or the final catalogue.

The [project pipeline](../AGENTS.md#pipeline-de-assets-2d-e-3d) defines tools, budgets per family, LODs, collision and integration. The Lambo is the reference for separation, cleaning and inspection. For the shape, the colour and the response of the materials, use the approved example of the same family. For vehicles, also compare with the green Tidal GT.

## 1. Before reducing, take the object apart on paper

1. Keep the original intact in `Assets/`, with origin, known licence, SHA-256, scale and orientation. Work on a copy. If the Tripo export is available, apply Smart Mesh before exporting. If you only received a dense mesh, save a reproducible intermediate LOD0. Keep the dense version to transfer detail.
2. Look at the front, back, two sides, top and bottom. Also examine the inside of the cavities. Switch between mesh, unlit base colour, uniform grey material and final material. Do a turn with grazing light. Record where the silhouette, the reflections and the colours deviate from the reference.
3. Create in the README one row per part with name, parent part, movement, pivot, material, contact and the state that exposes the hidden face. Lambo example below.

| Part | Connection and movement | What must stay separate | Check |
|---|---|---|---|
| Door | Door hinge | Panel, lining, glass and seal | On opening, the glass and the lining rise. The mirror and the front quarter triangle stay on the car |
| Trunk | Lid axis | Lid, cover, blade, feet and spoiler end caps | On opening, the whole spoiler rises. Walls and floor stay on the car |
| Wheel | Axle centre | Tyre, rim and brake according to the real movement | Steering and rolling exposes the tread. The wheel arch stays fixed |
| Air intake | Bodywork | Rim, cavity and slats | The black ends at the rim without going through the panel |

For each part ask what changes when it rotates, opens, breaks, changes colour or is removed. If it has movement, destruction, replacement or interaction of its own, give it a functional part with an explicit pivot and connection. If it only needs independent editing, separate it in Blender and keep the hierarchy in the GLB. In Unreal, group the fixed finishes by material and movement when that preserves the states and reduces draw calls. A vertex group only makes selection easier.

## 2. Diagnose the defect before touching the colour

| Symptom observed on the Lambo | How to tell the cause apart | Correction and counter-check |
|---|---|---|
| Black triangles on the white hood | Turn off the atlas and look in grey. If the background shows through, check open edges and flipped faces. If it flickers when the camera moves, look for coincident faces | Join the surface again before reducing, correct the orientation or remove the overlap. If it disappears only without the texture, check the UVs and the material section. Repeat at another distance |
| Surface that looks like clay or a reflection that jumps | First turn off the normal map and then look at the silhouette with grazing light | If the waviness persists, correct the surface and recalculate the normals. If it disappears, redo the bake or neutralise the map on that smooth surface. Confirm with the highlight crossing the whole part |
| Teeth or stains at the boundaries between black, white and glass | Show a flat colour per material and overlay the edges. Look for triangles that cross the outline | Cut the triangles at the boundary. Assign distinct materials to the fragments. Check both ends, both sides and the corner where three materials meet |
| A double stripe under the glass | Isolate the trim and compare the path of its base with the end of the paint | Calculate the cut and the trim from the same curve on the surface. Join the corners and review from above and in profile |
| White tyre only with the steering turned | Inspect the material actually loaded and the UVs of the inner band | In FVC2, a section with texture UVs can load the atlas even with the name `rubber`. Use the convention described below and test all four wheels |
| White at the base of the spoiler or loose black on the trunk | Measure the height of the lid under each support in several sections | Trim the feet along the curved profile of the lid. A single horizontal cut left a white strip. Check the lid closed and open |
| Triangles under the tail lights or gaps in the wheel arches | Hide the trunk floor and the linings one by one, keeping the paint the same | Shorten the floor that goes through the bumper. Extend the lining to the skirt and pull back the end on the bumper side. Confirm with the steering at both extremes |
| Floating controls or empty interior | Open the parts and look from the height of the fitting and from the opposite side | Measure the support surface, give the base thickness and close the back. Look again with the parts open |

## 3. Rebuild the surfaces and the joints

1. **Weld before reducing.** Join only coincident positions of the same continuous surface. Keep the UVs per corner and the intentional hard edges. Preserve gaps, openings, glass and distinct parts. On the Lambo, reducing UV islands independently opened cracks. In the intermediate closed mesh, each geometric edge must have two incident faces. On a sheet or deliberate opening, validate the expected perimeter instead of covering the gap.
2. **Recover the shape before the shine.** Compare cross sections with the reference. Correct the curvature of the broad areas. Separate the lining from the outer skin before smoothing. On the Lambo's roof, the height of the crown and the direction of the normals come from the same surface. When transferring normals from the original, filter by proximity, orientation and distance to the local plane so as not to pull detail from the reverse side. Preserve creases, door edges and machined corners.
3. **Cut in the reference frame of the closed part.** Trace the boundary with samples from the mesh itself. For each edge with signed distances of opposite signs, calculate `t = d0 / (d0 - d1)` and create the point `p0 + t * (p1 - p0)`. Interpolate normals and UVs per corner with the same parameter. Keep both sides and triangulate them without flipping the orientation. At the corners, apply each plane in succession. A long triangle can cross a part without having any vertex inside it.
4. **Check each cut.** Compare the sum of the areas of the fragments with the initial face in the same space. Check the UV area when there is a texture. Two neighbouring faces must share the same position at the intersection. Remove fragments of zero area after converting to export precision. Look for duplicates, flipped normals, intersections and cracks. Selecting faces by their centre or requiring all three vertices inside the cut leaves teeth.
5. **Give thickness to whatever opens.** Create rim, seal, back and interior from the cut outline. Keep the seal in the right reference frame. Do not leave a copy of the original skin underneath. Confirm that the fixed walls do not go through the exterior. Only then subtract the local pivots and attach the children to the parent.
6. **Reduce without spoiling the work.** If the cuts go over budget, start with internal and flat surfaces. Lock perimeters, creases, joints, silhouettes and fittings. Reject collapses that flip faces or change the connection between surfaces. Compare the outlines before and after. Count the sum of all visible parts, including linings and finishes.

## 4. Prevent contamination between materials

- Give distinct sections to paint, rubber, glass, metal, interior, light units and cavities where the boundaries are physical. Keep smooth paint uniform. Remove reflections, shadows, dirt and cracks invented by Tripo. Adjust roughness and metalness per material under the same light as the reference.
- Keep textures where real detail exists, such as fabric, wood, inscriptions, patterned rubber or approved wear. Separate islands, fill the margin with the island's own colour and inspect the mipmaps at game distance. If the detail disappears when the atlas is removed, recover it with geometry or a texture of its own. On the Lambo the emblem now has separate face and outline.
- Check the assignment in the exported file and in the engine. In the [FVC2 loader](../Source/Shadyport/Visuals/Vehicles/ShadyportFleetMeshes.cpp), the first UV pair of the section can select the atlas material. A solid Lambo section uses `(-1,-1)` on **every** vertex. Never mix the two regimes in the same section. Only the rims keep the atlas. This sentinel is specific to FVC2. In an ordinary GLB, FBX or Static Mesh check the material indices and the textures connected to each section.

## 5. Repeat the inspection by family

| Family | Separate and look at | Mandatory exercise when applicable |
|---|---|---|
| Vehicle | Panels, bumpers, grilles, slats, pillars, roof, windows, light units, mirrors, wheel arches, tyres, rims, dashboard, console, seats and linings | Go along both sides. Open and close doors, hood and trunk. Steer both ways, roll the tyres, drive, get in and out. Look at the exterior view of each seat, the damage and the glass breaking |
| Weapon or tool | Body, grip, blade, sight, magazine, trigger and sliding parts | Equip, stow, use and reload. Look at the hand, the hidden side, the empty housing and the extremes of the movement. Confirm the pivot and the contacts |
| Item, loot or equipment | Lid, fasteners, strap, seams, labels, bottom, removable parts | Inspect on the ground, in the hand, equipped and dropped. Open or remove components. Check ground contact, scale, collision, grip and readability in the inventory |
| Map object or building | Base, mouldings, doors, windows, frames, fittings, glass, interior and visible back | Walk around the object on the real map. Inspect corners, contact with floor and walls, repeated parts, collision, shadows and LOD change. Test doors and destruction from both sides |
| Character or clothing | Skin, hair, eyes, fabric, accessories and boundaries between modules | Test compatible bodies, poses and gestures in motion. Check weights, seams and interpenetration. Also apply the project's anatomy and animation rules |

## 6. Closing before showing it to the player

- Reopen Blender and the exported file. Check hierarchy, pivots, materials, textures, orientation, scale, triangles and LODs. The count may change through deduplication on export. Explain the difference before accepting the result.
- In Unreal, collect the six possible views, three-quarter views from both sides and details of the joints. Do one pass at normal distance, another up close and another crossing the LODs. Move the camera and the light to tell a reflection from a fixed defect. Review the intermediate states and the extremes of each mechanism. Use the destination map and lighting as well as the TestZone when applicable.
- A face with someone else's colour, an unintended gap, a part going through another or a child left behind requires correcting and repeating the view that revealed the problem, the symmetrical view and the inspection of the whole. A geometry test does not validate the look in the engine.
- Save the captures, logs and measurements in `output/<execução>/`. Record in the README origin, reproducible steps, parts and connections, materials that keep maps, budget, tests run and limits. Confirm the version loaded by Live and identify the window and the place to the player. If a check is missing, state it explicitly.

## Reproducible case of the Lambo

See the [Lambo sheet](../Assets/Vehicles/Lambo/README.md) for the order of reconstruction. [LamboReduce.py](../Tools/Atelier/LamboReduce.py) prepares the mesh. [Lambo.py](../Tools/Atelier/Lambo.py) handles the normals, panels, joints and wheel arches. [LamboTopology.py](../Tools/Atelier/LamboTopology.py) cuts the materials and simplifies the interior. [LamboCabin.py](../Tools/Atelier/LamboCabin.py) assembles the cabin. [LamboBlend.py](../Tools/Atelier/LamboBlend.py) exports the hierarchy. Reuse the method. The coordinates and the radii in these scripts are exclusive to this model.

At the root, after exporting the Lambo, run these tests in Development, one at a time.

```powershell
python Tests/lambo_uv.py
./Tests/Lambo.ps1 -CloseUp
./Tests/Lambo.ps1 -Tyres
./Tests/Lambo.ps1 -Panels
./Tests/Lambo.ps1 -Cabin
./Tests/Lambo.ps1 -Inspect
./Tests/Lambo.ps1
```

The [geometric test](../Tests/lambo_uv.py) checks the hierarchy, the restriction of the atlas to the rims, the 4 tyres, the trims, the wheel arches, the hood at 301 101 samples and the rise of the spoiler. The [Unreal test](../Tests/Lambo.ps1) includes 10 close-ups, the front wheels turned 32° to each side, open panels, interior, damage and driving. Compare with `./Tests/Lambo.ps1 -Reference` for the Tidal GT. For another asset create equivalent tests with its measurements and states.

The revised reference ended up with 77 editable objects, 14 FVC sets and 74 641 triangles in the game. These numbers describe the Lambo. The criterion for the next assets is that each material boundary and each fitting stay clean in the states in which the player sees them.
