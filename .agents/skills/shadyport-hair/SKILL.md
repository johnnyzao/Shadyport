---
name: shadyport-hair
description: Create, fit, optimise or test Shadyport hairstyles in Blender and Unreal, including Humanoit curves, rigid Grooms, Hair Cards, distance LODs, roots and hairline shading. Use for new male or female hair and hair-specific performance investigations.
---

# Shadyport hair

Read the project rules and use [character](../shadyport-character/SKILL.md) for body and rig work. Use [customization](../shadyport-customization/SKILL.md) for saved choices and dyes. Keep the approved live look as the control. Check the latest game log for the actual hair name and match mode. A file on disk or a wardrobe thumbnail does not establish what is rendering.

## Source and fit

- Work on an isolated copy. Record source, permitted uses, guide and strand counts, scale, radius, root UVs, pivot and rest frame. Keep restricted sources and derivatives outside tracked Content and packages. Start a distributable style from cleared curves and maps.
- Preserve the existing head, skeleton, body morphs and clothing. Evaluate the scalp in rest pose. Check the part, temples, ear clearance, fringe, crown, nape and collar in front, side, rear and three-quarter views. Inspect both extreme body morphs, masks, hats and aim poses. Check rotation and stop for lag or detached roots.
- Fit in head space. Confirm axes with an asymmetric lock before exporting the full set. Measure root penetration and floating tips before changing scale. Correct the attachment transform and scalp fit per style. Avoid copying another head's pivot.
- For Alembic verify centimetres and root-to-tip order in Unreal. Keep the approved rigid attachment when dynamics are unnecessary. Retain owner visibility, collision settings and a single removable component on the head socket. Test bald, restore, switching characters, saved profiles and replicated looks.
- Work from the shared material library. Check root contrast, silver clipping, specular width, fine fibre variation and temporal stability under wardrobe and gameplay lighting. Preserve dye masks. Compare with shaders fully compiled and reject grey fallback frames.

## Distance and cards

Start with full strands up close. Evaluate Groom curve and vertex decimation on a duplicate before building cards. Measure screen coverage at the project camera settings. Test transitions in both directions for density changes, popping and shadow discontinuities. Tune each hairstyle independently. No distance thresholds are approved globally.

For cards, stratify guide selection by root, middle and tip positions. Use curved broad locks under the silhouette and narrower tapered ribbons at the part, ears, fringe and nape. Stabilise cross products along each curve to prevent flipped strips. Share UV regions between similar locks and vary the seed. Use original strand masks, flow and highlight variation. Check two-sided normals, depth sorting, overdraw and mip coverage in motion. Count evaluated loop triangles after triangulation. Record distinct costs for file size, loaded resources, submitted primitives, draw calls and frame time.

## Raven control and regression

The previous private control on Tactical Optimized had 52,971 strands and 480 guides. Keep its backup outside the project. Groom_Raven_Wolfcut is a compatibility slot, so verify the package hash and RavenVersion metadata as well as the log. The hair layer remains optional. A new hairstyle does not change rights to the base or materials. The cards flag is experimental. Never promote a benchmark result to the default on speed alone.

## Procedural hair in Blender

The approved Raven V26 source is [RavenHair.py](../../../Assets/Characters/Hair/RavenV26/RavenHair.py). See [handoff](../../../Assets/Characters/Hair/RavenV26/HANDOFF.md) for export and installation. Use a copy of the clean fitted scene with an evaluated mesh named Fitted body. The separate hair-only blend preserves the exact approved curves for export. Never use another hairstyle as generator input.

- Work in centimetres, Z up, face towards -Y. Keep a seeded lock distribution, then vary fibre radius, wave phase and length within each lock. V26 uses seed 217, 880 locks of 54 fibres and 28 samples per fibre. Preserve the controls object across runs. Regenerate twice and compare every coordinate, count and object tag. Refit the scalp and rewrite the silhouette guides for another head.
- Project roots with BVH rays in the correct local frame. Bury only the anchor. Check the first segment, not just the root. Sample forehead depth to control clearance, blend fine coverage at the part and smooth bends with fixed endpoints. Keep the centre fan sparse enough to show skin through fine fibres. Check both bald wedges and dark, floating arches under side light.
- Use diagonal overlapping locks from crown to temple, two narrow curved wisps crossing each ear and a cheek lock that turns back before its tip. Vary their direction and depth. Check profile at exactly 90 degrees as 45 degrees hides gaps. Inspect from behind for slits where layers meet. Adjust overlap before adding density.
- At the nape, stagger length by lock, vary the last few centimetres of curl, preserve negative space above the collar and break the contour with sparse tips. Recess groups to create real shadows. Avoid painting black stripes. Match light, exposure and camera to compare front, profile, rear and three-quarter views. Inspect the part at normal game scale after any close-up fix.
- Keep the high-resolution curves editable. Simplify individual polylines by point-to-chord distance with both ends fixed. Check maximum deviation, root direction and silhouettes. Convert radius to diameter and test strand colour in the actual shader. The Raven material multiplies groom_color by its own root ramp and variation. Missing colour darkens the result and full white clips it.
- Validate a clean import with no knot warnings, no missing material and no unexpected simulation. Check orientation and shade in a rendered capture even when the probe passes. A component count cannot detect reversed axes, missing pigment or exposed scalp. Keep donor data, reference renders and old private packages out of the reusable source.
