# Proof sheet

Record ID, version, original, licence, destination, evidence of approval and references. Per detail note view, region, dimension, material, initial defect, correction, before/after and state. Keep comparable views of front, profile, back, inside and in motion.

## Local controls

In the root run python .agents/skills/shadyport-wardrobe/scripts/measure.py to measure the two reference bodies. The local Rua data cannot be redistributed. For a new mould derive the shape from the current FBX files and confirm that they match the cache.

The following commands are regressions of the original set. The importer wardrobe.py replaces the original pieces and is not suitable for introducing another ID.

- python Tools/Street/Clothing/fit_stage.py --check-only checks the inputs of the original study.
- python Tools/Street/Clothing/fit_stage.py measures the base poses of the original jacket and mask.
- python Tools/RunTest.py -n 1 -- Tests/StreetWardrobe.ps1 tests the existing Wardrobe. For another piece add checks of the real ID on the man and on Raven, component, Leader Pose, visibility and combinations. Confirm the captures and search for material and skeleton warnings.
- python Tests/languages.py validates texts.

## Matrix per new piece

Record the male body and Raven, applicable body shape and face, action, instant, clothing combination, shoulder, maximum depth in mm, forbidden contact, capture and result. Count the missing cases. Measure on the deformed mesh after reimporting. For skin contacts apply the project's 12 mm ceiling. Always reject skin visible through fabric, covered eyes, suspended objects or loss of detail.

Include rest, running, crouching, sprint, aiming on both sides and head rotation, with transitions. For the face check eyelids, eyebrows, temples, hair, ears and straps. For sleeves check elbows, armpits, hands and grips. For trousers check hip, crotch, knees and footwear. Measure triangles, materials and LOD of the dressed set. The LOD0 reference for the complete character is 35–65 thousand triangles. Flag deviations and do not extrapolate a Wardrobe approval to a match.

## Static proof in Blender

Open a copy with the Street body and the piece bound to the same armature in the reference pose. The names of the Corpo_ and Cara_ keys must match on both meshes when the piece follows those variations. Run from the root, replacing paths and names.

```powershell
blender -b output/wardrobe-onda-01/SK_Wave_M.blend --python-exit-code 1 -P .agents/skills/shadyport-wardrobe/scripts/contacts.py -- --piece SK_Wave_M --csv output/wardrobe-onda-01/M.csv
```

The test adds the body and face deltas in the bind pose and intersects the triangulated surfaces. Each line counts pairs of intersecting triangles. Investigate intentional contacts. Zero pairs does not measure clearance, fully contained objects, separate hair, modifiers, animation or FBX fidelity. Check each one separately.

## Lower-body checks

1. Capture the fitted body with its active shape keys and armature before clothing masks. Work in a common coordinate system. Exclude hands from hip sections. For each size trace the waist, high hip, seat and individual thighs. Fit the waistband to these contours, keeping the designed rise and allowing for inward thickness. Blend into ease at the seat and a separate taper per leg. Join the crotch without coincident internal walls.
2. Measure radial clearance from skin to the evaluated inner band on at least three levels across the overlap. Cast from inside the torso through both surfaces along matching directions. Report units, expected and valid samples, misses, minimum, median, p95 and maximum. Inspect outliers by angle. A fitted band on Raven used 96 directions per level and about 4–6 mm clearance as a starting point. Derive targets per pattern. Use local surface distances and triangle intersections at the groin and folds where a radial ray can miss a layer.
3. Generate loops, buttons, fly, hems, flaps and pocket gussets from the finished cloth surface and its tangents. Check attachment again after subdivision, solidify and posing. Inspect both thighs under raking light with masks off. Block exposed lining, broken stitches, detached trim or holes. Repeat after restoring masks.
4. Build a left and right last from heel, ball, toe, instep, ankle and calf sections. Check the footprint from below. Shape the toe spring, medial arch, heel seat and heel-to-ground contact before adding the tread. Match cuff height and opening to the leg. Inspect the profile for a shaped instep and ankle, a padded return into the lining and a continuous sole. Project the tongue, quarters, counter and toe seams onto the upper. Seat each eyelet and route cords over the tongue with alternating crossings. Check for floating ends, buried rows and disconnected tread.
5. Compare matched front, rear, profile, three-quarter and close crops against the concept and previous version. Record each failure and repeat the same crop after correction. Keep static fit separate from validation in stride, squat, ankle flexion and toe-off.

## Wave regression

On skeletal meshes do not conclude that a material is applied because its file exists. A first import of the Wave left the three slots empty. Assign by material_slot_name, confirm material_interface per slot and save the mesh. Reopen in a new process, check the name and the colour in each size, with and without a jacket. Wait for the shaders to compile and repeat the first selection. A test that only checks the skeleton also passes with the grey replacement material.

The Wave takes the same slot as the fabric mask. The StreetWardrobe test includes the additional sequence only when the mesh SK_Wave_M exists. It requires the four captures wave-0, wave-1, wave-coat-0 and wave-coat-1 to validate that installation. Do not confuse the success of the old route with coverage of the new accessory.
