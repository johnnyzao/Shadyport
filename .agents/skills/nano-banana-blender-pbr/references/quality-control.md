# Control sheet per object

Keep the filled-in sheet next to the captures. Record version, source, real scale, usage distance and inferred faces. Before modelling, note the components and the techniques. Fill in the last columns during the review. One line per observable detail, including the small ones.

| Component and area in the PNG | Shape, material and distinctive sign | Technique and scale | Control view | Observed deviation and correction | Result and path of the final capture |
|---|---|---|---|---|---|

<a id="mapa-de-imperfeições"></a>
## Imperfection map

Before editing identify in the PNG each distinctive mark or group of marks, including intact areas. Use coordinates relative to the piece, with the origin in the top left corner of the indicated view, or unambiguous reference points. Keep the mask or the reproducible recipe. When there are no relevant marks, record that observation and preserve the clean finish.

| ID and area | Position and orientation | Length, width, contrast and density | Visible at 100% or only in macro | PBR layer and mask | Capture before and after |
|---|---|---|---|---|---|

Distinguish surface scratch, chipped paint and exposed metal. Use roughness and subtle normal for friction, colour where the paint changed and metallic only where a metal substrate appears. Do not copy gloss, shadow or PNG compression as damage. Check continuity at the seams and legibility after texture reduction. In Estiva, look for the group of scratches to the right of the right latch, the oblique strokes in the lower part of the front and the chips at the lid joint. Confirm each sign in the PNG before reproducing it.

## Regression comparison

Record for each ID what improved, stayed the same or got worse between the PNG, the previous version and the new one. Use the same apparent size of the piece at 100%, camera, light and exposure between 3D versions. First confirm the overall view and then grazing light, macro and game distance. Do not exaggerate microdetails just so that they are seen from afar. Reject lost important marks, generic wear in place of localised marks and regressions in elements already approved. Repeat the test after the final export.

In materials-only revisions, compare the mesh data, indices, UVs, normals, transforms and pivots. For static GLBs from Blender use `python .agents/skills/nano-banana-blender-pbr/scripts/compare-geometry.py anterior.glb novo.glb`. If the representation changes, investigate the difference before concluding. The triangle count alone is not enough.

## Views that prove the finish

1. Pair reference and reconstruction with equivalent angle, perspective and occupancy. Compare positions, outlines, clearances, thicknesses and overlaps. Also record profile, back and game view at real scale. Identify distance simulations outside the engine.
2. Inspect each distinctive area at 200% and 400%. Move the 3D camera closer and render again to preserve resolution. Check the corresponding crop of the PNG. If the original does not resolve the detail, identify the inference.
3. Keep camera, exposure and framing when comparing versions. Use diffuse studio light and then a grazing side light in motion. Check on light and dark backgrounds, with PBR on and off. Confirm that the relief responds to light, the metal keeps its grain and the transparencies show the inside while rotating.
4. Open the captures and compare visually. Test the controls, downloads and views in Chrome. Record the result of the validators and of reopening the BLEND and GLB. Always distinguish study, approval and integration.

## When to repeat

Reject the pass if a visible part is missing, the simplification changes the identity, the relief looks flat, distinct materials blur together, the wear looks random or excessive, or seams, distortions, interpenetrations, blurred symbols or reflections that hide details appear. Go back to construction to correct volumes and to materials to correct surfaces. Repeat the comparison at the same angle and keep before and after evidence. If everything passes first time, record what you checked. Do not invent changes. A pending failure requires a description and an image, without a completion seal.
