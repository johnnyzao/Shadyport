# Finish library

Open the concept and the corresponding capture. The images are internal references of the project. In the medical comparisons the result is on the right. In Mist the right-hand column is the original Tripo. Use it to gauge wear, without reusing the Tripo mesh or maps. Only incorporate new standards after the player's approval.

| Study | Concept | Result | Inspection |
|---|---|---|---|
| Syringe | [PNG](../references/syringe/syringe.png) | [comparison](../references/syringe/syringe-check.png) | [liquid](../references/syringe/syringe-detail.png), [metal](../references/syringe/syringe-detail2.png) |
| Bottle | [PNG](../references/pills/pills.png) | [comparison](../references/pills/pills-check.png) | [cap](../references/pills/pills-detail.png), [paper](../references/pills/pills-detail2.png) |
| Kit | [PNG](../references/medical-kit/kit.png) | [comparison](../references/medical-kit/kit-check.png) | [latch](../references/medical-kit/kit-detail.png) |
| Mist | [PNG](../references/grenade/smoke.png) | [comparison](../references/grenade/mist-check.png) | Outline, scratches and wear around the holes |

## Recipes by surface

Initial roughness values from the studies, to be adjusted to the PNG and the light. Check the result in motion. Do not impose a worn finish on a new piece.

- **Brushed metal** · [Syringe textures](syringe/paint.py). Align the UV grooves with the axis of the rod, or in circles on turned faces. Vary the roughness around 0.29 with the grain. Use metal close to 1 on exposed steel. Keep the contrast of the engraving when the reflection crosses the piece.
- **Enamel and painted steel** · [Mist masks](painted-metal/texture.py). Separate dielectric paint from exposed steel. For a satin enamel start near 0.3 and increase in the dull areas. Mask the chips by contact and curvature. The rust in the example belongs only to oxidised metal. Test the continuous reflection along the sheet.
- **Rubber** · [Kit](medical/paint.py). Start at 0.57, metal zero. Use fine grain in the normal and smooth variation where fingers smooth the surface. Model rings and grooves that cast shadow.
- **Plastic** · [Kit and bottle](medical/paint.py). Distinguish casing, latches and cap by roughness, about 0.50, 0.38 and 0.44. Mask scratches, chips and moulding separately. Preserve contact edges and fitting details.
- **Paper** · [Curved sheet](medical/uv.py). Keep thickness and real lifting if visible. Use discreet fibres, paper near 0.73 and ink slightly smoother. Inspect the print in UV to rule out cuts and halos.
- **Glass** · [Syringe](syringe/make.py). Separate casing, seals and rod. Test thickness and sorting on both backgrounds. The historical recipe uses alpha and stylised UV highlights. Do not confuse them with refraction or copy fixed light onto opaque surfaces.
- **Liquid** · [Syringe](syringe/make.py). Build the inner volume with minimal clearance, meniscus and bubbles when present. Check intersections, legibility of the scale and overlap in rotation. The amber of the approved bottle was opaque.

## How to reuse

Copy only the recipe folder to a new subfolder of output/ and work there. The scripts write results to the working directory and use clean scenes in Blender 4.5 in the background. Never run them on an original. Use Python with NumPy, Pillow and OpenCV. For the maps consult the [project's VTD revision](../../../../Docs/Rules/Assets.md#texturas-pbr-com-vibetexturedesigner). Adapt names, dimensions, IDs, coordinates and resolution before transferring a recipe to another piece.

- **syringe** · Compose steel.json with layer_composite.py into steel/ (basecolor.png and roughness.png, 1024). Run paint.py and then Blender in the background with make.py in the same folder.
- **medical** · Run create.py and uv.py in Blender, in order. For kit and pills generate the maps of each *-uv.glb with bake_mesh_maps.py in *-maps, size 2048, 5 samples and distances of curvature 0.0015 and occlusion 0.009. Compose the JSON of each piece with layer_composite.py and --save-masks into *-wear. Run paint.py in Python and finish.py in Blender. The archive version packs the PNGs.
- **painted-metal** · Copy smoke.png from the Mist reference next to texture.py and run it in Python. The symbol is extracted from the PNG. For another piece replace the mask and the cylindrical projection. Use the Estiva details to study clean enamel, without importing the Mist graphics.
