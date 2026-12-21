# Painkillers · label control

Player's reference painkillers.png (1344 × 756). Control in controls.png and enlargement in reference.png. Bottle of 87.1 × 58 mm used at chest height, one unit per character. Preserve the original mesh, UVs, pivot, 0.16 mm curved label and back inferred from the blue version. Reuse the VTD maps from med-pbr, with the same geometry verified by SHA-256. No Tripo.

| Area in the PNG | Signs to preserve | Treatment |
|---|---|---|
| Cap 490–850, 90–265 | Ribs, light chips at x610, grey ones at x740 and x790, scratches on the lower edge and left groove | Keep the relief and the local masks of the cap |
| Amber 518–825 | Intact shoulder, oblique scratches at x550, 610 and 642 at the base, abrasion at x770 | Preserve wear and reinforce only recognisable marks |
| Paper 518–794, 296–598 | Crease at the top right and bottom left, raised corner at the bottom right | Preserve UVs and curvature. Local masks for abrasion |
| Band and head | Band of 37 px. Head on the right, 607–735, 405–557, negative bolt. No capsule | Mask from the PNG in cylindrical projection. Crimson ink, roughness lower than the paper |

## Validation of 20 December 2026

The red version uses the silhouette supplied in painkillers.png. The mask print.png preserves the open bolt and the orientation of the profile. Base kept in ../Pills. The original and the result were compared from the front, the side and the back. The macro confirms the separation of ink and paper. The cap grooves, the raised corner, the wear marks and the volume of the bottle were kept. The scratches at the base and the creases have local masks in paint.py. The control views and the neutral mesh are in output/item-en/pbr.

Blender 4.5.15 reopened the file with packed maps. The standalone GLB passed verify.py, validate-materials.py and compare-geometry.py. The report khronos.json records 88 236 triangles, with no errors or warnings. The geometry and the attributes match those of the previous bottle. Unreal reuses SM_Pills and M_Pills_HD. Tools/import_painkillers.py imports only the three 2048 px maps and checks the dependencies. The green of the normal is inverted only on import.

To reproduce in a copy, run python paint.py and blender -b --factory-startup --python-exit-code 1 -P finish.py in the folder of this recipe. The original position, curvature, material and occlusion maps and the VTD wear masks were reused at the original scale. Keep the approved PNG and the Pills folder intact.
