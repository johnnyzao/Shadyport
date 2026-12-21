# RepairKit v3 · Material control 2.1
Origin at the upper left corner of the 1376 × 768 PNG. Measurements in pixels of the reference. The coordinates and the individual strokes are in the recipe marks.py. Crops · Initial view. One set, 322 mm with rim, screwdriver of 240 mm. Simulated distance of 2 m. Back and base inferred in v2, with no new marks in those areas.

|ID|Position and direction|Extent, width, intensity|Reading|Mask and channels|
|---|---|---|---|---|
|A|To the right of the right latch, from 1110,358 to 1153,366|Group of 4 almost horizontal strokes, 13–44 × 1, light and broken|100%|Friction, colour, normal and roughness|
|B|Above A, from 1086,342 to 1144,320|Specks and two strokes of 4–7 × 1, faint|macro|Light friction|
|C|Lower front, 936,504 to 967,467 and 968,488 to 983,456|Two rising arcs, 35–49 × 1, light|100%|Surface scratch in enamel|
|D|Left joint, 327–390, y 303–315|Two interrupted rows, 2–19 × 1–2, high contrast|100%|Chips of paint and steel|
|E|Right joint, 1137–1167, y 239–257|Small islands on two levels, 2–12 × 1–2|100%|Chips of paint and steel|
|F|Lower left corner, 333–407, y 505–518 and point 365,550|Irregular scraped edge, 1–2 wide and one pit|100% and macro|Chips on the foot|
|G|Right corner, 1100,482 and edge to 1151,437|Very short strokes, 2–7 × 1|macro|Edge friction|
|H|Left rib, 387,232|One small pit, 2 × 3|macro|Depression and damaged enamel|
|I|End of the handle, 204,663 and 204,708|Two dark dents of 2–4 × 2|macro|Polymer, no metal|
|J|Symbol, discontinuities in the jaws and crossbar|Small gaps of 1–5 px already in the v2 cutout|macro|Preserve cutout|
|K|Tabs, curve of coral paint|Irregular band already present on both|100%|Preserve existing mask|
|L|Rest of the sheet metal, handle, latches, rings, shaft, ferrule and tip|No further unequivocal damage. Reflections and grain excluded|100% and macro|Preserve v2 outside the masks|

## Comparison with the base

PNG, v2 and v3 at 100% · Screwdriver at 100% · Trial before the correction · Revised front

|ID|Evolution from v2 to v3 against the PNG|Comparison at 200% and 400%|
|---|---|---|
|A|I recovered the outer scratches of the panel with distinct paths and small interruptions.|200% · 400%|
|B|Specks recovered, kept discreet as in the PNG.|200% · 400%|
|C|Two separate arcs where the front was smooth. The reduction to 2K softens the interruptions.|200% · 400%|
|D|Light fragments were missing at the left end. I reinforced the reading on the two lips.|200% · 400%|
|E|Short chips reappear near the right end, without changing the whole line.|200% · 400%|
|F|The initial band reflected as a continuous line. I reduced the strength and interrupted the mask at the edge.|200% · 400%|
|G|Friction localised on the outline. The shine of the curve already existed in v2.|200% · 400%|
|H|Isolated pit on the curve of the rib. The position is approximate because of the curvature.|200% · 400%|
|I|Two dents in the polymer. I toned down the contrast of the first version.|200% · 400%|
|J|I kept the cutout with the gaps already present. No new paint.|200% · 400%|
|K|I kept the irregularity of the coral coating and the steel parts.|200% · 400%|
|L|Nothing changed in the remaining pixels. The grain of the handle and the three rings, brushed steel and reflection of the sheet metal remain.|200% · 400%|

## Result of the three passes

1. The construction of v2 was preserved. Neutral profile and neutral back. The [comparator](compare-geometry.log) confirmed identical meshes, indices, UVs, normals, tangents, pivots, transforms, nodes and scenes. The 30 binary blocks without images remained the same byte for byte.
2. I reused the v2 atlas and VTD maps, including position, curvature, occlusion, material and chip mask. The nine masks A–I are independent of the v2 wear generation. I kept the occlusion. The chips D–F change the metallic value. A–C and G–I do not add metal. The [check of the PNGs extracted from the GLB](proof.log) found 1186 pixels in the union of the masks out of 4 194 304, zero differences outside. The enamel, the handle, the latches and the remaining surfaces keep the previous maps outside those marks.
3. Review under side light, studio, light background, PBR off, mesh and simulated distance. The 2K resolution softens the finest gaps and the reflection on the left foot is still stronger than in the PNG. I kept the microdetails discreet at 2 m. No validation in Unreal or change to the game.

## Files and validation

[GLB](repairkit.glb) with six sets, 61 396 triangles, 2048 × 2048 atlas and one material. [Blender](repairkit.blend) with three PNGs packed and reopened. sRGB colour, OpenGL tangent normal and linear ORM. Reopening of the GLB, links, channels and [Khronos](khronos.json) with no errors or warnings. Viewer test with rotation, side light, backgrounds, close-up, PBR toggle, keyboard, mouse and download.

Source of the concept supplied by the player, SHA-256 71799490B62281ADA062131FDF987EFEB8CD52907D15A48625005CACCD79D889. Approved base copied to v2.glb and v2.blend. Blender 4.5.15 LTS, Python 3.13.15, NumPy 2.4.4, OpenCV 5, Pillow 13, Node 24.22.2, Khronos 2.0.0-dev.3.10 and VTD maps from revision cd2ed2f5855dc8ad30f9e803f1d6fb8758ac8a28.
